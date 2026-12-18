$WshShell = New-Object -ComObject WScript.Shell
$desktop = [Environment]::GetFolderPath('Desktop')
$lnk = Join-Path $desktop 'Deskflow Pro.lnk'
$shortcut = $WshShell.CreateShortcut($lnk)
$shortcut.TargetPath = 'C:\Program Files\Deskflow\deskflow.exe'
$shortcut.WorkingDirectory = 'C:\Program Files\Deskflow'
$shortcut.Description = 'Deskflow Pro'
$shortcut.Save()
Write-Output "OK shortcut=$lnk"