# Headless symmetric mesh on Win: server + mesh-outbound to Mac (no duplicate GUI mesh).
$ErrorActionPreference = 'Stop'
$core = 'C:\Program Files\Deskflow\deskflow-core.exe'
$fix = Join-Path $PSScriptRoot 'fix-mesh-two-computer-layout.ps1'
if (-not (Test-Path $fix)) { $fix = Join-Path $env:USERPROFILE 'fix-mesh-two-computer-layout.ps1' }
& $fix | Out-Null
$meshIni = Join-Path $env:USERPROFILE 'mesh-outbound-client.ini'
Stop-Process -Name deskflow -Force -ErrorAction SilentlyContinue
Get-Process deskflow-core -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Seconds 2
Start-Process -FilePath $core -ArgumentList @('server') -WindowStyle Hidden
Start-Sleep -Seconds 3
$iniArg = ($meshIni -replace '\\', '/')
Start-Process -FilePath $core -ArgumentList @('client', '--new-instance', '-s', $iniArg) -WindowStyle Hidden
Start-Sleep -Seconds 8
Get-Process deskflow-core -ErrorAction SilentlyContinue | ForEach-Object {
  $cmd = (Get-CimInstance Win32_Process -Filter "ProcessId=$($_.Id)").CommandLine
  "pid=$($_.Id) $cmd"
}