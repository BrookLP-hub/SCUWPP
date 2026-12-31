param(
    [Parameter(Mandatory=$true)][string]$RepoRoot,
    [Parameter(Mandatory=$true)][string]$OutDir
)

$ErrorActionPreference = 'Stop'
$PSDefaultParameterValues['*:ErrorAction'] = 'Stop'

$EngineRoot = Join-Path $RepoRoot 'engine'
$Commit = (Get-Content (Join-Path $EngineRoot 'upstream-commit.txt') -Raw).Trim()
$Work = "$OutDir.work"
$Upstream = Join-Path $Work 'Severed-Chains'
$Output = $OutDir
New-Item -ItemType Directory -Force -Path $Work, $Output | Out-Null

if (-not (Test-Path (Join-Path $Upstream '.git'))) {
    Write-Host "=== Fetching pinned Severed Chains source $Commit ==="
    git clone --filter=blob:none --no-checkout https://github.com/Legend-of-Dragoon-Modding/Severed-Chains.git $Upstream
    if ($LASTEXITCODE -ne 0) { throw "git clone failed" }
}
& git -C $Upstream checkout --detach $Commit
if ($LASTEXITCODE -ne 0) { throw "git checkout $Commit failed" }
& git -C $Upstream reset --hard $Commit
if ($LASTEXITCODE -ne 0) { throw "git reset failed" }
& git -C $Upstream clean -fdx
if ($LASTEXITCODE -ne 0) { throw "git clean failed" }

Write-Host "=== Applying SCUWPP headless patch ==="
& git -C $Upstream apply --check (Join-Path $EngineRoot 'patches\scuwpp-headless.patch')
if ($LASTEXITCODE -ne 0) { throw "SCUWPP patch does not apply to $Commit" }
& git -C $Upstream apply (Join-Path $EngineRoot 'patches\scuwpp-headless.patch')
if ($LASTEXITCODE -ne 0) { throw "SCUWPP patch failed" }

Write-Host "=== Applying SCUWPP disc image patch ==="
& git -C $Upstream apply --check (Join-Path $EngineRoot 'patches\scuwpp-disc-images.patch')
if ($LASTEXITCODE -ne 0) { throw "SCUWPP disc image patch does not apply to $Commit" }
& git -C $Upstream apply (Join-Path $EngineRoot 'patches\scuwpp-disc-images.patch')
if ($LASTEXITCODE -ne 0) { throw "SCUWPP disc image patch failed" }

Write-Host "=== Applying SCUWPP renderer probe patch ==="
& git -C $Upstream apply --check (Join-Path $EngineRoot 'patches\scuwpp-renderer-probe.patch')
if ($LASTEXITCODE -ne 0) { throw "SCUWPP renderer probe patch does not apply to $Commit" }
& git -C $Upstream apply (Join-Path $EngineRoot 'patches\scuwpp-renderer-probe.patch')
if ($LASTEXITCODE -ne 0) { throw "SCUWPP renderer probe patch failed" }

Write-Host "=== Applying SCUWPP boot probe patch ==="
& git -C $Upstream apply --check (Join-Path $EngineRoot 'patches\scuwpp-boot-probe.patch')
if ($LASTEXITCODE -ne 0) { throw "SCUWPP boot probe patch does not apply to $Commit" }
& git -C $Upstream apply (Join-Path $EngineRoot 'patches\scuwpp-boot-probe.patch')
if ($LASTEXITCODE -ne 0) { throw "SCUWPP boot probe patch failed" }

$SmokeDir = Join-Path $Upstream 'src\main\java\scuwpp'
New-Item -ItemType Directory -Force -Path $SmokeDir | Out-Null
Copy-Item (Join-Path $EngineRoot 'src\scuwpp\*.java') $SmokeDir -Force
Copy-Item (Join-Path $EngineRoot 'src\scuwpp-log4j2.xml') (Join-Path $Upstream 'src\main\resources') -Force

Write-Host "=== Building engine classes and dependency classpath ==="
Push-Location $Upstream
try {
    & .\gradlew.bat classes copyLibs --no-daemon
    if ($LASTEXITCODE -ne 0) { throw "Gradle engine build failed" }
} finally {
    Pop-Location
}

$EngineJar = Join-Path $Output 'lod-engine.jar'
& jar --create --file $EngineJar -C (Join-Path $Upstream 'build\classes\java\main') . -C (Join-Path $Upstream 'build\resources\main') .
if ($LASTEXITCODE -ne 0) { throw "jar creation failed" }

$LibOut = Join-Path $Output 'libs'
New-Item -ItemType Directory -Force -Path $LibOut | Out-Null
$Allowed = Get-Content (Join-Path $EngineRoot 'runtime-jars.txt') | Where-Object { $_.Trim() -ne '' }
foreach ($name in $Allowed) {
    $source = Join-Path $Upstream "build\libs\libs\$name"
    if (-not (Test-Path $source)) { throw "Required runtime jar is missing: $name" }
    $JarEntries = & jar tf $source
    if ($LASTEXITCODE -ne 0) { throw "Cannot inspect runtime jar: $name" }
    $NativeEntries = $JarEntries | Where-Object { $_ -match '(?i)\.(dll|so|dylib|exe)$' }
    if ($NativeEntries) {
        $NativeEntries | ForEach-Object { Write-Host "Native entry in ${name}: $_" }
        throw "Runtime jar contains desktop native code: $name"
    }
    Copy-Item $source $LibOut -Force
}

$LicenseOut = Join-Path $Output 'licenses'
New-Item -ItemType Directory -Force -Path $LicenseOut | Out-Null
Copy-Item (Join-Path $Upstream 'LICENSE') (Join-Path $LicenseOut 'Severed-Chains-AGPLv3.txt') -Force
Copy-Item (Join-Path $EngineRoot 'README.md') (Join-Path $LicenseOut 'SCUWPP-engine-source-notice.md') -Force
Copy-Item (Join-Path $EngineRoot 'patches\scuwpp-headless.patch') (Join-Path $LicenseOut 'scuwpp-headless.patch') -Force
Copy-Item (Join-Path $EngineRoot 'patches\scuwpp-disc-images.patch') (Join-Path $LicenseOut 'scuwpp-disc-images.patch') -Force
Copy-Item (Join-Path $EngineRoot 'patches\scuwpp-renderer-probe.patch') (Join-Path $LicenseOut 'scuwpp-renderer-probe.patch') -Force
Copy-Item (Join-Path $EngineRoot 'patches\scuwpp-boot-probe.patch') (Join-Path $LicenseOut 'scuwpp-boot-probe.patch') -Force

Write-Host "=== Scanning engine JAR for prohibited assets ==="
$Entries = & jar tf $EngineJar
if ($LASTEXITCODE -ne 0) { throw "jar tf failed" }
$Forbidden = $Entries | Where-Object {
    $_ -match '(?i)(^|/)(gfx|patches|files|isos|mods)(/|$)' -or
    $_ -match '(?i)\.(iso|bin|cue|img|rom|mp4|avi|mkv|png|jpe?g|gif|bmp|wav|ogg|flac|ttf|otf)$'
}
if ($Forbidden) {
    $Forbidden | ForEach-Object { Write-Host "Forbidden engine asset: $_" }
    throw "Engine JAR contains prohibited game assets"
}

$Info = @(
    "upstreamCommit=$Commit",
    "engineJarSHA256=$((Get-FileHash $EngineJar -Algorithm SHA256).Hash)",
    "runtimeJarCount=$($Allowed.Count)",
    "assetScan=PASS",
    "verification=Windows CI build only; not console-verified"
)
Set-Content -Path (Join-Path $Output 'engine-build-info.txt') -Value $Info
Write-Host "=== Engine build complete: $EngineJar ==="
