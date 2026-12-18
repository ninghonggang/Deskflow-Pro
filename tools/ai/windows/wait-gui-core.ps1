Start-ScheduledTask -TaskName deskflowgui -ErrorAction SilentlyContinue
Start-Sleep -Seconds 40
Get-Process deskflow, deskflow-core -ErrorAction SilentlyContinue | ForEach-Object { "$($_.Name) pid=$($_.Id)" }
Get-NetTCPConnection -LocalPort 24800 -ErrorAction SilentlyContinue | ForEach-Object { "LISTEN pid=$($_.OwningProcess)" }
Get-NetTCPConnection -RemotePort 24800 -State Established -ErrorAction SilentlyContinue | ForEach-Object { "TO_MAC $($_.RemoteAddress):$($_.RemotePort)" }