# Start Win -> Mac mesh outbound core (DESKTOP-0J9OKKC on Mac server). Interactive session.
$ErrorActionPreference = 'Stop'
$core = 'C:\Program Files\Deskflow\deskflow-core.exe'
$meshIni = Join-Path $env:USERPROFILE 'mesh-outbound-client.ini'
if (-not (Test-Path $meshIni)) {
  & "$PSScriptRoot\fix-mesh-two-computer-layout.ps1"
}
if (-not (Test-Path $meshIni)) { throw "missing mesh ini" }
$meshIniLaunch = ($meshIni -replace '\\', '/')
Get-Process deskflow-core -ErrorAction SilentlyContinue | ForEach-Object {
  $cmd = (Get-CimInstance Win32_Process -Filter "ProcessId=$($_.Id)" -ErrorAction SilentlyContinue).CommandLine
  if ($cmd -match '\bclient\b' -and $cmd -notmatch '\bserver\b') {
    Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue
  }
}
Start-Process -FilePath $core -ArgumentList @('client', '--new-instance', '-s', $meshIniLaunch) -WindowStyle Hidden
Start-Sleep -Seconds 5
Get-Process deskflow-core -ErrorAction SilentlyContinue | ForEach-Object {
  $cmd = (Get-CimInstance Win32_Process -Filter "ProcessId=$($_.Id)" -ErrorAction SilentlyContinue).CommandLine
  "core pid=$($_.Id) cmd=$cmd"
}
Write-Output 'OK'