$ErrorActionPreference = 'Stop'
$roamingTls = Join-Path $env:APPDATA 'Deskflow Pro\tls'
$portableTls = 'C:\Program Files\Deskflow\settings\tls'
New-Item -ItemType Directory -Force -Path $roamingTls | Out-Null

$macServerFp = 'v2:sha256:057dd339bb3ca1e47f7db94c45a1894e77c1838be44b5f1ce0b04393c51bd41c'
foreach ($src in @(
  (Join-Path $env:PROGRAMDATA 'Deskflow\tls\trusted-clients'),
  (Join-Path $env:PROGRAMDATA 'Deskflow Pro\tls\trusted-clients'),
  (Join-Path $env:LOCALAPPDATA 'Deskflow\Deskflow\tls\trusted-clients')
)) {
  if (Test-Path $src) {
    Copy-Item $src (Join-Path $roamingTls 'trusted-clients') -Force
    break
  }
}
if (-not (Test-Path (Join-Path $roamingTls 'trusted-clients'))) {
  Set-Content -Path (Join-Path $roamingTls 'trusted-clients') -Value $macServerFp -Encoding UTF8
}
Set-Content -Path (Join-Path $roamingTls 'trusted-servers') -Value $macServerFp -Encoding UTF8

# Legacy portable path under Program Files — grant user write until next build uses Roaming tlsDir.
if (Test-Path 'C:\Program Files\Deskflow\settings') {
  New-Item -ItemType Directory -Force -Path $portableTls | Out-Null
  Copy-Item (Join-Path $roamingTls '*') $portableTls -Force
  icacls $portableTls /grant "${env:USERNAME}:(OI)(CI)M" /T | Out-Null
}

Get-Process deskflow,deskflow-core -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 2
& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $env:USERPROFILE 'win-launch-gui-interactive.ps1')
Write-Output "OK tls=$roamingTls"