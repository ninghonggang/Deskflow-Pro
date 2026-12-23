Get-CimInstance Win32_Process -Filter "Name='deskflow-core.exe'" | ForEach-Object {
  if ($_.CommandLine -match '\bclient\b') {
    Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue
    Write-Output "stopped pid=$($_.ProcessId)"
  }
}