$ErrorActionPreference = 'Stop'
$script = Join-Path $env:USERPROFILE 'win-mesh-outbound-core.ps1'
$taskName = 'DeskflowProMeshOut'
Unregister-ScheduledTask -TaskName $taskName -Confirm:$false -ErrorAction SilentlyContinue
$action = New-ScheduledTaskAction -Execute 'powershell.exe' -Argument "-NoProfile -ExecutionPolicy Bypass -File `"$script`""
$principal = New-ScheduledTaskPrincipal -UserId $env:USERNAME -LogonType Interactive -RunLevel Limited
Register-ScheduledTask -TaskName $taskName -Action $action -Principal $principal -Settings (New-ScheduledTaskSettingsSet -StartWhenAvailable) -Force | Out-Null
Start-ScheduledTask -TaskName $taskName
Start-Sleep -Seconds 8
Get-Content (Join-Path $env:USERPROFILE 'deploy-final.out') -Tail 3 -ErrorAction SilentlyContinue