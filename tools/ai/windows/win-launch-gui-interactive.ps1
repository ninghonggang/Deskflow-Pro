$ErrorActionPreference = 'Stop'
$gui = 'C:\Program Files\Deskflow\deskflow.exe'
$settingsDir = 'C:\Program Files\Deskflow\settings'
$roamingPro = Join-Path $env:APPDATA 'Deskflow Pro\Deskflow Pro.conf'
$layoutRepo = Join-Path $env:USERPROFILE 'deskflow-server.conf'
if (-not (Test-Path $layoutRepo)) {
  $layoutRepo = Join-Path $PSScriptRoot 'deskflow-server.conf'
}

if (-not (Test-Path $gui)) { throw "missing $gui" }

Get-Process deskflow, deskflow-core -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 2

New-Item -ItemType Directory -Force -Path $settingsDir | Out-Null
if (Test-Path $roamingPro) {
  Copy-Item $roamingPro (Join-Path $settingsDir 'Deskflow Pro.conf') -Force
}
if (Test-Path $layoutRepo) {
  Copy-Item $layoutRepo (Join-Path $settingsDir 'deskflow-pro-server.conf') -Force
}

$taskName = 'DeskflowProInteractiveGui'
Unregister-ScheduledTask -TaskName $taskName -Confirm:$false -ErrorAction SilentlyContinue
$action = New-ScheduledTaskAction -Execute $gui
$principal = New-ScheduledTaskPrincipal -UserId $env:USERNAME -LogonType Interactive -RunLevel Limited
$st = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -StartWhenAvailable
Register-ScheduledTask -TaskName $taskName -Action $action -Principal $principal -Settings $st -Force | Out-Null
Start-ScheduledTask -TaskName $taskName
$meshFix = Join-Path $PSScriptRoot 'fix-mesh-two-computer-layout.ps1'
if (Test-Path $meshFix) {
  & powershell -NoProfile -ExecutionPolicy Bypass -File $meshFix 2>$null
}
Get-Process deskflow-core -ErrorAction SilentlyContinue | ForEach-Object {
  $cmd = (Get-CimInstance Win32_Process -Filter "ProcessId=$($_.Id)" -ErrorAction SilentlyContinue).CommandLine
  if ($cmd -match 'mesh-outbound-client\.ini' -and $_.SessionId -eq 0) {
    Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue
  }
}
Start-Sleep -Seconds 20
Get-Process deskflow, deskflow-core -ErrorAction SilentlyContinue | ForEach-Object {
  "$($_.Name) pid=$($_.Id) session=$($_.SessionId)"
}
Get-NetTCPConnection -LocalPort 24800 -State Listen -ErrorAction SilentlyContinue | ForEach-Object {
  "LISTEN pid=$($_.OwningProcess)"
}