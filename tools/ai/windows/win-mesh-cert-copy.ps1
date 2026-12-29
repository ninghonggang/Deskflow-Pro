$ErrorActionPreference = 'Stop'
$src = 'C:\ProgramData\Deskflow Pro\tls\deskflow-pro.pem'
$homeTls = Join-Path $env:USERPROFILE 'tls'
New-Item -ItemType Directory -Force -Path $homeTls | Out-Null
Copy-Item -Path $src -Destination (Join-Path $homeTls 'deskflow-pro.pem') -Force
$meshIni = Join-Path $env:USERPROFILE 'mesh-outbound-client.ini'
$raw = Get-Content $meshIni -Raw -Encoding UTF8
$certLine = "certificate=$($homeTls -replace '\\','/')/deskflow-pro.pem"
if ($raw -match '(?m)^certificate=') {
  $raw = $raw -replace '(?m)^certificate=.*', $certLine
} else {
  $raw = $raw -replace '(\[security\]\r?\n)', "`$1$certLine`r`n"
}
Set-Content -Path $meshIni -Value $raw -Encoding UTF8
$guiMesh = Join-Path $env:LOCALAPPDATA 'Deskflow Pro\Deskflow Pro\mesh-outbound-client.ini'
if (Test-Path (Split-Path $guiMesh)) {
  Copy-Item $meshIni $guiMesh -Force
}
Write-Output "OK cert=$certLine"