# spike1/scripts/build-windows.ps1 - native MSVC build of the Spike 1 MSIX.
#
#   build-windows.ps1 -RepoRoot <path> -OutDir <path>
#
# Runs on a GitHub Actions windows-latest runner (MSVC + Windows SDK
# preinstalled). Steps:
#   1. javac (JDK 25 from setup-java) -> JitTest.class
#   2. Fetch Corretto 25 Windows x64 JDK zip -> jre/ (bin, lib, conf)
#   3. Fetch Microsoft.Windows.CppWinRT NuGet -> cppwinrt.exe
#   4. midlrt: app.idl -> SCUWPP.winmd
#   5. cppwinrt: SCUWPP.winmd -> App.g.h, module.g.cpp, winrt/ projection
#   6. cl.exe /APPCONTAINER: App.cpp Logger.cpp JvmHost.cpp module.cpp -> SCUWPP.exe
#   7. Layout: manifest, winmd, assets, app/, jre/
#   8. makeappx pack + signtool sign -> SCUWPP-Spike1.msix
#
param(
    [Parameter(Mandatory=$true)][string]$RepoRoot,
    [Parameter(Mandatory=$true)][string]$OutDir,
    [Parameter(Mandatory=$false)][ValidateRange(0, 65535)][int]$PackageBuild = 0
)

$ErrorActionPreference = 'Stop'
$PSDefaultParameterValues['*:ErrorAction'] = 'Stop'

$Spike = Join-Path $RepoRoot 'spike1'
$Work  = "$OutDir.work"
$Gen   = Join-Path $Work 'gen'
$Layout = $OutDir
$Name  = 'SCUWPP'

New-Item -ItemType Directory -Force -Path $Work, $Gen, $Layout | Out-Null

# ---------------------------------------------------------------------------
# Locate Windows SDK tools
# ---------------------------------------------------------------------------
$KitsRoot = ${env:WindowsSdkDir}
if (-not $KitsRoot) { $KitsRoot = 'C:\Program Files (x86)\Windows Kits\10\' }
$SdkVersion = '10.0.22621.0'
# Fall back to whatever SDK version is actually installed.
if (-not (Test-Path "$KitsRoot\bin\$SdkVersion")) {
    $SdkVersion = Get-ChildItem "$KitsRoot\bin" -Directory |
        Where-Object { $_.Name -match '^10\.0\.' } |
        Sort-Object Name -Descending | Select-Object -First 1 -ExpandProperty Name
}
if (-not $SdkVersion) { throw "No Windows SDK found under $KitsRoot\bin" }
Write-Host "Using Windows SDK $SdkVersion"

$SdkBin   = "$KitsRoot\bin\$SdkVersion\x64"
$SdkInclude = "$KitsRoot\Include\$SdkVersion"
$SdkUnion   = "$KitsRoot\UnionMetadata\$SdkVersion"
$SdkRefs    = "$KitsRoot\References\$SdkVersion"

$Midlrt   = "$SdkBin\midlrt.exe"
$MakeAppx = "$SdkBin\makeappx.exe"
$SignTool = "$SdkBin\signtool.exe"
$MakePri  = "$SdkBin\makepri.exe"

foreach ($tool in @($Midlrt, $MakeAppx, $SignTool)) {
    if (-not (Test-Path $tool)) { throw "SDK tool not found: $tool" }
}

# ---------------------------------------------------------------------------
# 1. Java workload
# ---------------------------------------------------------------------------
Write-Host "=== 1. Compiling JitTest.java ==="
$AppClasses = Join-Path $Work 'app'
New-Item -ItemType Directory -Force -Path $AppClasses | Out-Null
& javac --release 25 -d $AppClasses "$Spike\java\spike\JitTest.java"
if ($LASTEXITCODE -ne 0) { throw "javac failed" }

# ---------------------------------------------------------------------------
# 2. Actual Severed Chains engine smoke (pinned source, no game assets)
# ---------------------------------------------------------------------------
Write-Host "=== 2. Building SCUWPP engine smoke ==="
$EngineOut = Join-Path $Work 'engine-output'
& (Join-Path $RepoRoot 'engine\scripts\build-engine.ps1') -RepoRoot $RepoRoot -OutDir $EngineOut
if ($LASTEXITCODE -ne 0) { throw "Engine build failed" }

# ---------------------------------------------------------------------------
# 3. Corretto 25 Windows runtime
# ---------------------------------------------------------------------------
Write-Host "=== 3. Fetching Corretto 25 ==="
$JdkZip = Join-Path $Work 'corretto-win.zip'
$JdkVersion = '25.0.5.1.2'
$JdkSha256 = '7536E55E8CD5F43AD2F91ECE72255AFB55CD1D467406C3019C49F518675CE24F'
$JdkUrl = "https://corretto.aws/downloads/resources/$JdkVersion/amazon-corretto-$JdkVersion-windows-x64-jdk.zip"
if (-not (Test-Path $JdkZip)) {
    Invoke-WebRequest -Uri $JdkUrl -OutFile $JdkZip
}
$ActualJdkSha256 = (Get-FileHash -Algorithm SHA256 $JdkZip).Hash
if ($ActualJdkSha256 -ne $JdkSha256) {
    throw "Corretto SHA-256 mismatch: expected $JdkSha256, got $ActualJdkSha256"
}
Write-Host "Verified Corretto $JdkVersion SHA-256"
$JdkExtract = Join-Path $Work 'jdk'
if (-not (Test-Path $JdkExtract)) {
    Expand-Archive -Path $JdkZip -DestinationPath $JdkExtract
}
$JdkDir = Get-ChildItem $JdkExtract -Directory | Select-Object -First 1 -ExpandProperty FullName
if (-not $JdkDir) { throw "Corretto zip layout unexpected" }

# ---------------------------------------------------------------------------
# 3. C++/WinRT: use the SDK's own cppwinrt.exe (matches SDK headers exactly)
# ---------------------------------------------------------------------------
# The SDK's cppwinrt.exe matches its own projection headers - no version
# mismatch static_assert. (NuGet fallback: the SDK headers on 10.0.26100
# report CPPWINRT_VERSION 2.0.250303.5, which does not exist on NuGet -
# closest is 2.0.250303.1 - so NuGet is not viable here.)
Write-Host "=== 3. Locating cppwinrt.exe ==="
$CppWinRTExe = "$SdkBin\cppwinrt.exe"
if (-not (Test-Path $CppWinRTExe)) { throw "cppwinrt.exe not found at $CppWinRTExe" }
Write-Host "Using cppwinrt: $CppWinRTExe"

# ---------------------------------------------------------------------------
# 4. midlrt: app.idl -> SCUWPP.winmd
# ---------------------------------------------------------------------------
Write-Host "=== 4. midlrt =="
$Winmd = Join-Path $Gen "$Name.winmd"
$Refs = @()
foreach ($contract in @('Windows.Foundation.FoundationContract', 'Windows.Foundation.UniversalApiContract')) {
    $refDir = "$SdkRefs\$contract"
    if (Test-Path $refDir) {
        Get-ChildItem $refDir -Recurse -Filter '*.winmd' | ForEach-Object { $Refs += "/reference"; $Refs += $_.FullName }
    }
}
$MidlrtArgs = @(
    '/winrt', '/nomidl', '/no_cpp',
    "/metadata_dir", $SdkUnion,
    "/I", "$SdkInclude\winrt",
    "/I", "$SdkInclude\shared",
    "/I", "$SdkInclude\um",
    '/winmd', $Winmd
) + $Refs + @("$Spike\app.idl")
& $Midlrt @MidlrtArgs
if ($LASTEXITCODE -ne 0) { throw "midlrt failed with exit $LASTEXITCODE" }
if (-not (Test-Path $Winmd)) { throw "midlrt produced no $Winmd" }

# ---------------------------------------------------------------------------
# 5. cppwinrt: SCUWPP.winmd -> projection headers + module.g.cpp
# ---------------------------------------------------------------------------
Write-Host "=== 5. cppwinrt ==="
# Match uwp-crossbuild gen-projection.sh: -output is the projection dir,
# -component is a SEPARATE dir for component stubs. Same dir for both has
# been observed to produce no App.g.h. Run from inside $Gen so relative
# output paths resolve correctly.
$Stubs = Join-Path $Work 'stubs'
New-Item -ItemType Directory -Force -Path $Stubs | Out-Null
$CppWinRTArgs = @(
    '-input', $Winmd,
    '-reference', $SdkUnion,
    '-output', '.',
    '-component', $Stubs,
    '-prefix'
)
Write-Host "  cppwinrt args: $($CppWinRTArgs -join ' ')"
Push-Location $Gen
try {
    & $CppWinRTExe @CppWinRTArgs 2>&1 | ForEach-Object { Write-Host "  $_" }
    if ($LASTEXITCODE -ne 0) { throw "cppwinrt failed with exit $LASTEXITCODE" }
} finally {
    Pop-Location
}
Write-Host "  Gen contents after cppwinrt:"
Get-ChildItem $Gen | ForEach-Object { Write-Host "    $($_.Name)" }
if (-not (Test-Path "$Gen\scuwpp.App.g.h")) { throw "cppwinrt produced no scuwpp.App.g.h (see Gen contents above)" }

# ---------------------------------------------------------------------------
# 6. cl.exe: compile + link SCUWPP.exe
# ---------------------------------------------------------------------------
Write-Host "=== 6. cl.exe compile + link ==="
$ObjDir = Join-Path $Work 'obj'
New-Item -ItemType Directory -Force -Path $ObjDir | Out-Null

$Sources = @(
    "$Spike\App.cpp",
    "$Spike\Logger.cpp",
    "$Spike\JvmHost.cpp",
    "$Spike\NativeProbe.cpp",
    "$Spike\module.cpp"
)

$CommonArgs = @(
    '/nologo', '/W3', '/EHsc', '/std:c++20',
    '/MT',
    '/DWINAPI_FAMILY=WINAPI_FAMILY_APP',
    '/D__WRL_NO_DEFAULT_LIB__',
    '/DUNICODE', '/D_UNICODE',
    "/I$Gen",
    "/I$Spike",
    "/I$JdkDir\include",
    "/I$JdkDir\include\win32",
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
    'ws2_32.lib',
    'd3d11.lib',
    'dxgi.lib',
    "/LIBPATH:$UmLib",
    "/LIBPATH:$UcrtLib"
) + $Objects

Write-Host "  link -> $ExePath"
& link.exe @LinkArgs
if ($LASTEXITCODE -ne 0) { throw "link.exe failed with exit $LASTEXITCODE" }
if (-not (Test-Path $ExePath)) { throw "link produced no $ExePath" }

# ---------------------------------------------------------------------------
# 7. Assemble layout
# ---------------------------------------------------------------------------
Write-Host "=== 7. Assembling layout ==="
$PackageVersion = "0.1.$PackageBuild.0"
$ManifestText = Get-Content "$Spike\AppxManifest.xml" -Raw
if (-not $ManifestText.Contains('Version="0.1.0.0"')) { throw "Expected manifest version 0.1.0.0 was not found" }
$ManifestText = $ManifestText.Replace('Version="0.1.0.0"', "Version=`"$PackageVersion`"")
Set-Content -Path "$Layout\AppxManifest.xml" -Value $ManifestText -NoNewline
Write-Host "Package version: $PackageVersion"
Copy-Item $Winmd $Layout
Copy-Item "$Spike\Assets" "$Layout\Assets" -Recurse
Copy-Item $AppClasses "$Layout\app" -Recurse
Copy-Item (Join-Path $EngineOut 'lod-engine.jar') (Join-Path $Layout 'app\lod-engine.jar') -Force
Copy-Item (Join-Path $EngineOut 'libs') (Join-Path $Layout 'app\libs') -Recurse -Force
Copy-Item (Join-Path $EngineOut 'licenses') (Join-Path $Layout 'licenses') -Recurse -Force
Copy-Item (Join-Path $EngineOut 'engine-build-info.txt') (Join-Path $Layout 'engine-build-info.txt') -Force
$CorrettoLicenseOut = Join-Path $Layout 'licenses\Corretto'
New-Item -ItemType Directory -Force -Path $CorrettoLicenseOut | Out-Null
foreach ($file in @('LICENSE', 'ADDITIONAL_LICENSE_INFO', 'ASSEMBLY_EXCEPTION')) {
    Copy-Item (Join-Path $JdkDir $file) $CorrettoLicenseOut -Force
}
Copy-Item (Join-Path $JdkDir 'legal') (Join-Path $CorrettoLicenseOut 'legal') -Recurse

$JreDir = Join-Path $Layout 'jre'
New-Item -ItemType Directory -Force -Path $JreDir | Out-Null
foreach ($d in @('bin', 'lib', 'conf')) {
    $src = Join-Path $JdkDir $d
    if (Test-Path $src) { Copy-Item $src $JreDir -Recurse }
}

# Copy CRT DLLs to package root AND jre/bin/server/ (same dir as jvm.dll).
# The AppContainer loader may search these locations when resolving jvm.dll's
# dependencies on VCRUNTIME140.dll / MSVCP140.dll. Whether desktop CRT DLLs
# can load from the package at runtime (vs static import at startup) is
# untested on console - this spike exists to find out.
foreach ($crt in @('msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll')) {
    $src = Join-Path $JdkDir "bin\$crt"
    if (Test-Path $src) {
        Copy-Item $src $Layout -Force
        $serverDir = Join-Path $JreDir 'bin\server'
        if (Test-Path $serverDir) { Copy-Item $src $serverDir -Force }
        Write-Host "  bundled $crt -> root + jre/bin/server/"
    }
}

Write-Host "=== Scanning final layout for prohibited game assets ==="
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
    throw "Final MSIX layout contains prohibited game assets"
}

Get-ChildItem $Layout | Select-Object Name, Length

# ---------------------------------------------------------------------------
# 8. Pack + sign
# ---------------------------------------------------------------------------
Write-Host "=== 8. makeappx pack + signtool sign ==="
$MsixPath = Join-Path (Split-Path $Layout -Parent) 'SCUWPP-Spike1.msix'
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
$CerPath = Join-Path (Split-Path $MsixPath -Parent) 'SCUWPP-dev.cer'
[IO.File]::WriteAllBytes($CerPath, $Certificate.Export([System.Security.Cryptography.X509Certificates.X509ContentType]::Cert))
$Certificate.Dispose()

Write-Host "=== Done: $MsixPath ==="
