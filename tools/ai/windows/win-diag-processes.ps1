Get-Process deskflow,deskflow-core -ErrorAction SilentlyContinue | ForEach-Object {
  $p = $_
  $cmd = (Get-CimInstance Win32_Process -Filter "ProcessId=$($p.Id)" -ErrorAction SilentlyContinue).CommandLine
  "$($p.ProcessName) $($p.Id) $cmd"
}
$conf = Join-Path $env:APPDATA 'Deskflow\Deskflow.conf'
if (Test-Path $conf) {
  '--- Deskflow.conf pairing/symmetric ---'
  Select-String -Path $conf -Pattern 'symmetricMesh|lastPeerHost|groupKey|computerName' | ForEach-Object { $_.Line }
}
$mesh = Join-Path $env:USERPROFILE 'mesh-outbound-client.ini'
if (Test-Path $mesh) {
  '--- mesh-outbound-client.ini ---'
  Get-Content $mesh
}