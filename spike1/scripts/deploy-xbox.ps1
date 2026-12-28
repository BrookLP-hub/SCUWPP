# ============================================================================
# SCUWPP Spike 1 - deploy-xbox.ps1
# Sidesteps the flaky VS remote debugger: uploads the MSIX over the Xbox
# Device Portal REST API. Run from spike1\ root:
#   powershell -ExecutionPolicy Bypass -File scripts\deploy-xbox.ps1 -XboxIp 10.0.0.42 -XboxPort 11443
#
# Prereqs on the console (one-time):
#   1. Dev Home -> Device Portal -> enable (note IP + port, use the HTTPS one).
#   2. Device Portal web UI -> Certificates -> Add -> build\SCUWPP-dev.cer
#   3. Dev Home -> Settings -> "Treat UWP apps as games by default" ON
#      (raises the RAM governor ceiling; Game Mode still needs expandedResources,
#       which this package declares).
# ============================================================================
param(
  [Parameter(Mandatory = $true)][string]$XboxIp,
  [int]$XboxPort = 11443
)
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")

$msix = "build\SCUWPP-Spike1.msix"
if (-not (Test-Path $msix)) { throw "missing $msix - run scripts\package.ps1 first" }

# Dev Mode Device Portal uses a self-signed cert; ignore TLS trust for LAN.
if (-not ("TrustAllCertsPolicy" -as [type])) {
  Add-Type @"
using System.Net; using System.Security.Cryptography.X509Certificates;
public class TrustAllCertsPolicy : ICertificatePolicy {
  public bool CheckValidationResult(System.Net.ServicePoint sp,
    System.Security.Cryptography.X509Certificates.X509Certificate cert,
    System.Net.WebRequest req, int problem) { return true; }
}
"@
  [System.Net.ServicePointManager]::CertificatePolicy = New-Object TrustAllCertsPolicy
}
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$base = "https://${XboxIp}:${XboxPort}"

Write-Host "[deploy] uploading $msix to $base ..."
$uri = "$base/api/app/packagemanager/upload?synchronous=true"
try {
  # -Form requires PowerShell 7+. If this throws on 5.1, the curl.exe fallback below runs.
  $result = Invoke-RestMethod -Method Post -Uri $uri -Form @{ signedPackage = Get-Item $msix } -TimeoutSec 600
} catch {
  Write-Warning "[deploy] Invoke-RestMethod -Form failed ($($_.Exception.Message)); falling back to curl.exe"
  & curl.exe -k -s -X POST -F "signedPackage=@${msix}" $uri
  if ($LASTEXITCODE -ne 0) { throw "curl.exe upload failed" }
  $result = $null
}

if ($result) { Write-Host "[deploy] upload response: $($result | ConvertTo-Json -Compress)" }
Start-Sleep -Seconds 5

Write-Host "[deploy] installed apps matching SCUWPP:"
$apps = Invoke-RestMethod -Method Get -Uri "$base/api/app/packagemanager/apps"
$apps.InstalledPackages | Where-Object { $_.PackageFullName -match "SCUWPP" } | Format-List PackageFullName, InstallPath

Write-Host "[deploy] to launch: Device Portal -> Apps -> SCUWPP Spike 1 -> Play" -ForegroundColor Green
Write-Host "[deploy] to watch logs live:  telnet ${XboxIp} 9001   (from the same LAN PC)"
Write-Host "[deploy] to fetch artifacts:  Device Portal -> File Explorer ->"
Write-Host "    LocalAppData/...SCUWPPSpike1.../LocalState/{scuwpp.log, jit.log, spike1-result.txt}"
