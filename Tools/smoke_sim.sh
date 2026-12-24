#!/bin/bash
# Porneste aplicatia intr-un simulator iPhone 15 Pro si face capturi.
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=build/ios/shots
mkdir -p "$OUT"
RUNTIME=$(xcrun simctl list runtimes -j | python3 -c '
import json,sys
r=[x for x in json.load(sys.stdin)["runtimes"] if x["isAvailable"] and x["platform"]=="iOS"]
r.sort(key=lambda x:[int(p) for p in x["version"].split(".")])
print(r[-1]["identifier"])')
echo "runtime: $RUNTIME"
ID=$(xcrun simctl create zglobi-test com.apple.CoreSimulator.SimDeviceType.iPhone-15-Pro "$RUNTIME")
trap 'xcrun simctl delete "$ID" || true' EXIT
xcrun simctl boot "$ID"
xcrun simctl bootstatus "$ID" -b
xcrun simctl install "$ID" build/ios/sim/Zglobi.app
for MODE in menu demo; do
  xcrun simctl terminate "$ID" com.zglobi.game 2>/dev/null || true
  ARGS=(); [ "$MODE" = demo ] && ARGS=(-demo)
  xcrun simctl launch "$ID" com.zglobi.game ${ARGS[@]+"${ARGS[@]}"} -AppleLanguages '(ro)'
  sleep 25
  xcrun simctl io "$ID" screenshot "$OUT/$MODE.png"
  # Daca aplicatia a cazut intre timp, procesul nu mai exista.
  xcrun simctl spawn "$ID" launchctl list | grep com.zglobi.game
done
