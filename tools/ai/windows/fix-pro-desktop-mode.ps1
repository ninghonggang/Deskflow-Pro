# Desktop-mode flags only — GUI owns symmetric mesh (pairing, outbound ini, TLS). Do not write mesh-outbound-client.ini here.
$ErrorActionPreference = 'Stop'
$conf = Join-Path $env:APPDATA 'Deskflow\Deskflow.conf'
if (-not (Test-Path $conf)) {
  Write-Output "ERROR: missing $conf"
  exit 1
}
$raw = Get-Content $conf -Raw -Encoding UTF8
$raw = $raw -replace 'processMode=0', 'processMode=1'
$raw = $raw -replace 'startCoreWithGui=false', 'startCoreWithGui=true'
Set-Content -Path $conf -Value $raw -Encoding UTF8
Write-Output 'OK processMode=1 startCoreWithGui=true'

Stop-ScheduledTask -TaskName deskflowcore -ErrorAction SilentlyContinue
Get-Process -Name deskflow-core -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 2
Start-ScheduledTask -TaskName deskflowgui -ErrorAction SilentlyContinue
if (-not (Get-Process -Name deskflow -ErrorAction SilentlyContinue)) {
  $gui = 'C:\Program Files\Deskflow\deskflow.exe'
  if (Test-Path $gui) { Start-Process -FilePath $gui }
}