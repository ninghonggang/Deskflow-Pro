# Two-computer mesh: same links on every node (Mac-left / Win-right when Mac is layout authority).
# Do NOT mirror "right/left" per machine — inverted links cause edge ping-pong at the boundary.
param(
  [string]$MacScreenName = 'NhgMacBook',
  [string]$WinScreenName = 'DESKTOP-0J9OKKC',
  [string]$AuthorityLayoutJsonFile = '',
  [string]$MacPeerHost = '192.168.0.123',
  [switch]$LayoutOnly
)
$ErrorActionPreference = 'Stop'
$layout = @"
section: links
	${MacScreenName}:
		right = ${WinScreenName}
	${WinScreenName}:
		left = ${MacScreenName}
end

section: options
end
"@
$targets = @(
  (Join-Path $env:PROGRAMDATA 'Deskflow Pro\deskflow-pro-server.conf'),
  (Join-Path $env:PROGRAMDATA 'Deskflow\deskflow-server.conf'),
  (Join-Path $env:APPDATA 'Deskflow Pro\deskflow-pro-server.conf'),
  (Join-Path $env:APPDATA 'Deskflow\deskflow-server.conf'),
  'C:\Program Files\Deskflow\settings\deskflow-pro-server.conf'
)
foreach ($t in $targets) {
  $dir = Split-Path $t
  if ($dir) { New-Item -ItemType Directory -Force -Path $dir | Out-Null }
  Set-Content -Path $t -Value $layout -Encoding UTF8
  Write-Output "wrote $t"
}
if ($LayoutOnly) {
  Write-Output "mesh-outbound skipped (LayoutOnly)"
  return
}
# Mesh outbound to Mac ( symmetric dial )
# No spaces: deskflow-core -s must not use "Deskflow Pro" paths when started from scripts.
$meshIni = Join-Path $env:USERPROFILE 'mesh-outbound-client.ini'
$meshDir = Join-Path $env:USERPROFILE 'tls'
New-Item -ItemType Directory -Force -Path $meshDir | Out-Null
$mainConf = Join-Path $env:APPDATA 'Deskflow Pro\Deskflow Pro.conf'
if (-not (Test-Path $mainConf)) {
  $mainConf = Join-Path $env:APPDATA 'Deskflow\Deskflow.conf'
}
$groupKey = ''
if (Test-Path $mainConf) {
  $raw = Get-Content $mainConf -Raw -Encoding UTF8
  if ($raw -match 'groupKey=([^\r\n]+)') { $groupKey = $Matches[1].Trim() }
}
$meshBody = @"
[client]
autoServerDiscovery=false
remoteHost=$MacPeerHost

[core]
computerName=$env:COMPUTERNAME
coreMode=1
meshOutboundSession=true

[pairing]
groupKey=$groupKey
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
# tlsDir for USERPROFILE/mesh-outbound-client.ini is USERPROFILE/tls (not USERPROFILE/tls/tls).
Set-Content -Path (Join-Path $meshDir 'trusted-servers') -Value $macServerFp -Encoding UTF8
if (Test-Path (Join-Path $env:PROGRAMDATA 'Deskflow Pro\tls\trusted-clients')) {
  Copy-Item (Join-Path $env:PROGRAMDATA 'Deskflow Pro\tls\trusted-clients') (Join-Path $meshDir 'trusted-clients') -Force
}
$proPem = 'C:\ProgramData\Deskflow Pro\tls\deskflow-pro.pem'
if (Test-Path $proPem) {
  Copy-Item $proPem (Join-Path $meshDir 'deskflow-pro.pem') -Force
  $meshBody = $meshBody -replace '(?m)^certificate=.*', "certificate=$($meshDir -replace '\\','/')/deskflow-pro.pem"
  Set-Content -Path $meshIni -Value $meshBody -Encoding UTF8
  Copy-Item -Path $meshIni -Destination (Join-Path $guiMeshDir 'mesh-outbound-client.ini') -Force
}
Write-Output "mesh-outbound $meshIni"

if ($AuthorityLayoutJsonFile -ne '' -and (Test-Path $AuthorityLayoutJsonFile)) {
  $json = (Get-Content -LiteralPath $AuthorityLayoutJsonFile -Raw -Encoding UTF8).Trim()
  $rev = 0
  if ($json -match '"revision"\s*:\s*(\d+)') { $rev = [int]$Matches[1] }
  foreach ($conf in @($mainConf, (Join-Path $env:PROGRAMDATA 'Deskflow Pro\Deskflow Pro.conf'))) {
    if (-not (Test-Path $conf)) { continue }
    $lines = Get-Content -LiteralPath $conf -Encoding UTF8
    $out = New-Object System.Collections.Generic.List[string]
    $sawJson = $false
    $sawRev = $false
    foreach ($line in $lines) {
      if ($line -match '^meshAuthorityLayoutJson=') {
        $out.Add('meshAuthorityLayoutJson="' + ($json -replace '"', '\"') + '"')
        $sawJson = $true
        continue
      }
      if ($line -match '^meshLayoutRevision=') {
        $out.Add("meshLayoutRevision=$rev")
        $sawRev = $true
        continue
      }
      $out.Add($line)
    }
    if (-not $sawJson) { $out.Add('meshAuthorityLayoutJson="' + ($json -replace '"', '\"') + '"') }
    if (-not $sawRev) { $out.Add("meshLayoutRevision=$rev") }
    Set-Content -LiteralPath $conf -Value ($out -join "`n") -Encoding UTF8
    Write-Output "synced authority layout revision $rev -> $conf"
  }
}

Write-Output "OK"