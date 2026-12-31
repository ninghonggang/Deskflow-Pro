$ErrorActionPreference = 'Stop'
$out = 'C:\Users\nhg\deploy-final.out'
function W { param($s) Add-Content -Path $out -Value ("[{0}] {1}" -f (Get-Date -Format 'HH:mm:ss'), $s) -Encoding UTF8 }
Set-Content -Path $out -Value "=== DEPLOY FINAL (core + gui) ===" -Encoding UTF8

$zip = 'C:\Users\nhg\deskflow-final.zip'
$extract = 'C:\Users\nhg\_dfx_final'
$coreDst = 'C:\Program Files\Deskflow\deskflow-core.exe'
$guiDst = 'C:\Program Files\Deskflow\deskflow.exe'

try {
    W "stopping gui + core"
    Stop-ScheduledTask -TaskName deskflowgui -ErrorAction SilentlyContinue
    Stop-ScheduledTask -TaskName deskflowcore -ErrorAction SilentlyContinue
    Start-Sleep -Seconds 2
    Get-Process -Name deskflow,deskflow-core -ErrorAction SilentlyContinue | ForEach-Object {
      W ("stopping " + $_.Name + " pid " + $_.Id)
      Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue
    }
    Start-Sleep -Seconds 3

    if (Test-Path 'C:\Users\nhg\core-interactive.log') {
      Copy-Item 'C:\Users\nhg\core-interactive.log' 'C:\Users\nhg\core-interactive.before-final.log' -Force
      W "core log archived"
    }

    if (Test-Path $extract) { Remove-Item -Recurse -Force $extract }
    Expand-Archive -Path $zip -DestinationPath $extract -Force
    W "extracted"

    $coreSrc = Get-ChildItem -Path $extract -Recurse -Filter 'deskflow-core.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
    $guiSrc = Get-ChildItem -Path $extract -Recurse -Filter 'deskflow.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $coreSrc) { throw "deskflow-core.exe not found in zip" }
    if (-not $guiSrc) { throw "deskflow.exe not found in zip" }

    $coreHash = (Get-FileHash $coreSrc.FullName -Algorithm SHA256).Hash.ToLower()
    $guiHash = (Get-FileHash $guiSrc.FullName -Algorithm SHA256).Hash.ToLower()
    W ("new core hash: " + $coreHash)
    W ("new gui hash: " + $guiHash)

    if (-not (Test-Path 'C:\Program Files\Deskflow\deskflow-core.exe.bak-before-final')) {
      Copy-Item $coreDst 'C:\Program Files\Deskflow\deskflow-core.exe.bak-before-final' -Force; W "core backup created"
    }
    if (-not (Test-Path 'C:\Program Files\Deskflow\deskflow.exe.bak-before-final')) {
      Copy-Item $guiDst 'C:\Program Files\Deskflow\deskflow.exe.bak-before-final' -Force; W "gui backup created"
    }

    Copy-Item $coreSrc.FullName $coreDst -Force
    Copy-Item $guiSrc.FullName $guiDst -Force
    W ("dst core hash: " + (Get-FileHash $coreDst -Algorithm SHA256).Hash.ToLower())
    W ("dst gui hash: " + (Get-FileHash $guiDst -Algorithm SHA256).Hash.ToLower())
    W "BINARIES_REPLACED"

    # Pro symmetric mesh: GUI owns core start (server + mesh-outbound). Standalone deskflowcore task
    # often runs legacy auto-discovery client and blocks G1 peer KVM on Windows.
    Stop-ScheduledTask -TaskName deskflowcore -ErrorAction SilentlyContinue
    Get-Process -Name deskflow-core -ErrorAction SilentlyContinue | ForEach-Object {
      W ("stopping orphan core pid " + $_.Id)
      Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue
    }
    Start-Sleep -Seconds 2
    $conf = Join-Path $env:APPDATA 'Deskflow\Deskflow.conf'
    if (Test-Path $conf) {
      $raw = Get-Content $conf -Raw -Encoding UTF8
      $raw = $raw -replace 'startCoreWithGui=false', 'startCoreWithGui=true'
      # Service mode (0) requires Windows daemon IPC → "Background service offline". Pro mesh uses desktop core.
      $raw = $raw -replace 'processMode=0', 'processMode=1'
      Set-Content -Path $conf -Value $raw -Encoding UTF8
      W 'startCoreWithGui=true processMode=1'
    }
    Start-ScheduledTask -TaskName deskflowgui
    $guiExe = 'C:\Program Files\Deskflow\deskflow.exe'
    if (-not (Get-Process -Name deskflow -ErrorAction SilentlyContinue) -and (Test-Path $guiExe)) {
      Start-Process -FilePath $guiExe
      W 'deskflow GUI Start-Process (Deskflow Pro) — tray/taskbar'
    }
    W "deskflowgui started (core via GUI AutoStart)"

    Get-Process -Name deskflow,deskflow-core -ErrorAction SilentlyContinue | ForEach-Object {
      W ($_.Name + " PID=" + $_.Id + " Session=" + $_.SessionId)
    }
    $deadline = (Get-Date).AddSeconds(90)
    $connected = $false
    while ((Get-Date) -lt $deadline) {
      $conn = Get-NetTCPConnection -State Established -ErrorAction SilentlyContinue | Where-Object { $_.RemotePort -eq 24800 }
      if ($conn) {
        foreach ($c in $conn) { W ("CONNECTED local=" + $c.LocalAddress + ':' + $c.LocalPort + " remote=" + $c.RemoteAddress + ':' + $c.RemotePort) }
        $connected = $true
        break
      }
      Start-Sleep -Seconds 5
    }
    if (-not $connected) { W "NO_CONNECTION" }
    $shortcutScript = Join-Path $env:USERPROFILE 'win-desktop-shortcut.ps1'
    if (Test-Path $shortcutScript) {
      & powershell -NoProfile -ExecutionPolicy Bypass -File $shortcutScript 2>$null
      W 'desktop shortcut Deskflow Pro'
    }
    $interactiveGui = Join-Path $env:USERPROFILE 'win-launch-gui-interactive.ps1'
    if (Test-Path $interactiveGui) {
      & powershell -NoProfile -ExecutionPolicy Bypass -File $interactiveGui 2>$null
      W 'interactive GUI launch (session 1 / tray)'
    }
  Start-Sleep -Seconds 5
  $listen24800 = @(Get-NetTCPConnection -LocalPort 24800 -State Listen -ErrorAction SilentlyContinue)
  if ($listen24800.Count -gt 0) {
    W ('INBOUND_LISTEN_24800 pid=' + $listen24800[0].OwningProcess)
  } else {
    W 'INBOUND_LISTEN_24800_MISSING (Mac mesh-outbound will timeout until Win server core is up)'
    if (Test-Path $interactiveGui) {
      & powershell -NoProfile -ExecutionPolicy Bypass -File $interactiveGui 2>$null
      W 'retry interactive GUI (expected server + mesh-outbound in session 1)'
      Start-Sleep -Seconds 20
      $listen24800 = @(Get-NetTCPConnection -LocalPort 24800 -State Listen -ErrorAction SilentlyContinue)
      if ($listen24800.Count -gt 0) {
        W ('INBOUND_LISTEN_24800 pid=' + $listen24800[0].OwningProcess)
      } else {
        W 'INBOUND_LISTEN_24800_STILL_MISSING'
      }
    }
  }
    W "DEPLOY_OK"
} catch {
    W ("ERROR: " + $_.Exception.Message)
    try { Start-ScheduledTask -TaskName deskflowcore -ErrorAction SilentlyContinue; W "auto-restarted core after error" } catch {}
}
