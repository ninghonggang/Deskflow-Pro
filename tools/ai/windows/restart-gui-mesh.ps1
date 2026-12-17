$ErrorActionPreference = 'SilentlyContinue'
Stop-ScheduledTask -TaskName deskflowcore
Get-Process deskflow-core | Stop-Process -Force
Stop-Process -Name deskflow -Force
Start-Sleep -Seconds 3
Start-ScheduledTask -TaskName deskflowgui
Start-Sleep -Seconds 25
Write-Output '=== processes ==='
Get-Process deskflow, deskflow-core | Format-Table Name, Id -AutoSize
Write-Output '=== listen 24800 ==='
Get-NetTCPConnection -LocalPort 24800 -State Listen | Format-Table OwningProcess -AutoSize
Write-Output '=== established to 24800 ==='
Get-NetTCPConnection -RemotePort 24800 -State Established | Format-Table LocalAddress, RemoteAddress -AutoSize