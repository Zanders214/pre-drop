#!/usr/bin/env bash
#
# Builds the macOS uninstaller, ZandersPreDrop-macOS-Uninstaller.pkg: a
# package that installs nothing and runs uninstall.sh, so users remove PreDrop
# the way they installed it, by double-clicking a .pkg. macOS Installer has no
# uninstall mode of its own.
#
# It removes the VST3, AU, AAX and standalone app the installer put in place,
# any copies of the plug-ins in a user's own ~/Library/Audio/Plug-Ins, and the
# installer's receipt. Settings and presets are kept.
#
#   packaging/macos/build-uninstaller.sh
#
# Environment overrides:
#   OUTPUT         the .pkg                           (default: dist/ZandersPreDrop-macOS-Uninstaller.pkg)
#   BUILD_NUMBER   appended to the package version    (the release's run number; default none)
#   SIGN_IDENTITY  "Developer ID Installer: Name (TEAMID)" to sign it (default unsigned)
#   SIGN_KEYCHAIN  the keychain holding that identity (default the search list)
#
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
OUTPUT="${OUTPUT:-dist/ZandersPreDrop-macOS-Uninstaller.pkg}"
PKG_ID="com.zandersaudio.predrop.uninstaller"

VERSION="$(sed -nE 's/^project\(PreDrop VERSION ([0-9.]+).*/\1/p' "$REPO_ROOT/CMakeLists.txt")"
[[ -n "$VERSION" ]] || { echo "error: no version in CMakeLists.txt" >&2; exit 1; }
PKG_VERSION="$VERSION${BUILD_NUMBER:+.$BUILD_NUMBER}"

WORK="$(mktemp -d "${TMPDIR:-/tmp}/predrop-uninstaller.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/scripts" "$WORK/components" "$WORK/resources" "$(dirname "$OUTPUT")"
rm -f "$OUTPUT"

cp "$SCRIPT_DIR/uninstall.sh" "$WORK/scripts/postinstall"
chmod 755 "$WORK/scripts/postinstall"

# No payload, so Installer leaves no receipt for the uninstaller itself.
pkgbuild --nopayload --scripts "$WORK/scripts" \
  --identifier "$PKG_ID" --version "$PKG_VERSION" \
  "$WORK/components/PreDrop-Uninstall.pkg"

cat > "$WORK/resources/welcome.html" <<'HTML'
<html><body style="font-family: -apple-system, Helvetica, sans-serif; font-size: 13px;">
<p>This removes <b>PreDrop</b> from this Mac:</p>
<ul>
  <li>the VST3 plug-in in /Library/Audio/Plug-Ins/VST3</li>
  <li>the Audio Unit in /Library/Audio/Plug-Ins/Components</li>
  <li>the AAX plug-in in /Library/Application Support/Avid/Audio/Plug-Ins</li>
  <li>the standalone app in /Applications</li>
  <li>any copies of the plug-ins in a user's own Library/Audio/Plug-Ins folder</li>
</ul>
<p>Your settings and presets are kept. Quit your DAW and the PreDrop app before you continue.</p>
</body></html>
HTML

cat > "$WORK/resources/conclusion.html" <<'HTML'
<html><body style="font-family: -apple-system, Helvetica, sans-serif; font-size: 13px;">
<p><b>PreDrop has been removed.</b> Open your DAW again, or rescan its plug-ins, so it forgets PreDrop.</p>
</body></html>
HTML

cat > "$WORK/distribution.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>Uninstall ZandersPreDrop</title>
    <organization>com.zandersaudio</organization>
    <welcome file="welcome.html" mime-type="text/html"/>
    <conclusion file="conclusion.html" mime-type="text/html"/>
    <options customize="never" require-scripts="true" hostArchitectures="arm64,x86_64"/>
    <domains enable_anywhere="false" enable_currentUserHome="false" enable_localSystem="true"/>
    <choices-outline>
        <line choice="uninstall"/>
    </choices-outline>
    <choice id="uninstall" title="Uninstall ZandersPreDrop">
        <pkg-ref id="$PKG_ID"/>
    </choice>
    <pkg-ref id="$PKG_ID" version="$PKG_VERSION">PreDrop-Uninstall.pkg</pkg-ref>
</installer-gui-script>
XML

SIGN=()
if [[ -n "${SIGN_IDENTITY:-}" ]]; then
  SIGN=(--sign "$SIGN_IDENTITY" --timestamp)
  if [[ -n "${SIGN_KEYCHAIN:-}" ]]; then
    SIGN+=(--keychain "$SIGN_KEYCHAIN")
  fi
fi
productbuild --distribution "$WORK/distribution.xml" --resources "$WORK/resources" \
  --package-path "$WORK/components" ${SIGN[@]+"${SIGN[@]}"} "$OUTPUT"

echo "Built uninstaller: $OUTPUT ($PKG_VERSION)"
