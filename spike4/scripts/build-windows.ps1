param(
    [Parameter(Mandatory=$true)][string]$RepoRoot,
    [Parameter(Mandatory=$true)][string]$OutDir,
    [Parameter(Mandatory=$false)][ValidateRange(0, 65535)][int]$PackageBuild = 0
)

$ErrorActionPreference = 'Stop'
$PSDefaultParameterValues['*:ErrorAction'] = 'Stop'
$ProgressPreference = 'SilentlyContinue'

$OpenALCommit = 'f27113ef16e91bb384e0bd68b1ff87717f85b334'
$OpenALFix = 'c14554f4afaadf6e551026297c1905d9aa3ae3fd'
$OpenALSha = '7c3eec8ab7c18b7b5c02dc33f3ec7dedd86fc491b66b6ca1fcdf3822636fe0b3'

$Spike = Join-Path $RepoRoot 'spike4'
$Work = "$OutDir.work"
$ObjDir = Join-Path $Work 'obj'
$Layout = $OutDir
$BuildRoot = Split-Path $Layout -Parent
$Name = 'SCUWPPGLProbe'
New-Item -ItemType Directory -Force -Path $Work, $ObjDir, $Layout, $BuildRoot | Out-Null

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
$MakeAppx = "$SdkBin\makeappx.exe"
$SignTool = "$SdkBin\signtool.exe"
foreach ($tool in @($MakeAppx, $SignTool)) {
    if (-not (Test-Path $tool)) { throw "SDK tool not found: $tool" }
}
Write-Host "Using Windows SDK $SdkVersion"

function Install-PinnedZip {
    param([string]$Url, [string]$Sha256, [string]$Destination)
    $archive = Join-Path $Work ([IO.Path]::GetFileName($Url))
    if (-not (Test-Path $archive)) { Invoke-WebRequest -Uri $Url -OutFile $archive }
    $actual = (Get-FileHash -Algorithm SHA256 $archive).Hash.ToLowerInvariant()
    if ($actual -ne $Sha256.ToLowerInvariant()) { throw "SHA-256 mismatch for $Url`: $actual" }
    if (Test-Path $Destination) { Remove-Item $Destination -Recurse -Force }
    Expand-Archive -Path $archive -DestinationPath $Destination
    Write-Host "Verified $Url"
}

function Install-PinnedFile {
    param([string]$Url, [string]$Sha256, [string]$Destination)
    if (-not (Test-Path $Destination)) { Invoke-WebRequest -Uri $Url -OutFile $Destination }
    $actual = (Get-FileHash -Algorithm SHA256 $Destination).Hash.ToLowerInvariant()
    if ($actual -ne $Sha256.ToLowerInvariant()) { throw "SHA-256 mismatch for $Url`: $actual" }
    Write-Host "Verified $Url"
}

Write-Host '=== 1. Download pinned SDL3-UWP and Mesa-UWP artifacts ==='
$SDL_SHA = 'f4c22b3c091b71aebe07812bb14f520305b01ab4ea351ece35859b798df60743'
$MESA_SHA = 'fa21af753668225f1d7c6f180e51f3f1066a5bf01a5a8bb9e6f97e9186d2b083'
$SdlZip = 'https://github.com/XboxEmulationHub/SDL3-UWP/releases/download/release-uwp-3.4.22-1/SDL-UWP.zip'
$MesaZip = 'https://github.com/XboxEmulationHub/mesa-uwp/releases/download/26.3.1/26.3.1.zip'
Install-PinnedZip -Url $SdlZip -Sha256 $SDL_SHA -Destination (Join-Path $Work 'sdl')
Install-PinnedZip -Url $MesaZip -Sha256 $MESA_SHA -Destination (Join-Path $Work 'mesa')

$DXIL_SHA = '0daf173c97c81641632976de55ff6a7a5259799f34a2bc46edc9d71386f38053'
$DXIL_LICENSE_SHA = 'd6cf034775b75d795d128680b60c6b51808d376a680a1f14713684c0c13eabbb'
$DXIL_COMMIT = '0ec87d2406b47743772e2787654275a6f6c0e284'
$DXIL_URL = "https://raw.githubusercontent.com/worleydl/uwp-dep/$DXIL_COMMIT/x64/bin/dxil.dll"
$DXIL_LICENSE_URL = "https://raw.githubusercontent.com/worleydl/uwp-dep/$DXIL_COMMIT/lic/DXIL-LICENSE.txt"
$DxilPath = Join-Path $Work 'dxil.dll'
$DxilLicensePath = Join-Path $Work 'DXIL-LICENSE.txt'
Invoke-WebRequest -Uri $DXIL_URL -OutFile $DxilPath
$actual = (Get-FileHash -Algorithm SHA256 $DxilPath).Hash.ToLowerInvariant()
if ($actual -ne $DXIL_SHA) { throw "DXIL SHA-256 mismatch: $actual" }
$DxilSignature = Get-AuthenticodeSignature $DxilPath
if ($DxilSignature.Status -ne 'Valid' -or $DxilSignature.SignerCertificate.Subject -notmatch 'CN=Microsoft Corporation') {
    throw "DXIL signature verification failed: $($DxilSignature.Status) $($DxilSignature.SignerCertificate.Subject)"
}
Invoke-WebRequest -Uri $DXIL_LICENSE_URL -OutFile $DxilLicensePath
$actual = (Get-FileHash -Algorithm SHA256 $DxilLicensePath).Hash.ToLowerInvariant()
if ($actual -ne $DXIL_LICENSE_SHA) { throw "DXIL license SHA-256 mismatch: $actual" }
Write-Host "Verified Microsoft DXIL signature and pinned license"

Write-Host '=== 2. Download pinned Corretto and LWJGL artifacts ==='
$JdkVersion = '25.0.5.1.2'
$JdkSha256 = '7536e55e8cd5f43ad2f91ece72255afb55cd1d467406c3019c49f518675ce24f'
$JdkUrl = "https://corretto.aws/downloads/resources/$JdkVersion/amazon-corretto-$JdkVersion-windows-x64-jdk.zip"
$JdkZip = Join-Path $Work 'corretto-win.zip'
Install-PinnedFile -Url $JdkUrl -Sha256 $JdkSha256 -Destination $JdkZip
$JdkExtract = Join-Path $Work 'jdk'
if (-not (Test-Path $JdkExtract)) { Expand-Archive -Path $JdkZip -DestinationPath $JdkExtract }
$JdkDir = Get-ChildItem $JdkExtract -Directory | Select-Object -First 1 -ExpandProperty FullName
if (-not $JdkDir) { throw 'Corretto zip layout unexpected' }

$LwjglVersion = '3.4.3'
$LwjglSha = '46eeca5471833c3cf5da3c1da015b41e3bb3eb16dd3da03f366886da10096751'
$LwjglSdlSha = 'dcb33abcbd946553176bb668be80d7adc60cb9d919ab5c71fb01fc51cacc4c8f'
$LwjglOpenglSha = 'a92cf30f25b6fb6066f3508511f83c5c4fe2a0cff14fc2e7373bc1f6c726374f'
$LwjglOpusSha = '11d1975a613b14374d157d698adf43a93f2ee618a3d526d3c0e1e9df697a0663'
$LwjglOpenalSha = '4a0049c8554d6890718fee76507572f2f9f8f3f6144d25d7d2ea76bccc2d9605'
$LwjglNativeSha = '19949bca7b780f55e5d2db12ac061a7657a4c1b7c860c30607f5406e7017aa2b'
$LwjglOpenglNativeSha = '0e082b9203ca4112c740735789cc4dd9dcaf2032212b64ba9089ac7dca035a40'
$LwjglMimallocNativeSha = 'cdd7741c3e9716bb4a1f6516da5a8e68e857bd9b52afe99fdd9bd91ee7566710'
$LwjglStbNativeSha = '28dc585f78f577c9773078bd7545d3e97700dfaa2f440c2e31f286321e26063d'
$LwjglOpusNativeSha = 'fc0e9d025c768912326799f0c3735cfd17ee0626507dbbb0e72bb6131e2baecc'
$OpusDllSha = 'bc1240dfd016ad78be063973de87eb3e82ef9bbe0a05205685300df778ff8acb'
$JavaLibDir = Join-Path $Work 'java-libs'
New-Item -ItemType Directory -Force -Path $JavaLibDir | Out-Null
$MavenRoot = "https://repo1.maven.org/maven2/org/lwjgl"
Install-PinnedFile -Url "$MavenRoot/lwjgl/$LwjglVersion/lwjgl-$LwjglVersion.jar" -Sha256 $LwjglSha -Destination (Join-Path $JavaLibDir "lwjgl-$LwjglVersion.jar")
Install-PinnedFile -Url "$MavenRoot/lwjgl-sdl/$LwjglVersion/lwjgl-sdl-$LwjglVersion.jar" -Sha256 $LwjglSdlSha -Destination (Join-Path $JavaLibDir "lwjgl-sdl-$LwjglVersion.jar")
Install-PinnedFile -Url "$MavenRoot/lwjgl-opengl/$LwjglVersion/lwjgl-opengl-$LwjglVersion.jar" -Sha256 $LwjglOpenglSha -Destination (Join-Path $JavaLibDir "lwjgl-opengl-$LwjglVersion.jar")
Install-PinnedZip -Url "$MavenRoot/lwjgl/$LwjglVersion/lwjgl-$LwjglVersion-natives-windows.jar" -Sha256 $LwjglNativeSha -Destination (Join-Path $Work 'lwjgl-native')
Install-PinnedZip -Url "$MavenRoot/lwjgl-opengl/$LwjglVersion/lwjgl-opengl-$LwjglVersion-natives-windows.jar" -Sha256 $LwjglOpenglNativeSha -Destination (Join-Path $Work 'lwjgl-opengl-native')
Install-PinnedZip -Url "$MavenRoot/lwjgl-mimalloc/$LwjglVersion/lwjgl-mimalloc-$LwjglVersion-natives-windows.jar" -Sha256 $LwjglMimallocNativeSha -Destination (Join-Path $Work 'lwjgl-mimalloc-native')
Install-PinnedZip -Url "$MavenRoot/lwjgl-stb/$LwjglVersion/lwjgl-stb-$LwjglVersion-natives-windows.jar" -Sha256 $LwjglStbNativeSha -Destination (Join-Path $Work 'lwjgl-stb-native')
Install-PinnedZip -Url "$MavenRoot/lwjgl-opus/$LwjglVersion/lwjgl-opus-$LwjglVersion-natives-windows.jar" -Sha256 $LwjglOpusNativeSha -Destination (Join-Path $Work 'lwjgl-opus-native')

$EngineOut = Join-Path $Work 'engine-output'
& (Join-Path $RepoRoot 'engine\scripts\build-engine.ps1') -RepoRoot $RepoRoot -OutDir $EngineOut
if ($LASTEXITCODE -ne 0) { throw 'Engine build failed' }
$EngineCommit = (Get-Content (Join-Path $RepoRoot 'engine\upstream-commit.txt') -Raw).Trim()
function Assert-EngineJarHash {
    param([string]$Name, [string]$Expected)
    $path = Join-Path $EngineOut "libs\$Name"
    $actual = (Get-FileHash -Algorithm SHA256 $path).Hash.ToLowerInvariant()
    if ($actual -ne $Expected.ToLowerInvariant()) { throw "Engine LWJGL SHA-256 mismatch for ${Name}: $actual" }
}
Assert-EngineJarHash -Name "lwjgl-$LwjglVersion.jar" -Expected $LwjglSha
Assert-EngineJarHash -Name "lwjgl-sdl-$LwjglVersion.jar" -Expected $LwjglSdlSha
Assert-EngineJarHash -Name "lwjgl-opengl-$LwjglVersion.jar" -Expected $LwjglOpenglSha
Assert-EngineJarHash -Name "lwjgl-opus-$LwjglVersion.jar" -Expected $LwjglOpusSha
Assert-EngineJarHash -Name "lwjgl-openal-$LwjglVersion.jar" -Expected $LwjglOpenalSha

$SdlDll = Get-ChildItem (Join-Path $Work 'sdl') -Recurse -File -Filter 'SDL3.dll' | Select-Object -First 1
$SdlLib = Get-ChildItem (Join-Path $Work 'sdl') -Recurse -File -Filter 'SDL3.lib' | Select-Object -First 1
$SdlHeader = Get-ChildItem (Join-Path $Work 'sdl') -Recurse -File -Filter 'SDL.h' | Select-Object -First 1
if (-not $SdlDll -or -not $SdlLib -or -not $SdlHeader) { throw 'SDL release layout is incomplete' }
$SdlInclude = $SdlHeader.Directory.Parent.FullName
$SdlLibDir = $SdlLib.Directory.FullName

Write-Host '=== 3. Locate Microsoft VCLibs framework in the Windows SDK ==='
$FrameworkRoots = @(
    "${env:ProgramFiles(x86)}\Microsoft SDKs\Windows Kits\10\ExtensionSDKs",
    (Join-Path $KitsRoot 'ExtensionSDKs')
) | Select-Object -Unique
$FrameworkFiles = @()
foreach ($root in $FrameworkRoots) {
    Write-Host "Searching $root"
    if (Test-Path $root) {
        $FrameworkFiles += Get-ChildItem $root -Recurse -File -Filter 'Microsoft.VCLibs.140.00_*_x64__8wekyb3d8bbwe.appx' -ErrorAction SilentlyContinue
    }
}
$Framework = $FrameworkFiles |
    Where-Object { $_.FullName -notmatch '\\Debug\\' } |
    Sort-Object {
        if ($_.Name -match '_(\d+\.\d+\.\d+\.\d+)_x64__') { [version]($Matches[1]) } else { [version]'0.0.0.0' }
    } -Descending |
    Select-Object -First 1
$FrameworkSource = 'Windows SDK'
$FrameworkSha = ''
if (-not $Framework) {
    $FrameworkSource = 'pinned Microsoft-signed mirror'
    $FrameworkSha = '9c17b521f9d690a1f504da5108ed6eec5669eb3a8fd1331eef43e40d84e74283'
    $FrameworkUrl = 'https://raw.githubusercontent.com/harryeffinpotter/PC-Gaming-Redists/main/Microsoft.VCLibs.140.00_14.0.33519.0_x64.appx'
    $FallbackPath = Join-Path $Work 'Microsoft.VCLibs.140.00_14.0.33519.0_x64__8wekyb3d8bbwe.appx'
    Invoke-WebRequest -Uri $FrameworkUrl -OutFile $FallbackPath
    $actual = (Get-FileHash -Algorithm SHA256 $FallbackPath).Hash.ToLowerInvariant()
    if ($actual -ne $FrameworkSha) { throw "VCLibs framework SHA-256 mismatch: $actual" }
    $Framework = Get-Item $FallbackPath
    Write-Host "Using pinned VCLibs fallback with verified SHA-256 $FrameworkSha"
}
if (-not $FrameworkSha) { $FrameworkSha = (Get-FileHash -Algorithm SHA256 $Framework.FullName).Hash.ToLowerInvariant() }
$Signature = Get-AuthenticodeSignature $Framework.FullName
if ($Signature.Status -ne 'Valid' -or $Signature.SignerCertificate.Subject -notmatch 'CN=Microsoft Corporation') {
    throw "VCLibs framework signature verification failed: $($Signature.Status) $($Signature.SignerCertificate.Subject)"
}
Write-Host "Verified Microsoft framework signature: $($Signature.SignerCertificate.Subject)"
if ($Framework.Name -notmatch '^Microsoft\.VCLibs\.140\.00_(\d+\.\d+\.\d+\.\d+)_x64__8wekyb3d8bbwe\.appx$') {
    throw "Unexpected VCLibs framework filename: $($Framework.Name)"
}
$FrameworkVersion = $Matches[1]
$FrameworkOut = Join-Path $BuildRoot $Framework.Name
Copy-Item $Framework.FullName $FrameworkOut -Force
Write-Host "Using Microsoft VCLibs $FrameworkVersion`: $($Framework.Name)"

Write-Host '=== 4. Build pinned dynamic OpenAL Soft for UWP x64 ==='
$OpenALArchive = Join-Path $Work 'openal-soft.tar.gz'
Install-PinnedFile -Url "https://github.com/kcat/openal-soft/archive/$OpenALCommit.tar.gz" -Sha256 $OpenALSha -Destination $OpenALArchive
$OpenALSource = Join-Path $Work "openal-soft-$OpenALCommit"
if (Test-Path $OpenALSource) { Remove-Item $OpenALSource -Recurse -Force }
& tar.exe -xzf $OpenALArchive -C $Work
if ($LASTEXITCODE -ne 0) { throw 'OpenAL source extraction failed' }
$Helpers = Get-Content (Join-Path $OpenALSource 'core\helpers.cpp') -Raw
if (-not $Helpers.Contains('__argc') -or -not $Helpers.Contains('__wargv')) {
    throw 'OpenAL __wargv guard is missing from the pinned source'
}
$OpenALBuild = Join-Path $Work 'openal-build'
if (Test-Path $OpenALBuild) { Remove-Item $OpenALBuild -Recurse -Force }
$CppWinRTPackage = Join-Path $Work 'cppwinrt-package'
New-Item -ItemType Directory -Force -Path $CppWinRTPackage | Out-Null
$CppWinRTInclude = (Join-Path $SdkInclude 'cppwinrt').Replace('\', '/')
Set-Content -Path (Join-Path $CppWinRTPackage 'cppwinrtConfig.cmake') -Value (@(
    'add_library(Microsoft::CppWinRT INTERFACE IMPORTED)',
    "set_target_properties(Microsoft::CppWinRT PROPERTIES INTERFACE_INCLUDE_DIRECTORIES `"$CppWinRTInclude`")"
) -join "`n")
$ConfigureLog = Join-Path $Work 'openal-configure.log'
$CMakeArgs = @(
    '-S', $OpenALSource,
    '-B', $OpenALBuild,
    '-G', 'Ninja',
    '-DCMAKE_SYSTEM_NAME=WindowsStore',
    '-DCMAKE_SYSTEM_VERSION=10.0',
    "-Dcppwinrt_DIR=$CppWinRTPackage",
    '-DCMAKE_BUILD_TYPE=Release',
    '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL',
    '-DCMAKE_SHARED_LINKER_FLAGS=/APPCONTAINER avrt.lib',
    '-DLIBTYPE=SHARED',
    '-DFORCE_STATIC_VCRT=OFF',
    '-DALSOFT_BUILD_ROUTER=OFF',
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
if ($LASTEXITCODE -ne 0) { throw 'OpenAL dynamic build failed' }
$OpenALDll = Get-ChildItem $OpenALBuild -Recurse -File -Filter 'OpenAL32.dll' | Select-Object -First 1
if (-not $OpenALDll) { throw 'OpenAL dynamic library was not produced' }
$OpenALImports = & dumpbin.exe /nologo /imports $OpenALDll.FullName | Out-String
if ($LASTEXITCODE -ne 0) { throw 'OpenAL import inspection failed' }
$OpenALExports = & dumpbin.exe /nologo /exports $OpenALDll.FullName | Out-String
if ($LASTEXITCODE -ne 0) { throw 'OpenAL export inspection failed' }
if ($OpenALImports -match '(?i)WINMM\.dll') { throw 'OpenAL UWP DLL unexpectedly imports WINMM.dll' }
if ($OpenALImports -notmatch '(?i)VCRUNTIME140\.dll|api-ms-win-crt') { throw 'OpenAL dynamic CRT imports were not found' }
foreach ($export in @('alcOpenDevice', 'alcCreateContext', 'alGenSources', 'alSourcePlay')) {
    if ($OpenALExports -notmatch [regex]::Escape($export)) { throw "OpenAL export missing: $export" }
}
$OpenALDllSha = (Get-FileHash -Algorithm SHA256 $OpenALDll.FullName).Hash.ToLowerInvariant()
Set-Content -Path (Join-Path $BuildRoot 'openal-dll-inspection.txt') -Value (@('=== IMPORTS ===', $OpenALImports, '=== EXPORTS ===', $OpenALExports) -join "`n")
Copy-Item $OpenALArchive (Join-Path $BuildRoot 'openal-soft-source.tar.gz') -Force
Write-Host "Verified dynamic UWP OpenAL DLL SHA-256 $OpenALDllSha"

Write-Host '=== 5. Compile Java SDL smoke and non-XAML probe ==='
$JavaClasses = Join-Path $Work 'java-classes'
New-Item -ItemType Directory -Force -Path $JavaClasses | Out-Null
$JavaClasspath = (@((Join-Path $EngineOut 'lod-engine.jar')) + @(Get-ChildItem (Join-Path $EngineOut 'libs') -Filter '*.jar' | ForEach-Object { $_.FullName })) -join ';'
& javac --release 25 -cp $JavaClasspath -d $JavaClasses "$Spike\java\scuwpp\SdlSmoke.java" "$Spike\java\scuwpp\EngineSdlSmoke.java"
if ($LASTEXITCODE -ne 0) { throw 'javac failed for SDL smoke sources' }
& jar --create --file (Join-Path $JavaLibDir 'sdl-smoke.jar') -C $JavaClasses .
if ($LASTEXITCODE -ne 0) { throw 'jar creation failed for sdl-smoke.jar' }

$Sources = @(
    "$Spike\ProbeMain.cpp",
    "$Spike\GlProbe.cpp",
    "$RepoRoot\spike1\Logger.cpp",
    "$RepoRoot\spike1\JvmHost.cpp"
)
$CommonArgs = @(
    '/nologo', '/W3', '/EHsc', '/MD',
    '/DWINAPI_FAMILY=WINAPI_FAMILY_APP',
    '/DUNICODE', '/D_UNICODE', '/DWIN32_LEAN_AND_MEAN', '/DNOMINMAX',
    "/I$SdlInclude",
    "/I$RepoRoot\spike1",
    "/I$JdkDir\include",
    "/I$JdkDir\include\win32",
    "/I$Spike",
    "/I$SdkInclude\um",
    "/I$SdkInclude\shared",
    "/I$SdkInclude\winrt",
    "/I$SdkInclude\cppwinrt",
    '/c'
)
$Objects = @()
foreach ($src in $Sources) {
    $obj = Join-Path $ObjDir ([IO.Path]::GetFileNameWithoutExtension($src) + '.obj')
    $args = @($CommonArgs)
    if ([IO.Path]::GetFileName($src) -eq 'ProbeMain.cpp') {
        $args += '/std:c++17'
        $args += '/ZW'
    } else {
        $args += '/std:c++20'
    }
    Write-Host "  cl $src $($args -join ' ')"
    & cl.exe @args "/Fo$obj" $src
    if ($LASTEXITCODE -ne 0) { throw "cl.exe failed on $src" }
    $Objects += $obj
}

$ExePath = Join-Path $Layout "$Name.exe"
$WinmdPath = Join-Path $Layout "$Name.winmd"
$UmLib = "$KitsRoot\Lib\$SdkVersion\um\x64"
$UcrtLib = "$KitsRoot\Lib\$SdkVersion\ucrt\x64"
$LinkArgs = @(
    '/nologo',
    "/OUT:$ExePath",
    '/APPCONTAINER',
    '/SUBSYSTEM:WINDOWS,6.02',
    '/WINMD',
    "/WINMDFILE:$WinmdPath",
    'WindowsApp.lib',
    'ws2_32.lib',
    'SDL3.lib',
    "/LIBPATH:$SdlLibDir",
    "/LIBPATH:$UmLib",
    "/LIBPATH:$UcrtLib"
)
if (${env:VCToolsInstallDir}) {
    $LinkArgs += "/LIBPATH:${env:VCToolsInstallDir}\lib\x64\store"
    $LinkArgs += "/LIBPATH:${env:VCToolsInstallDir}\lib\x64\store\references"
}
$LinkArgs += $Objects
Write-Host "  link -> $ExePath"
& link.exe @LinkArgs
if ($LASTEXITCODE -ne 0) { throw "link.exe failed with exit $LASTEXITCODE" }
if (-not (Test-Path $ExePath)) { throw 'link produced no executable' }
if (-not (Test-Path $WinmdPath)) { Write-Host '::warning::link produced no WinMD; CoreApplication entry point will be tested on hardware' }

Write-Host '=== 6. Assemble minimal package layout ==='
$PackageVersion = "0.1.$PackageBuild.0"
$ManifestText = Get-Content "$Spike\AppxManifest.xml" -Raw
if (-not $ManifestText.Contains('Version="0.1.0.0"')) { throw 'Expected manifest version was not found' }
$ManifestText = $ManifestText.Replace('Version="0.1.0.0"', "Version=`"$PackageVersion`"")
$ManifestText = $ManifestText.Replace('VCLIBS_MIN_VERSION', $FrameworkVersion)
Set-Content -Path "$Layout\AppxManifest.xml" -Value $ManifestText -NoNewline
Copy-Item "$RepoRoot\spike1\Assets" "$Layout\Assets" -Recurse
Copy-Item $SdlDll.FullName $Layout -Force
foreach ($dll in @('opengl32.dll', 'libgallium_wgl.dll', 'z-1.dll')) {
    $file = Get-ChildItem (Join-Path $Work 'mesa') -Recurse -File -Filter $dll | Select-Object -First 1
    if (-not $file) { throw "Mesa release is missing $dll" }
    Copy-Item $file.FullName $Layout -Force
}
Copy-Item $DxilPath $Layout -Force
$AppLibOut = Join-Path $Layout 'app\libs'
New-Item -ItemType Directory -Force -Path $AppLibOut | Out-Null
Copy-Item (Join-Path $EngineOut 'lod-engine.jar') (Join-Path $Layout 'app\lod-engine.jar') -Force
Copy-Item (Join-Path $EngineOut 'libs\*.jar') $AppLibOut -Force
Copy-Item (Join-Path $JavaLibDir 'sdl-smoke.jar') $AppLibOut -Force
Copy-Item (Join-Path $EngineOut 'engine-build-info.txt') $Layout -Force
$EngineLicenseOut = Join-Path $Layout 'licenses\Engine'
New-Item -ItemType Directory -Force -Path $EngineLicenseOut | Out-Null
Copy-Item (Join-Path $EngineOut 'licenses\*') $EngineLicenseOut -Recurse -Force
Copy-Item (Join-Path $Work 'lwjgl-native\windows\x64\org\lwjgl\lwjgl.dll') $Layout -Force
Copy-Item (Join-Path $Work 'lwjgl-opengl-native\windows\x64\org\lwjgl\opengl\lwjgl_opengl.dll') $Layout -Force
Copy-Item (Join-Path $Work 'lwjgl-mimalloc-native\windows\x64\org\lwjgl\mimalloc\mimalloc.dll') $Layout -Force
Copy-Item (Join-Path $Work 'lwjgl-stb-native\windows\x64\org\lwjgl\stb\lwjgl_stb.dll') $Layout -Force
$OpusDll = Join-Path $Work 'lwjgl-opus-native\windows\x64\org\lwjgl\opus\opus.dll'
$actual = (Get-FileHash -Algorithm SHA256 $OpusDll).Hash.ToLowerInvariant()
if ($actual -ne $OpusDllSha) { throw "Opus DLL SHA-256 mismatch: $actual" }
Copy-Item $OpusDll $Layout -Force
Copy-Item $OpenALDll.FullName (Join-Path $Layout 'OpenAL.dll') -Force
$CrtSearchRoots = @(
    (Join-Path ${env:VCToolsInstallDir} 'bin\Hostx64\x64'),
    (Join-Path ${env:VCToolsInstallDir} '..\..\..\Redist\MSVC')
) | Where-Object { Test-Path $_ }
$AtomicWaitDll = Get-ChildItem $CrtSearchRoots -Recurse -File -Filter 'msvcp140_atomic_wait.dll' | Select-Object -First 1
if (-not $AtomicWaitDll) { throw 'MSVCP140_ATOMIC_WAIT.dll was not found in the OpenAL MSVC toolset/redist' }
Copy-Item $AtomicWaitDll.FullName (Join-Path $Layout 'msvcp140_atomic_wait.dll') -Force
$AtomicWaitSha = (Get-FileHash -Algorithm SHA256 $AtomicWaitDll.FullName).Hash.ToLowerInvariant()
$MvcLicenseOut = Join-Path $Layout 'licenses\MSVC'
New-Item -ItemType Directory -Force -Path $MvcLicenseOut | Out-Null
$VCRedistNotice = Join-Path ${env:VCToolsInstallDir} '..\..\..\Auxiliary\VS.redist.txt'
if (Test-Path $VCRedistNotice) { Copy-Item $VCRedistNotice (Join-Path $MvcLicenseOut 'VS.redist.txt') -Force }
Set-Content -Path (Join-Path $MvcLicenseOut 'atomic-wait-source.txt') -Value (@(
    "source=$($AtomicWaitDll.FullName)",
    "sha256=$AtomicWaitSha",
    'Microsoft Visual C++ Redistributable CRT; toolset redistribution notices are included when present.'
) -join "`n")

$JreDir = Join-Path $Layout 'jre'
New-Item -ItemType Directory -Force -Path $JreDir | Out-Null
foreach ($d in @('bin', 'lib', 'conf')) {
    $src = Join-Path $JdkDir $d
    if (Test-Path $src) { Copy-Item $src $JreDir -Recurse }
}
foreach ($crt in @('msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll')) {
    $src = Join-Path $JdkDir "bin\$crt"
    if (Test-Path $src) {
        Copy-Item $src $Layout -Force
        $serverDir = Join-Path $JreDir 'bin\server'
        if (Test-Path $serverDir) { Copy-Item $src $serverDir -Force }
    }
}

New-Item -ItemType Directory -Force -Path "$Layout\licenses" | Out-Null
Copy-Item "$Spike\licenses\*" "$Layout\licenses" -Recurse -Force
New-Item -ItemType Directory -Force -Path "$Layout\licenses\DXIL" | Out-Null
Copy-Item $DxilLicensePath "$Layout\licenses\DXIL\LICENSE.txt" -Force
$CorrettoLicenseOut = Join-Path $Layout 'licenses\Corretto'
New-Item -ItemType Directory -Force -Path $CorrettoLicenseOut | Out-Null
foreach ($file in @('LICENSE', 'ADDITIONAL_LICENSE_INFO', 'ASSEMBLY_EXCEPTION')) {
    Copy-Item (Join-Path $JdkDir $file) $CorrettoLicenseOut -Force
}
Copy-Item (Join-Path $JdkDir 'legal') (Join-Path $CorrettoLicenseOut 'legal') -Recurse
if (Test-Path $WinmdPath) { Write-Host "Packaging $WinmdPath" }

$BuildInfo = @(
    "packageVersion=$PackageVersion",
    "correttoVersion=$JdkVersion",
    "correttoSha256=$JdkSha256",
    "lwjglVersion=$LwjglVersion",
    "lwjglSha256=$LwjglSha",
    "lwjglSdlSha256=$LwjglSdlSha",
    "lwjglOpenglSha256=$LwjglOpenglSha",
    "lwjglOpusSha256=$LwjglOpusSha",
    "lwjglOpenalSha256=$LwjglOpenalSha",
    "lwjglNativeSha256=$LwjglNativeSha",
    "lwjglOpenglNativeSha256=$LwjglOpenglNativeSha",
    "lwjglMimallocNativeSha256=$LwjglMimallocNativeSha",
    "lwjglStbNativeSha256=$LwjglStbNativeSha",
    "lwjglOpusNativeSha256=$LwjglOpusNativeSha",
    "opusDllSha256=$OpusDllSha",
    "openalCommit=$OpenALCommit",
    "openalSourceSha256=$OpenALSha",
    "openalXboxFix=$OpenALFix",
    "openalDllSha256=$OpenALDllSha",
    "openalLinkage=dynamic UWP x64 WASAPI; LWJGL loads OpenAL.dll function pointers",
    "openalInspection=openal-dll-inspection.txt",
    "openalCorrespondingSource=openal-soft-source.tar.gz",
    "msvcAtomicWaitSha256=$AtomicWaitSha",
    "msvcAtomicWaitSource=$($AtomicWaitDll.FullName)",
    "javaSdlSmoke=scuwpp.EngineSdlSmoke",
    "engineUpstreamCommit=$EngineCommit",
    "engineBuildInfo=engine-build-info.txt",
    "sdlRelease=release-uwp-3.4.22-1",
    "sdlSha256=$SDL_SHA",
    "mesaRelease=26.3.1",
    "mesaSha256=$MESA_SHA",
    "mesaCommit=f7979bc051a6620167a6034cb279bac28aeadcb7",
    "dxilSource=worleydl/uwp-dep@$DXIL_COMMIT",
    "dxilSha256=$DXIL_SHA",
    "dxilLicenseSha256=$DXIL_LICENSE_SHA",
    "dxilSignature=Microsoft Corporation verified",
    "vclibsFramework=$($Framework.Name)",
    "vclibsMinVersion=$FrameworkVersion",
    "vclibsSource=$FrameworkSource",
    "vclibsSha256=$FrameworkSha",
    "vclibsSignature=Microsoft Corporation verified",
    'assetScan=PENDING',
    'verification=Windows CI build only; not console-verified'
)
Set-Content -Path "$Layout\probe-build-info.txt" -Value $BuildInfo

Write-Host '=== Scanning Java JARs for bundled native binaries ==='
foreach ($jarFile in Get-ChildItem (Join-Path $AppLibOut '*.jar')) {
    $entries = & jar tf $jarFile.FullName
    if ($LASTEXITCODE -ne 0) { throw "Cannot inspect Java JAR: $($jarFile.Name)" }
    $nativeEntries = $entries | Where-Object { $_ -match '(?i)\.(dll|so|dylib)$' }
    if ($nativeEntries) {
        $nativeEntries | ForEach-Object { Write-Host "Unexpected native JAR entry: $($_)" }
        throw "Java JAR contains bundled native binaries: $($jarFile.Name)"
    }
}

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
Set-Content -Path "$Layout\probe-build-info.txt" -Value $BuildInfo
Get-ChildItem $Layout | Select-Object Name, Length

Write-Host '=== 7. Pack and sign ==='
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
Write-Host "=== Framework: $FrameworkOut ==="
