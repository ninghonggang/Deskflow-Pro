$ErrorActionPreference = 'Continue'
$meshIni = Join-Path $env:USERPROFILE 'mesh-outbound-client.ini'
Write-Output "=== mesh ini ==="
if (Test-Path $meshIni) { Get-Content $meshIni } else { Write-Output "MISSING $meshIni" }
$meshTls = Join-Path $env:USERPROFILE 'tls'
Write-Output "=== mesh tls dir ==="
if (Test-Path $meshTls) { Get-ChildItem $meshTls | ForEach-Object { $_.FullName } } else { Write-Output "MISSING $meshTls" }
foreach ($p in @(
  'C:\ProgramData\Deskflow Pro\tls\deskflow-pro.pem',
  'C:\ProgramData\Deskflow\tls\deskflow.pem',
  'C:\ProgramData\Deskflow Pro\tls\deskflow.pem'
)) {
  Write-Output "cert $p exists=$(Test-Path $p)"
}
Write-Output "=== deskflow-core mesh processes ==="
Get-CimInstance Win32_Process -Filter "Name='deskflow-core.exe'" | ForEach-Object {
  if ($_.CommandLine -match 'mesh-outbound') { $_.ProcessId; $_.CommandLine }
}
Write-Output "=== TCP to Mac :24800 ==="
Get-NetTCPConnection -RemoteAddress 192.168.0.53 -RemotePort 24800 -ErrorAction SilentlyContinue |
  Format-Table LocalPort, State, OwningProcess -AutoSize