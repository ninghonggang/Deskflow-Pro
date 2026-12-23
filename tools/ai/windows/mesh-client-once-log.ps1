$log = 'C:/Users/nhg/mesh-once.log'
$core = 'C:\Program Files\Deskflow\deskflow-core.exe'
$ini = 'C:/Users/nhg/mesh-outbound-client.ini'
Get-Process deskflow-core -ErrorAction SilentlyContinue | ForEach-Object {
  $cmd = (Get-CimInstance Win32_Process -Filter "ProcessId=$($_.Id)").CommandLine
  if ($cmd -match 'mesh-outbound') { Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue }
}
"| $(Get-Date -Format o) | ini=$ini" | Set-Content $log
$err = 'C:/Users/nhg/mesh-once.err'
$p = Start-Process -FilePath $core -ArgumentList @('client','--new-instance','-s',$ini) -PassThru -RedirectStandardOutput $log -RedirectStandardError $err -NoNewWindow
Start-Sleep -Seconds 12
if ($p -and -not $p.HasExited) { Stop-Process -Id $p.Id -Force }
Get-Content $log -ErrorAction SilentlyContinue
Get-Content $err -ErrorAction SilentlyContinue