#!/bin/bash
# Compileaza Zglobi pe un Mac.   build_ios.sh sim | ipa
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=build/ios
mkdir -p "$OUT"
case "${1:-}" in
  sim)  # varianta de test pentru simulator, pe arhitectura masinii
    xcodebuild -project Zglobi.xcodeproj -scheme Zglobi -configuration Debug \
      -sdk iphonesimulator -destination 'generic/platform=iOS Simulator' \
      -derivedDataPath build/dd ARCHS="$(uname -m)" ONLY_ACTIVE_ARCH=NO CODE_SIGNING_ALLOWED=NO build
    rm -rf "$OUT/sim" && mkdir -p "$OUT/sim"
    cp -R build/dd/Build/Products/Debug-iphonesimulator/Zglobi.app "$OUT/sim/"
    ;;
  ipa)  # varianta pentru telefon (arm64), nesemnata
    xcodebuild -project Zglobi.xcodeproj -scheme Zglobi -configuration Release \
      -sdk iphoneos -destination 'generic/platform=iOS' \
      -derivedDataPath build/dd CODE_SIGNING_ALLOWED=NO CODE_SIGNING_REQUIRED=NO CODE_SIGN_IDENTITY="" \
      CURRENT_PROJECT_VERSION="${BUILD_NUMBER:-1}" build
    APP=build/dd/Build/Products/Release-iphoneos/Zglobi.app
    lipo -archs "$APP/Zglobi" | grep -q arm64
    test -f "$APP/Assets.car"
    rm -rf "$OUT/Payload" "$OUT/Zglobi-unsigned.ipa" && mkdir -p "$OUT/Payload"
    cp -R "$APP" "$OUT/Payload/"
    (cd "$OUT" && zip -qry Zglobi-unsigned.ipa Payload && rm -rf Payload)
    unzip -tq "$OUT/Zglobi-unsigned.ipa"
    ls -la "$OUT/Zglobi-unsigned.ipa"
    shasum -a 256 "$OUT/Zglobi-unsigned.ipa"
    ;;
  *) echo "foloseste: $0 sim | ipa"; exit 2 ;;
esac
