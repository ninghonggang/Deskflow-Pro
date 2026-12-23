#!/usr/bin/env bash
# Deskflow-Pro server must accept TLS on the LAN IP (192.168.x.x:24800), not only 127.0.0.1.
# If Win mesh never shows DESKTOP has connected on Mac but openssl to 127.0.0.1 works, add Pro to the firewall.
set -euo pipefail
CORE=/Applications/Deskflow-Pro.app/Contents/MacOS/deskflow-core
GUI=/Applications/Deskflow-Pro.app/Contents/MacOS/Deskflow
for app in "$CORE" "$GUI"; do
  /usr/libexec/ApplicationFirewall/socketfilterfw --add "$app" 2>/dev/null || true
  /usr/libexec/ApplicationFirewall/socketfilterfw --unblockapp "$app"
done
/usr/libexec/ApplicationFirewall/socketfilterfw --listapps | grep -i Deskflow || true
echo "Test from another host: openssl s_client -connect <mac-lan-ip>:24800 (should not EOF before TLS)"