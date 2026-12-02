#!/usr/bin/env bash
#
# Tests the macOS installer and uninstaller the way a user would use them:
# installed with Installer, every format where hosts look for it (and not
# moved onto another copy of PreDrop elsewhere on the disk), then uninstalled
# with nothing left behind, its receipt included.
#
# It installs into this Mac's /Library and /Applications with sudo, so it is
# for CI runners:
#
#   packaging/macos/test-installer.sh dist/ZandersPreDrop-macOS-universal.pkg dist/ZandersPreDrop-macOS-Uninstaller.pkg
#
set -euo pipefail

INSTALLER="$1"
UNINSTALLER="$2"

# Each bundle, and a file inside that shows it's complete.
BUNDLES=(
  "/Library/Audio/Plug-Ins/VST3/ZandersPreDrop.vst3"
  "/Library/Audio/Plug-Ins/Components/ZandersPreDrop.component"
  "/Library/Application Support/Avid/Audio/Plug-Ins/ZandersPreDrop.aaxplugin"
  "/Applications/ZandersPreDrop.app"
)
RECEIPT=com.zandersaudio.predrop.installer

for bundle in "${BUNDLES[@]}"; do
  [[ ! -e "$bundle" ]] || { echo "error: PreDrop is already installed on this Mac ($bundle)" >&2; exit 1; }
done

# A decoy: another bundle with PreDrop's ID, as a local build would be. A
# relocatable package would install onto it instead of into the folders.
DECOY_DIR="$(mktemp -d)"
DECOY="$DECOY_DIR/ZandersPreDrop.app"
trap 'rm -rf "$DECOY_DIR"' EXIT
mkdir -p "$DECOY/Contents/MacOS"
cat > "$DECOY/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
  <key>CFBundleIdentifier</key><string>com.zandersaudio.predrop</string>
  <key>CFBundleExecutable</key><string>ZandersPreDrop</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleShortVersionString</key><string>0.0.1</string>
</dict></plist>
PLIST
echo decoy > "$DECOY/Contents/MacOS/ZandersPreDrop"
# Installer finds other copies through Launch Services and Spotlight.
/System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister -f "$DECOY" >/dev/null 2>&1 || true
mdimport "$DECOY" >/dev/null 2>&1 || true

echo "Installing:"
sudo installer -pkg "$INSTALLER" -target /
for bundle in "${BUNDLES[@]}"; do
  [[ -n "$(find "$bundle/Contents" -type f -print -quit 2>/dev/null)" ]] \
    || { echo "error: $bundle is missing or empty after installing" >&2; exit 1; }
done
[[ "$(cat "$DECOY/Contents/MacOS/ZandersPreDrop")" == decoy && ! -e "$DECOY/Contents/PkgInfo" ]] \
  || { echo "error: the installer wrote into the decoy at $DECOY (relocated)" >&2; exit 1; }
pkgutil --pkg-info "$RECEIPT" >/dev/null
echo "  every format in its folder, the decoy untouched, receipt $RECEIPT written"

echo "Uninstalling:"
sudo installer -pkg "$UNINSTALLER" -target /
for bundle in "${BUNDLES[@]}"; do
  [[ ! -e "$bundle" ]] || { echo "error: $bundle is left behind after uninstalling" >&2; exit 1; }
done
if pkgutil --pkgs | grep -q '^com\.zandersaudio\.predrop\.'; then
  echo "error: receipts are left behind after uninstalling:" >&2
  pkgutil --pkgs | grep '^com\.zandersaudio\.predrop\.' >&2
  exit 1
fi
echo "  no bundles or receipts left"

echo "The installer and uninstaller work."
