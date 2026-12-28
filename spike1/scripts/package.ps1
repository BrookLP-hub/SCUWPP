# ============================================================================
# SCUWPP Spike 1 - package.ps1
# Full pipeline: fetch Corretto 25 -> build native -> compile Java -> jlink
# runtime -> assemble layout -> makeappx -> sign. Run from spike1\ root:
#   powershell -ExecutionPolicy Bypass -File scripts\package.ps1
# Requires: VS x64 Native Tools env (for cl/link/makeappx/signtool via windows
# SDK paths - see $makeappx/$signtool below), Corretto 25 JDK download.
# ============================================================================
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")

$CorrettoUrl = "https://corretto.aws/downloads/resources/25.0.0.36.2/amazon-corretto-25.0.0.36.2-windows-x64-jdk.zip"
$CorrettoDir = "build\corretto"
$JdkDir = "build\corretto\jdk25"
$Layout = "build\layout"

# ---------------------------------------------------------------------------
if (-not (Test-Path "$JdkDir\bin\jlink.exe")) {
  Write-Host "[pkg] fetching Corretto 25 JDK..."
  New-Item -ItemType Directory -Force -Path $CorrettoDir | Out-Null
  $zip = "$CorrettoDir\jdk.zip"
  if (-not (Test-Path $zip)) {
    Invoke-WebRequest -Uri $CorrettoUrl -OutFile $zip
  }
  # tar, not Expand-Archive: PS 5.1's Expand-Archive hits a .NET overload bug
  # on this zip (seen on CI).
  & tar.exe -xf $zip -C $CorrettoDir
  $extracted = Get-ChildItem $CorrettoDir -Directory | Where-Object Name -like "*jdk*" | Select-Object -First 1
  Move-Item $extracted.FullName $JdkDir
}

# ---------------------------------------------------------------------------
Write-Host "[pkg] building native..."
& cmd /c "scripts\build.cmd"
if ($LASTEXITCODE -ne 0) { throw "native build failed" }

# ---------------------------------------------------------------------------
Write-Host "[pkg] compiling Java workload..."
$javac = "$JdkDir\bin\javac.exe"
New-Item -ItemType Directory -Force -Path "$Layout\app" | Out-Null
& $javac -d "$Layout\app" java\spike\JitTest.java
if ($LASTEXITCODE -ne 0) { throw "javac failed" }

# ---------------------------------------------------------------------------
Write-Host "[pkg] jlink-trimming runtime (java.base only for spike 1)..."
if (Test-Path "$Layout\jre") { Remove-Item -Recurse -Force "$Layout\jre" }
& "$JdkDir\bin\jlink.exe" --add-modules java.base --strip-debug --no-header-files --no-man-pages --compress zip-6 --output "$Layout\jre"
if ($LASTEXITCODE -ne 0) { throw "jlink failed" }

# ---------------------------------------------------------------------------
Write-Host "[pkg] assembling layout..."
Copy-Item build\SCUWPP.exe $Layout -Force
Copy-Item Package.appxmanifest "$Layout\AppxManifest.xml" -Force

# Placeholder logo set (exact-size solid PNGs; APPX1619 otherwise).
New-Item -ItemType Directory -Force -Path "$Layout\assets" | Out-Null
Add-Type -AssemblyName System.Drawing
foreach ($spec in @(
    @{ n = "Square44x44Logo.png";   w = 44;  h = 44  },
    @{ n = "Square71x71Logo.png";   w = 71;  h = 71  },
    @{ n = "Square150x150Logo.png"; w = 150; h = 150 },
    @{ n = "Wide310x150Logo.png";   w = 310; h = 150 },
    @{ n = "StoreLogo.png";         w = 50;  h = 50  })) {
  $bmp = New-Object System.Drawing.Bitmap($spec.w, $spec.h)
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.Clear([System.Drawing.Color]::FromArgb(32, 32, 32))
  $g.Dispose(); $bmp.Save("$Layout\assets\$($spec.n)", [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
}

# Corretto's jvm.dll needs the VC runtime; AppContainer cannot rely on
# per-machine installs, so ship the DLLs next to the exe.
foreach ($dll in "msvcp140.dll", "vcruntime140.dll", "vcruntime140_1.dll") {
  $src = "C:\Windows\System32\$dll"
  if (Test-Path $src) { Copy-Item $src $Layout -Force } else { Write-Warning "[pkg] $dll not found in System32" }
}

# ---------------------------------------------------------------------------
Write-Host "[pkg] locating SDK tools..."
$sdkRoot = "C:\Program Files (x86)\Windows Kits\10\bin"
$makeappx = Get-ChildItem $sdkRoot -Recurse -Filter makeappx.exe | Where-Object FullName -match "x64" | Sort-Object FullName -Descending | Select-Object -First 1
$signtool = Get-ChildItem $sdkRoot -Recurse -Filter signtool.exe | Where-Object FullName -match "x64" | Sort-Object FullName -Descending | Select-Object -First 1
if (-not $makeappx -or -not $signtool) { throw "makeappx/signtool not found under $sdkRoot" }

Write-Host "[pkg] makeappx..."
if (Test-Path build\SCUWPP-Spike1.msix) { Remove-Item build\SCUWPP-Spike1.msix -Force }
& $makeappx.FullName pack /d $Layout /p build\SCUWPP-Spike1.msix /nv
if ($LASTEXITCODE -ne 0) { throw "makeappx failed" }

# ---------------------------------------------------------------------------
Write-Host "[pkg] signing certificate..."
$Pfx = "..\certs\SCUWPP-dev.pfx"
if (-not (Test-Path $Pfx)) {
  # Fallback for local builds without the committed cert (NOT the CI path -
  # CI uses certs/SCUWPP-dev.pfx so every build is trusted by the console
  # after a one-time .cer install).
  $Pfx = "build\SCUWPP-dev.pfx"
  $cert = Get-ChildItem Cert:\CurrentUser\My | Where-Object Subject -eq "CN=SCUWPP Dev" | Select-Object -First 1
  if (-not $cert) {
    $cert = New-SelfSignedCertificate -Type Custom -Subject "CN=SCUWPP Dev" `
      -KeyUsage DigitalSignature -FriendlyName "SCUWPP dev signing" `
      -CertStoreLocation "Cert:\CurrentUser\My" `
      -TextExtension @("2.5.29.37={text}1.3.6.1.5.5.7.3.3", "2.5.29.19={text}")
    $pwd2 = ConvertTo-SecureString -String "dev" -Force -AsPlainText
    Export-PfxCertificate -Cert $cert -FilePath $Pfx -Password $pwd2 | Out-Null
    Export-Certificate -Cert $cert -FilePath "$PSScriptRoot\..\..\certs\SCUWPP-dev.cer" | Out-Null
  }
}
if (-not (Test-Path "..\certs\SCUWPP-dev.cer")) { throw "missing certs\SCUWPP-dev.cer" }
Write-Host "[pkg] using $Pfx (password: dev)"

Write-Host "[pkg] signing..."
& $signtool.FullName sign /fd SHA256 /f $Pfx /p dev build\SCUWPP-Spike1.msix
if ($LASTEXITCODE -ne 0) { throw "signtool failed" }

Write-Host ""
Write-Host "[pkg] DONE" -ForegroundColor Green
Write-Host "  MSIX: $PWD\build\SCUWPP-Spike1.msix"
Write-Host "  Cert: $PWD\build\SCUWPP-dev.cer   (install on console via Device Portal)"
Write-Host "  Next: powershell -File scripts\deploy-xbox.ps1 -XboxIp <ip> -XboxPort <port>"
