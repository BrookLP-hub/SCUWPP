param(
    [Parameter(Mandatory=$true)][string]$RepoRoot,
    [Parameter(Mandatory=$true)][string]$OutDir,
    [Parameter(Mandatory=$false)][ValidateRange(0, 65535)][int]$PackageBuild = 0
)

$ErrorActionPreference = 'Stop'
$PSDefaultParameterValues['*:ErrorAction'] = 'Stop'
$ProgressPreference = 'SilentlyContinue'

$Spike = Join-Path $RepoRoot 'spike5'
$Work = "$OutDir.work"
$Gen = Join-Path $Work 'gen'
$ObjDir = Join-Path $Work 'obj'
$Layout = $OutDir
$BuildRoot = Split-Path $Layout -Parent
$Name = 'SCUWPPAudioProbe'
New-Item -ItemType Directory -Force -Path $Work, $Gen, $ObjDir, $Layout, $BuildRoot | Out-Null

$KitsRoot = ${env:WindowsSdkDir}
if (-not $KitsRoot) { $KitsRoot = 'C:\Program Files (x86)\Windows Kits\10\' }
$SdkVersion = '10.0.26100.0'
if (-not (Test-Path "$KitsRoot\bin\$SdkVersion")) {
    $SdkVersion = Get-ChildItem "$KitsRoot\bin" -Directory |
        Where-Object { $_.Name -match '^10\.0\.' } |
        Sort-Object Name -Descending | Select-Object -First 1 -ExpandProperty Name
}
if (-not $SdkVersion) { throw "No Windows SDK found under $KitsRoot\bin" }
$SdkBin = "$KitsRoot\bin\$SdkVersion\x64"
$SdkInclude = "$KitsRoot\Include\$SdkVersion"
$SdkUnion = "$KitsRoot\UnionMetadata\$SdkVersion"
$SdkRefs = "$KitsRoot\References\$SdkVersion"
$Midlrt = "$SdkBin\midlrt.exe"
$CppWinRTExe = "$SdkBin\cppwinrt.exe"
$MakeAppx = "$SdkBin\makeappx.exe"
$SignTool = "$SdkBin\signtool.exe"
foreach ($tool in @($Midlrt, $CppWinRTExe, $MakeAppx, $SignTool)) {
    if (-not (Test-Path $tool)) { throw "SDK tool not found: $tool" }
}
Write-Host "Using Windows SDK $SdkVersion"

Write-Host '=== 1. Build pinned OpenAL Soft for UWP x64 ==='
$OpenALCommit = 'f27113ef16e91bb384e0bd68b1ff87717f85b334'
$OpenALFix = 'c14554f4afaadf6e551026297c1905d9aa3ae3fd'
$OpenALSha = '7c3eec8ab7c18b7b5c02dc33f3ec7dedd86fc491b66b6ca1fcdf3822636fe0b3'
$OpenALUrl = "https://github.com/kcat/openal-soft/archive/$OpenALCommit.tar.gz"
$Archive = Join-Path $Work 'openal-soft.tar.gz'
if (-not (Test-Path $Archive)) { Invoke-WebRequest -Uri $OpenALUrl -OutFile $Archive }
$ActualSha = (Get-FileHash -Algorithm SHA256 $Archive).Hash.ToLowerInvariant()
if ($ActualSha -ne $OpenALSha) { throw "OpenAL source SHA-256 mismatch: $ActualSha" }
& tar.exe -xzf $Archive -C $Work
if ($LASTEXITCODE -ne 0) { throw 'OpenAL source extraction failed' }
$SourceDir = Join-Path $Work "openal-soft-$OpenALCommit"
$Helpers = Get-Content (Join-Path $SourceDir 'core\helpers.cpp') -Raw
if (-not $Helpers.Contains('__argc') -or -not $Helpers.Contains('__wargv')) {
    throw 'OpenAL __wargv guard is missing from the pinned source'
}
$OpenALBuild = Join-Path $Work 'openal-build'
$ConfigureLog = Join-Path $Work 'openal-configure.log'
$CMakeArgs = @(
    '-S', $SourceDir,
    '-B', $OpenALBuild,
    '-G', 'Ninja',
    '-DCMAKE_SYSTEM_NAME=WindowsStore',
    '-DCMAKE_SYSTEM_VERSION=10.0',
    '-DCMAKE_BUILD_TYPE=Release',
    '-DLIBTYPE=STATIC',
    '-DFORCE_STATIC_VCRT=ON',
    '-DALSOFT_UPDATE_BUILD_VERSION=OFF',
    '-DALSOFT_ENABLE_MODULES=OFF',
    '-DALSOFT_INSTALL=OFF',
    '-DALSOFT_UTILS=OFF',
    '-DALSOFT_EXAMPLES=OFF',
    '-DALSOFT_TESTS=OFF',
    '-DALSOFT_INSTALL_EXAMPLES=OFF',
    '-DALSOFT_INSTALL_UTILS=OFF',
    '-DALSOFT_INSTALL_CONFIG=OFF',
    '-DALSOFT_INSTALL_HRTF_DATA=OFF',
    '-DALSOFT_INSTALL_AMBDEC_PRESETS=OFF',
    '-DALSOFT_EMBED_HRTF_DATA=ON',
    '-DALSOFT_EAX=OFF',
    '-DALSOFT_BACKEND_WASAPI=ON',
    '-DALSOFT_REQUIRE_WASAPI=ON',
    '-DALSOFT_BACKEND_DSOUND=OFF',
    '-DALSOFT_BACKEND_WINMM=OFF',
    '-DALSOFT_BACKEND_WAVE=OFF',
    '-DALSOFT_BACKEND_ALSA=OFF',
    '-DALSOFT_BACKEND_OSS=OFF',
    '-DALSOFT_BACKEND_SOLARIS=OFF',
    '-DALSOFT_BACKEND_SNDIO=OFF',
    '-DALSOFT_BACKEND_JACK=OFF',
    '-DALSOFT_BACKEND_PIPEWIRE=OFF',
    '-DALSOFT_BACKEND_PULSEAUDIO=OFF',
    '-DALSOFT_BACKEND_COREAUDIO=OFF',
    '-DALSOFT_BACKEND_OBOE=OFF',
    '-DALSOFT_BACKEND_OPENSL=OFF',
    '-DALSOFT_BACKEND_PORTAUDIO=OFF',
    '-DALSOFT_BACKEND_SDL2=OFF',
    '-DALSOFT_BACKEND_SDL3=OFF'
)
& cmake.exe @CMakeArgs > $ConfigureLog 2>&1
Get-Content $ConfigureLog | Write-Host
if ($LASTEXITCODE -ne 0) { throw 'OpenAL CMake configure failed' }
$ConfigureText = Get-Content $ConfigureLog -Raw
if ($ConfigureText -notmatch 'WASAPI' -or $ConfigureText -notmatch 'Building with UWP support') {
    throw 'OpenAL configure did not confirm WASAPI and UWP support'
}
& cmake.exe --build $OpenALBuild --config Release --parallel 4
if ($LASTEXITCODE -ne 0) { throw 'OpenAL build failed' }
$OpenALLib = Get-ChildItem $OpenALBuild -Recurse -File -Filter 'OpenAL32.lib' | Select-Object -First 1
if (-not $OpenALLib) { throw 'OpenAL static library was not produced' }
$OpenALInclude = Join-Path $SourceDir 'include'

Write-Host '=== 2. Generate C++/WinRT activation metadata ==='
$Winmd = Join-Path $Gen "$Name.winmd"
$Refs = @()
foreach ($contract in @('Windows.Foundation.FoundationContract', 'Windows.Foundation.UniversalApiContract')) {
    $refDir = "$SdkRefs\$contract"
    if (Test-Path $refDir) {
        Get-ChildItem $refDir -Recurse -Filter '*.winmd' | ForEach-Object { $Refs += '/reference'; $Refs += $_.FullName }
    }
}
$MidlrtArgs = @(
    '/winrt', '/nomidl', '/no_cpp',
    '/metadata_dir', $SdkUnion,
    '/I', "$SdkInclude\winrt",
    '/I', "$SdkInclude\shared",
    '/I', "$SdkInclude\um",
    '/winmd', $Winmd
) + $Refs + @("$Spike\app.idl")
& $Midlrt @MidlrtArgs
if ($LASTEXITCODE -ne 0) { throw "midlrt failed with exit $LASTEXITCODE" }
$Stubs = Join-Path $Work 'stubs'
New-Item -ItemType Directory -Force -Path $Stubs | Out-Null
$CppWinRTArgs = @('-input', $Winmd, '-reference', $SdkUnion, '-output', '.', '-component', $Stubs, '-prefix')
Push-Location $Gen
try {
    & $CppWinRTExe @CppWinRTArgs
if ($LASTEXITCODE -ne 0) { throw "cppwinrt failed with exit $LASTEXITCODE" }
} finally {
    Pop-Location
}
if (-not (Test-Path "$Gen\scuwpp.App.g.h")) { throw 'cppwinrt produced no scuwpp.App.g.h' }

Write-Host '=== 3. Compile audio probe ==='
$Sources = @(
    "$Spike\App.cpp",
    "$Spike\AudioProbe.cpp",
    "$RepoRoot\spike1\Logger.cpp",
    "$Spike\module.cpp"
)
$CommonArgs = @(
    '/nologo', '/W3', '/EHsc', '/std:c++20', '/MT',
    '/DWINAPI_FAMILY=WINAPI_FAMILY_APP',
    '/D__WRL_NO_DEFAULT_LIB__',
    '/DAL_LIBTYPE_STATIC',
    '/DUNICODE', '/D_UNICODE',
    "/I$Gen",
    "/I$Spike",
    "/I$RepoRoot\spike1",
    "/I$OpenALInclude",
    "/I$SdkInclude\um",
    "/I$SdkInclude\shared",
    "/I$SdkInclude\winrt",
    "/I$SdkInclude\cppwinrt",
    '/c'
)
$Objects = @()
foreach ($src in $Sources) {
    $obj = Join-Path $ObjDir ([IO.Path]::GetFileNameWithoutExtension($src) + '.obj')
    Write-Host "  cl $src"
    & cl.exe @CommonArgs "/Fo$obj" $src
    if ($LASTEXITCODE -ne 0) { throw "cl.exe failed on $src" }
    $Objects += $obj
}
$ExePath = Join-Path $Layout "$Name.exe"
$UmLib = "$KitsRoot\Lib\$SdkVersion\um\x64"
$UcrtLib = "$KitsRoot\Lib\$SdkVersion\ucrt\x64"
$LinkArgs = @(
    '/nologo',
    "/OUT:$ExePath",
    '/APPCONTAINER',
    '/SUBSYSTEM:WINDOWS,6.02',
    'WindowsApp.lib',
    'avrt.lib',
    'ws2_32.lib',
    'ole32.lib',
    'uuid.lib',
    'OpenAL32.lib',
    "/LIBPATH:$($OpenALLib.Directory.FullName)",
    "/LIBPATH:$UmLib",
    "/LIBPATH:$UcrtLib"
) + $Objects
& link.exe @LinkArgs
if ($LASTEXITCODE -ne 0) { throw "link.exe failed with exit $LASTEXITCODE" }
if (-not (Test-Path $ExePath)) { throw 'link produced no executable' }

Write-Host '=== 4. Assemble package ==='
$PackageVersion = "0.1.$PackageBuild.0"
$ManifestText = Get-Content "$Spike\AppxManifest.xml" -Raw
$ManifestText = $ManifestText.Replace('Version="0.1.0.0"', "Version=`"$PackageVersion`"")
Set-Content -Path "$Layout\AppxManifest.xml" -Value $ManifestText -NoNewline
Copy-Item $Winmd $Layout
Copy-Item "$RepoRoot\spike1\Assets" "$Layout\Assets" -Recurse
$LicenseOut = Join-Path $Layout 'licenses\OpenAL'
New-Item -ItemType Directory -Force -Path $LicenseOut | Out-Null
Copy-Item (Join-Path $SourceDir 'COPYING') $LicenseOut -Force
Copy-Item (Join-Path $SourceDir 'LICENSE.*') $LicenseOut -Force
Copy-Item (Join-Path $SourceDir 'fmt-11.2.0\LICENSE') (Join-Path $LicenseOut 'LICENSE.fmt') -Force
Copy-Item (Join-Path $SourceDir 'gsl\LICENSE') (Join-Path $LicenseOut 'LICENSE.gsl') -Force
$BuildInfo = @(
    "packageVersion=$PackageVersion",
    "openalCommit=$OpenALCommit",
    "openalSourceSha256=$OpenALSha",
    "openalXboxFix=$OpenALFix",
    'openalFixGuard=inspected in core/helpers.cpp',
    'backendBuild=WASAPI and Null compiled; runtime must prove Added "wasapi" for playback',
    'linkage=static OpenAL and /MT CRT',
    'license=OpenAL Soft LGPLv2; notices in licenses/OpenAL and relink objects in separate ZIP',
    "relinkPackage=$Name-relink.zip",
    'assetScan=PENDING',
    'verification=Windows CI build only; not console-verified'
)
Set-Content -Path "$Layout\audio-build-info.txt" -Value $BuildInfo

Write-Host '=== Scanning final layout for prohibited game assets ==='
$ForbiddenLayout = Get-ChildItem $Layout -Recurse -File | Where-Object {
    $relative = $_.FullName.Substring($Layout.Length).TrimStart('\', '/')
    $isOwnAppIcon = $relative -match '(?i)^Assets[\\/]'
    -not $isOwnAppIcon -and (
        $relative -match '(?i)(^|[\\/])(gfx|patches|files|isos|mods)([\\/]|$)' -or
        $_.Extension -match '(?i)^\.(iso|bin|cue|img|rom|mp4|avi|mkv|png|jpe?g|gif|bmp|wav|ogg|flac|ttf|otf)$'
    )
}
if ($ForbiddenLayout) {
    $ForbiddenLayout | ForEach-Object { Write-Host "Forbidden layout asset: $($_.FullName)" }
    throw 'Final MSIX layout contains prohibited game assets'
}
$BuildInfo = $BuildInfo | ForEach-Object { if ($_ -eq 'assetScan=PENDING') { 'assetScan=PASS' } else { $_ } }
Set-Content -Path "$Layout\audio-build-info.txt" -Value $BuildInfo

Write-Host '=== 5. Pack and sign ==='
$MsixPath = Join-Path $BuildRoot "$Name.msix"
& $MakeAppx pack /d $Layout /p $MsixPath
if ($LASTEXITCODE -ne 0) { throw "makeappx failed with exit $LASTEXITCODE" }
$PfxPath = $env:SCUWPP_PFX_PATH
$PfxPassword = $env:SCUWPP_PFX_PASSWORD
if ([string]::IsNullOrWhiteSpace($PfxPath)) { throw "SCUWPP_PFX_PATH is required." }
if ([string]::IsNullOrEmpty($PfxPassword)) { throw "SCUWPP_PFX_PASSWORD is required." }
if (-not (Test-Path $PfxPath)) { throw "Signing certificate not found at $PfxPath" }
& $SignTool sign /fd SHA256 /a /f $PfxPath /p $PfxPassword $MsixPath
if ($LASTEXITCODE -ne 0) { throw "signtool failed with exit $LASTEXITCODE" }
$Certificate = [System.Security.Cryptography.X509Certificates.X509Certificate2]::new($PfxPath, $PfxPassword)
$CerPath = Join-Path $BuildRoot 'SCUWPP-dev.cer'
[IO.File]::WriteAllBytes($CerPath, $Certificate.Export([System.Security.Cryptography.X509Certificates.X509ContentType]::Cert))
$Certificate.Dispose()
Write-Host "=== Done: $MsixPath ==="

Write-Host '=== 6. Assemble LGPL relink package ==='
$RelinkRoot = Join-Path $Work 'relink'
$RelinkZip = Join-Path $BuildRoot "$Name-relink.zip"
if (Test-Path $RelinkRoot) { Remove-Item $RelinkRoot -Recurse -Force }
if (Test-Path $RelinkZip) { Remove-Item $RelinkZip -Force }
New-Item -ItemType Directory -Force -Path $RelinkRoot | Out-Null
Copy-Item ($OpenALLib.FullName) $RelinkRoot -Force
Copy-Item $Objects $RelinkRoot -Force
Copy-Item $Archive $RelinkRoot -Force
Copy-Item (Join-Path $SourceDir 'COPYING') $RelinkRoot -Force
Copy-Item (Join-Path $SourceDir 'LICENSE.*') $RelinkRoot -Force
Copy-Item (Join-Path $Layout 'audio-build-info.txt') $RelinkRoot -Force
Copy-Item (Join-Path $Spike 'RELINK.md') $RelinkRoot -Force
Copy-Item (Join-Path $Spike 'App.cpp') $RelinkRoot -Force
Copy-Item (Join-Path $Spike 'App.h') $RelinkRoot -Force
Copy-Item (Join-Path $Spike 'AudioProbe.cpp') $RelinkRoot -Force
Copy-Item (Join-Path $Spike 'AudioProbe.h') $RelinkRoot -Force
Copy-Item (Join-Path $Spike 'module.cpp') $RelinkRoot -Force
Copy-Item (Join-Path $Spike 'app.idl') $RelinkRoot -Force
Copy-Item (Join-Path $Spike 'AppxManifest.xml') $RelinkRoot -Force
Copy-Item (Join-Path $Spike 'scripts\build-windows.ps1') $RelinkRoot -Force
Copy-Item (Join-Path $RepoRoot 'spike1\Logger.cpp') $RelinkRoot -Force
Copy-Item (Join-Path $RepoRoot 'spike1\Logger.h') $RelinkRoot -Force
Copy-Item (Join-Path $RepoRoot 'spike1\pch.h') $RelinkRoot -Force
Compress-Archive -Path "$RelinkRoot\*" -DestinationPath $RelinkZip -Force
if (-not (Test-Path $RelinkZip)) { throw 'LGPL relink package was not produced' }
Write-Host "=== Done: $RelinkZip ==="
