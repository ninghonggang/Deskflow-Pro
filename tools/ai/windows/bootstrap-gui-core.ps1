$ErrorActionPreference = 'SilentlyContinue'
Get-Process deskflow, deskflow-core | Stop-Process -Force
Start-Sleep -Seconds 3
Start-Process -FilePath 'C:\Program Files\Deskflow\deskflow.exe'
Start-Sleep -Seconds 35
Get-Process deskflow, deskflow-core | ForEach-Object { "$($_.Name) pid=$($_.Id)" }
Get-NetTCPConnection -LocalPort 24800 -State Listen -ErrorAction SilentlyContinue | ForEach-Object { "LISTEN $($_.OwningProcess)" }
Get-NetTCPConnection -RemoteAddress 192.168.0.53 -RemotePort 24800 -State Established -ErrorAction SilentlyContinue | ForEach-Object { "ESTABLISHED_TO_MAC" }