# Point mesh-outbound (and main Deskflow.conf) at deskflow-pro.pem when present.
$ErrorActionPreference = 'Stop'
$proPem = 'C:\ProgramData\Deskflow Pro\tls\deskflow-pro.pem'
if (-not (Test-Path $proPem)) {
  Write-Output "ERROR: missing $proPem"
  exit 1
}
$targets = @(
  (Join-Path $env:USERPROFILE 'mesh-outbound-client.ini'),
  (Join-Path $env:LOCALAPPDATA 'Deskflow Pro\Deskflow Pro\mesh-outbound-client.ini'),
  (Join-Path $env:APPDATA 'Deskflow\Deskflow.conf'),
  (Join-Path $env:APPDATA 'Deskflow Pro\Deskflow Pro.conf')
)
foreach ($path in $targets) {
  if (-not (Test-Path $path)) { continue }
  $raw = Get-Content $path -Raw -Encoding UTF8
  $next = $raw -replace '(?i)deskflow\.pem', 'deskflow-pro.pem'
  if ($next -ne $raw) {
    Set-Content -Path $path -Value $next -Encoding UTF8 -NoNewline
    Write-Output "updated $path"
  }
}
Write-Output 'OK'