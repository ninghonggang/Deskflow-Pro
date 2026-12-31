# Restart Deskflow GUI in interactive session 1 (server + mesh-outbound via AutoStart).
# Pairing/mesh ini are GUI-owned — do not edit mesh-outbound-client.ini here.
$ErrorActionPreference = 'Stop'
$gui = 'C:\Program Files\Deskflow\deskflow.exe'
Get-Process deskflow, deskflow-core -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 3
$conf = Join-Path $env:APPDATA 'Deskflow\Deskflow.conf'
if (Test-Path $conf) {
  $raw = Get-Content $conf -Raw -Encoding UTF8
  $raw = $raw -replace 'processMode=0', 'processMode=1'
  if ($raw -notmatch 'startCoreWithGui=true') {
    $raw = $raw -replace 'startCoreWithGui=false', 'startCoreWithGui=true'
  }
  Set-Content -Path $conf -Value $raw -Encoding UTF8
}
$taskName = 'DeskflowProInteractiveGui'
Unregister-ScheduledTask -TaskName $taskName -Confirm:$false -ErrorAction SilentlyContinue
$action = New-ScheduledTaskAction -Execute $gui
$principal = New-ScheduledTaskPrincipal -UserId $env:USERNAME -LogonType Interactive -RunLevel Limited
$st = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -StartWhenAvailable
Register-ScheduledTask -TaskName $taskName -Action $action -Principal $principal -Settings $st -Force | Out-Null
Start-ScheduledTask -TaskName $taskName
Start-Sleep -Seconds 25
Write-Output '--- processes ---'
Get-Process deskflow, deskflow-core -ErrorAction SilentlyContinue | ForEach-Object {
  $cmd = (Get-CimInstance Win32_Process -Filter "ProcessId=$($_.Id)" -ErrorAction SilentlyContinue).CommandLine
  "$($_.Name) pid=$($_.Id) session=$($_.SessionId) $cmd"
}
Write-Output '--- 24800 ---'
netstat -an | findstr 24800