# Restore Win→Mac mesh-outbound ini after fix-pro-desktop clobbered remoteHost (was .53) or dropped meshOutboundSession.
param(
  [string]$MacPeerHost = '192.168.0.123'
)
$ErrorActionPreference = 'Stop'
$mainConf = Join-Path $env:APPDATA 'Deskflow\Deskflow.conf'
$raw = Get-Content $mainConf -Raw -Encoding UTF8
$groupKey = ''
$computerName = $env:COMPUTERNAME
if ($raw -match 'groupKey=([^\r\n]+)') { $groupKey = $Matches[1].Trim() }
if ($raw -match '(?m)^computerName=([^\r\n]+)') { $computerName = $Matches[1].Trim() }
$meshBody = @"
[client]
autoServerDiscovery=false
remoteHost=$MacPeerHost
recentRemoteHosts=$MacPeerHost, 192.168.0.166

[core]
computerName=$computerName
coreMode=1
meshOutboundSession=true

[pairing]
groupKey=$groupKey
lastPeerHost=$MacPeerHost
symmetricMeshEnabled=true

[security]
certificate=C:/ProgramData/Deskflow Pro/tls/deskflow-pro.pem
checkPeerFingerprints=true
keySize=2048
tlsEnabled=true

[server]
enableClipboard=true

[log]
level=Info
toFile=true
file=C:/Users/nhg/mesh-outbound.log
"@
$meshIni = Join-Path $env:USERPROFILE 'mesh-outbound-client.ini'
Set-Content -Path $meshIni -Value $meshBody -Encoding UTF8
$guiMeshDir = Join-Path $env:LOCALAPPDATA 'Deskflow Pro\Deskflow Pro'
if (-not (Test-Path $guiMeshDir)) {
  $guiMeshDir = Join-Path $env:LOCALAPPDATA 'Deskflow\Deskflow'
}
New-Item -ItemType Directory -Force -Path $guiMeshDir | Out-Null
Copy-Item -Path $meshIni -Destination (Join-Path $guiMeshDir 'mesh-outbound-client.ini') -Force
$raw = $raw -replace 'lastPeerHost=[^\r\n]+', "lastPeerHost=$MacPeerHost"
Set-Content -Path $mainConf -Value $raw -Encoding UTF8
$macServerFp = 'v2:sha256:057dd339bb3ca1e47f7db94c45a1894e77c1838be44b5f1ce0b04393c51bd41c'
$meshTls = Join-Path $env:USERPROFILE 'tls'
New-Item -ItemType Directory -Force -Path $meshTls | Out-Null
Set-Content -Path (Join-Path $meshTls 'trusted-servers') -Value $macServerFp -Encoding UTF8
if (Test-Path (Join-Path $env:PROGRAMDATA 'Deskflow Pro\tls\trusted-clients')) {
  Copy-Item (Join-Path $env:PROGRAMDATA 'Deskflow Pro\tls\trusted-clients') (Join-Path $meshTls 'trusted-clients') -Force
}
$guiTls = Join-Path $guiMeshDir 'tls'
New-Item -ItemType Directory -Force -Path $guiTls | Out-Null
Set-Content -Path (Join-Path $guiTls 'trusted-servers') -Value $macServerFp -Encoding UTF8
if (Test-Path (Join-Path $env:PROGRAMDATA 'Deskflow Pro\tls\trusted-clients')) {
  Copy-Item (Join-Path $env:PROGRAMDATA 'Deskflow Pro\tls\trusted-clients') (Join-Path $guiTls 'trusted-clients') -Force
}
& "$PSScriptRoot\fix-mesh-cert-pro.ps1"
Get-Process deskflow-core -ErrorAction SilentlyContinue | ForEach-Object {
  $cmd = (Get-CimInstance Win32_Process -Filter "ProcessId=$($_.Id)" -ErrorAction SilentlyContinue).CommandLine
  if ($cmd -match 'mesh-outbound-client\.ini') { Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue }
}
Get-Process deskflow -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 2
Start-ScheduledTask -TaskName deskflowgui -ErrorAction SilentlyContinue
if (-not $?) {
  Start-Process 'C:\Program Files\Deskflow\deskflowgui.exe'
}
Write-Output "OK restored mesh outbound -> $MacPeerHost"