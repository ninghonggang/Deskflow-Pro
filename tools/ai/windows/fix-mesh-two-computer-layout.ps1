# Two-computer mesh layout only (same links on every node). Mesh pairing/outbound/TLS is owned by Deskflow GUI.
param(
  [string]$MacScreenName = 'NhgMacBook',
  [string]$WinScreenName = 'DESKTOP-0J9OKKC'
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