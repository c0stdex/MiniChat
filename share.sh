#!/bin/bash
# Run MiniChat with a temporary guest link. Stop both processes with Ctrl+C.
set -eu
cd "$(dirname "$0")"
umask 077
mkdir -p build-share
app=cmake-build-release/MiniChat
[[ -x "$app" ]] || { echo "Build the MiniChat Release target in CLion first."; exit 1; }
for port in 8765 8766; do
  if lsof -nP -iTCP:$port -sTCP:LISTEN >/dev/null; then
    echo "Port $port is busy. Close the running MiniChat first."
    exit 1
  fi
done
log=$(mktemp build-share/tunnel.XXXXXX)
ssh -F /dev/null -T -o UserKnownHostsFile=build-share/known_hosts \
  -o StrictHostKeyChecking=accept-new -o ServerAliveInterval=30 -o ExitOnForwardFailure=yes \
  -R 80:127.0.0.1:8766 anonymous@serveo.net >"$log" 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true; rm -f "$log"' EXIT
for i in {1..45}; do
  domain=$(grep -Eo '[a-z0-9-]+\.serveousercontent\.com' "$log" | head -1)
  [[ -n "$domain" ]] && break
  kill -0 "$pid" 2>/dev/null || break
  sleep 1
done
[[ -n "$domain" ]] || { tail "$log"; exit 1; }
export MINICHAT_DOMAIN="$domain"
MINICHAT_INVITE=$(openssl rand -hex 24)
export MINICHAT_INVITE
echo "Guest link: https://$domain/#$MINICHAT_INVITE"
echo "Anonymous Serveo links expire after 10 minutes."
"$app"
