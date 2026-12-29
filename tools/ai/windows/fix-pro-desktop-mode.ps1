# Force Pro symmetric mesh: desktop core (GUI-owned), not Windows background service.
$ErrorActionPreference = 'Stop'
$conf = Join-Path $env:APPDATA 'Deskflow\Deskflow.conf'
if (-not (Test-Path $conf)) {
  Write-Output "ERROR: missing $conf"
  exit 1
}
$raw = Get-Content $conf -Raw -Encoding UTF8
$raw = $raw -replace 'processMode=0', 'processMode=1'
$raw = $raw -replace 'startCoreWithGui=false', 'startCoreWithGui=true'
$raw = $raw -replace 'autoServerDiscovery=true', 'autoServerDiscovery=false'
Set-Content -Path $conf -Value $raw -Encoding UTF8
$computerName = $env:COMPUTERNAME
if ($raw -match '(?m)^computerName=([^\r\n]+)') { $computerName = $Matches[1].Trim() }
# Symmetric mesh outbound: same path as win-mesh-outbound-core.ps1 (%USERPROFILE%)
$meshIni = Join-Path $env:USERPROFILE 'mesh-outbound-client.ini'
$meshDir = Join-Path $env:USERPROFILE 'tls'
New-Item -ItemType Directory -Force -Path $meshDir | Out-Null
$groupKey = $null
if ($raw -match 'groupKey=([^\r\n]+)') { $groupKey = $Matches[1].Trim() }
$peerHost = '192.168.0.123'
if ($raw -match 'lastPeerHost=([^\r\n]+)') {
  $candidate = $Matches[1].Trim()
  # Ignore stale DHCP / old LAN entries (.17/.53); mesh outbound must target current Mac server.
  if ($candidate -and $candidate -notmatch '^127\.' -and $candidate -ne 'localhost' -and
      $candidate -notmatch '^192\.168\.0\.(17|53)$') {
    $peerHost = $candidate
  }
}
$meshBody = @"
[client]
autoServerDiscovery=false
remoteHost=$peerHost

[core]
computerName=$computerName
coreMode=1
meshOutboundSession=true

[pairing]
groupKey=$groupKey
symmetricMeshEnabled=true
lastPeerHost=$peerHost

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
file=C:/Users/nhg/mesh-outbound-core.log
"@
Set-Content -Path $meshIni -Value $meshBody -Encoding UTF8
$macServerFp = 'v2:sha256:057dd339bb3ca1e47f7db94c45a1894e77c1838be44b5f1ce0b04393c51bd41c'
$guiMeshDir = Join-Path $env:LOCALAPPDATA 'Deskflow Pro\Deskflow Pro'
if (-not (Test-Path $guiMeshDir)) {
  $guiMeshDir = Join-Path $env:LOCALAPPDATA 'Deskflow\Deskflow'
}
New-Item -ItemType Directory -Force -Path $guiMeshDir | Out-Null
Copy-Item -Path $meshIni -Destination (Join-Path $guiMeshDir 'mesh-outbound-client.ini') -Force
$guiTls = Join-Path $guiMeshDir 'tls'
New-Item -ItemType Directory -Force -Path $guiTls | Out-Null
Set-Content -Path (Join-Path $guiTls 'trusted-servers') -Value $macServerFp -Encoding UTF8
if (Test-Path (Join-Path $env:PROGRAMDATA 'Deskflow Pro\tls\trusted-clients')) {
  Copy-Item (Join-Path $env:PROGRAMDATA 'Deskflow Pro\tls\trusted-clients') (Join-Path $guiTls 'trusted-clients') -Force
}
Set-Content -Path (Join-Path $meshDir 'trusted-servers') -Value $macServerFp -Encoding UTF8
if (Test-Path (Join-Path $env:PROGRAMDATA 'Deskflow Pro\tls\trusted-clients')) {
  Copy-Item (Join-Path $env:PROGRAMDATA 'Deskflow Pro\tls\trusted-clients') (Join-Path $meshDir 'trusted-clients') -Force
}
$layoutSrc = Join-Path $PSScriptRoot 'deskflow-server.conf'
if (Test-Path $layoutSrc) {
  $roamingServerConf = Join-Path $env:APPDATA 'Deskflow\deskflow-server.conf'
  $programDataServerConf = Join-Path $env:PROGRAMDATA 'Deskflow\deskflow-server.conf'
  $proProgramDataDir = Join-Path $env:PROGRAMDATA 'Deskflow Pro'
  $proServerConf = Join-Path $proProgramDataDir 'deskflow-pro-server.conf'
  New-Item -ItemType Directory -Force -Path (Split-Path $programDataServerConf) | Out-Null
  New-Item -ItemType Directory -Force -Path $proProgramDataDir | Out-Null
  Copy-Item $layoutSrc $roamingServerConf -Force
  Copy-Item $layoutSrc $programDataServerConf -Force
  Copy-Item $layoutSrc $proServerConf -Force
  $legacyTls = Join-Path $env:PROGRAMDATA 'Deskflow\tls'
  $proTls = Join-Path $proProgramDataDir 'tls'
  if (Test-Path $legacyTls) {
    New-Item -ItemType Directory -Force -Path $proTls | Out-Null
    Copy-Item (Join-Path $legacyTls '*') $proTls -Force -ErrorAction SilentlyContinue
  }
}
$meshTls = $meshDir
# Legacy mesh ini locations (clean up; do not delete LocalAppData GUI mesh copy above).
foreach ($legacyMeshIni in @(
  (Join-Path $env:APPDATA 'Deskflow\mesh-outbound-client.ini')
)) {
  if (Test-Path $legacyMeshIni) {
    Remove-Item $legacyMeshIni -Force -ErrorAction SilentlyContinue
  }
}
New-Item -ItemType Directory -Force -Path $meshTls | Out-Null
$winServerFp = 'v2:sha256:51078a04fbf344cb89c0831b2f17af4dbadb783b901ad665c92bb7f8a08f84c8'
$macServerFp = 'v2:sha256:057dd339bb3ca1e47f7db94c45a1894e77c1838be44b5f1ce0b04393c51bd41c'
Set-Content -Path (Join-Path $meshTls 'trusted-servers') -Value $macServerFp -Encoding UTF8
if (Test-Path (Join-Path $env:PROGRAMDATA 'Deskflow Pro\tls\trusted-clients')) {
  Copy-Item (Join-Path $env:PROGRAMDATA 'Deskflow Pro\tls\trusted-clients') (Join-Path $meshTls 'trusted-clients') -Force
}
Write-Output "OK processMode=1 startCoreWithGui=true meshOutbound=$peerHost"

Stop-ScheduledTask -TaskName deskflowcore -ErrorAction SilentlyContinue
Get-Process -Name deskflow-core -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Get-Process -Name deskflow -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 2
Start-ScheduledTask -TaskName deskflowgui
Start-Sleep -Seconds 25
Get-Process -Name deskflow, deskflow-core -ErrorAction SilentlyContinue | ForEach-Object {
  Write-Output ("PROC " + $_.Name + " pid=" + $_.Id)
}
Get-NetTCPConnection -LocalPort 24800 -State Listen -ErrorAction SilentlyContinue | ForEach-Object {
  Write-Output ("LISTEN 24800 pid=" + $_.OwningProcess)
}
$meshLayoutFix = Join-Path $PSScriptRoot 'fix-mesh-two-computer-layout.ps1'
if (Test-Path $meshLayoutFix) {
  # Layout only — do not clobber mesh-outbound-client.ini we just wrote (was resetting remoteHost to .53).
  & $meshLayoutFix -MacPeerHost $peerHost -LayoutOnly | ForEach-Object { Write-Output $_ }
}
$meshCertFix = Join-Path $PSScriptRoot 'fix-mesh-cert-pro.ps1'
if (Test-Path $meshCertFix) {
  & $meshCertFix | ForEach-Object { Write-Output $_ }
}