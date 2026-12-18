$ErrorActionPreference = 'SilentlyContinue'
Write-Output '=== Roaming deskflow-server.conf ==='
Get-Content "$env:APPDATA\Deskflow\deskflow-server.conf"
Write-Output '=== ProgramData deskflow-server.conf ==='
Get-Content "$env:PROGRAMDATA\Deskflow\deskflow-server.conf"
Get-Process deskflow-core | Stop-Process -Force
Start-Sleep -Seconds 2
$cfg = Join-Path $env:APPDATA 'Deskflow\deskflow-server.conf'
New-Item -ItemType Directory -Force -Path (Split-Path $cfg) | Out-Null
$repoLayout = Join-Path $PSScriptRoot 'deskflow-server.conf'
if (Test-Path $repoLayout) {
  Copy-Item $repoLayout $cfg -Force
}
$log = Join-Path $env:USERPROFILE 'win-server-boot.log'
# -s is Deskflow.conf, not deskflow-server.conf; known computers come from Roaming settings.
$p = Start-Process -FilePath 'C:\Program Files\Deskflow\deskflow-core.exe' -ArgumentList @('server') -PassThru -RedirectStandardOutput $log -RedirectStandardError $log -WindowStyle Hidden
Start-Sleep -Seconds 6
if ($p.HasExited) { Write-Output "CORE_EXITED code=$($p.ExitCode)" } else { Write-Output "CORE_RUNNING pid=$($p.Id)" }
Get-NetTCPConnection -LocalPort 24800 -State Listen | ForEach-Object { "LISTEN pid=$($_.OwningProcess)" }
if (Test-Path $log) { Get-Content $log -Tail 12 }