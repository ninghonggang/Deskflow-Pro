$ErrorActionPreference = 'Stop'
$log = 'C:/Users/nhg/mesh-outbound-run.log'
$core = 'C:\Program Files\Deskflow\deskflow-core.exe'
$ini = Join-Path $env:USERPROFILE 'mesh-outbound-client.ini'
Get-Process deskflow-core -ErrorAction SilentlyContinue | ForEach-Object {
  $cmd = (Get-CimInstance Win32_Process -Filter "ProcessId=$($_.Id)").CommandLine
  if ($cmd -match 'mesh-outbound-client\.ini') { Stop-Process -Id $_.Id -Force }
}
"=== $(Get-Date -Format o) starting mesh client ===" | Out-File $log -Encoding utf8
Start-Process -FilePath $core -ArgumentList @('client','--new-instance','-s',$ini,'--log','C:/Users/nhg/mesh-outbound-core.log') -RedirectStandardOutput $log -RedirectStandardError $log -WindowStyle Hidden
Start-Sleep -Seconds 8
"=== mesh-outbound-core.log ===" | Add-Content $log
if (Test-Path C:/Users/nhg/mesh-outbound-core.log) { Get-Content C:/Users/nhg/mesh-outbound-core.log -Tail 40 | Add-Content $log }
Get-Content $log -Tail 50