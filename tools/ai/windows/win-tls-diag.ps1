$pem = 'C:\ProgramData\Deskflow Pro\tls\deskflow-pro.pem'
if (Test-Path $pem) {
  $bytes = [System.IO.File]::ReadAllBytes($pem)
  & 'C:\Program Files\Deskflow\openssl.exe' x509 -in $pem -noout -fingerprint -sha256 2>$null
}
'mesh tls dir:'
Get-ChildItem (Join-Path $env:USERPROFILE 'tls') -ErrorAction SilentlyContinue | ForEach-Object { $_.Name }
'trusted-servers:'
Get-Content (Join-Path $env:USERPROFILE 'tls\trusted-servers') -ErrorAction SilentlyContinue
'trusted-clients:'
Get-Content (Join-Path $env:USERPROFILE 'tls\trusted-clients') -ErrorAction SilentlyContinue