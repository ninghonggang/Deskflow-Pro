$ErrorActionPreference = 'Stop'
$conf = Join-Path $env:APPDATA 'Deskflow\Deskflow.conf'
$raw = Get-Content $conf -Raw -Encoding UTF8
$raw = $raw -replace 'lastPeerHost=192\.168\.0\.53', 'lastPeerHost=192.168.0.123'
$raw = $raw -replace 'lastPeerHost=192\.168\.0\.17', 'lastPeerHost=192.168.0.123'
Set-Content -Path $conf -Value $raw -Encoding UTF8
$mesh = Join-Path $env:USERPROFILE 'mesh-outbound-client.ini'
if (Test-Path $mesh) {
  (Get-Content $mesh) -replace 'remoteHost=.*', 'remoteHost=192.168.0.123' | Set-Content $mesh -Encoding UTF8
}
Get-Process deskflow, deskflow-core -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 2
$gui = 'C:\Program Files\Deskflow\deskflowgui.exe'
if (Test-Path $gui) { Start-Process $gui }
Write-Output 'OK lastPeerHost=192.168.0.123 mesh remoteHost=192.168.0.123'