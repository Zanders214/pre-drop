#!/usr/bin/env bash
#
# Builds the macOS installer, ZandersPreDrop-macOS-universal.pkg, from a
# Release build. The release workflow runs it (after signing the bundles) and
# notarizes what it makes; it also runs locally:
#
#   cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
#   cmake --build build --config Release
#   packaging/macos/build-installer.sh
#
# It installs, for every user:
#
#   VST3        /Library/Audio/Plug-Ins/VST3/ZandersPreDrop.vst3
#   AU          /Library/Audio/Plug-Ins/Components/ZandersPreDrop.component
#   AAX         /Library/Application Support/Avid/Audio/Plug-Ins/ZandersPreDrop.aaxplugin
#   Standalone  /Applications/ZandersPreDrop.app
#
# Every bundle is non-relocatable. pkgbuild makes them relocatable by default,
# and then Installer, finding another bundle with the same ID anywhere on the
# disk (a build folder, a copy in ~/Library), updates that one instead: every
# format shares com.zandersaudio.predrop, so the AAX once landed inside a
# local build's standalone app.
#
# Environment overrides:
#   BUILD_DIR      build tree                         (default: <repo>/build)
#   OUTPUT         the .pkg                           (default: dist/ZandersPreDrop-macOS-universal.pkg)
#   BUILD_NUMBER   appended to the package version    (the release's run number; default none)
#   SIGN_IDENTITY  "Developer ID Installer: Name (TEAMID)" to sign it (default unsigned)
#   SIGN_KEYCHAIN  the keychain holding that identity (default the search list)
#
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$REPO_ROOT/build}"
OUTPUT="${OUTPUT:-dist/ZandersPreDrop-macOS-universal.pkg}"
ARTEFACTS="$BUILD_DIR/PreDrop_artefacts/Release"

VERSION="$(sed -nE 's/^project\(PreDrop VERSION ([0-9.]+).*/\1/p' "$REPO_ROOT/CMakeLists.txt")"
[[ -n "$VERSION" ]] || { echo "error: no version in CMakeLists.txt" >&2; exit 1; }
PKG_VERSION="$VERSION${BUILD_NUMBER:+.$BUILD_NUMBER}"

VST3="$ARTEFACTS/VST3/ZandersPreDrop.vst3"
AU="$ARTEFACTS/AU/ZandersPreDrop.component"
APP="$ARTEFACTS/Standalone/ZandersPreDrop.app"
AAX="$ARTEFACTS/AAX/ZandersPreDrop.aaxplugin"
for bundle in "$VST3" "$AU" "$APP" "$AAX"; do
  [[ -d "$bundle" ]] || { echo "error: $bundle is missing: build the Release configuration first" >&2; exit 1; }
done
[[ -n "$(find "$AAX/Contents" -type f -print -quit)" ]] || { echo "error: $AAX has no binary" >&2; exit 1; }

WORK="$(mktemp -d "${TMPDIR:-/tmp}/predrop-pkg.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT
ROOT="$WORK/root"
mkdir -p \
  "$ROOT/Library/Audio/Plug-Ins/VST3" \
  "$ROOT/Library/Audio/Plug-Ins/Components" \
  "$ROOT/Library/Application Support/Avid/Audio/Plug-Ins" \
  "$ROOT/Applications" \
  "$(dirname "$OUTPUT")"
rm -f "$OUTPUT"

# Without extended attributes: in a synced folder (iCloud Drive's ~/Documents)
# the build's bundles carry Finder info, which pkgbuild would package as ._ files.
ditto --norsrc --noextattr --noqtn "$VST3" "$ROOT/Library/Audio/Plug-Ins/VST3/$(basename "$VST3")"
ditto --norsrc --noextattr --noqtn "$AU"   "$ROOT/Library/Audio/Plug-Ins/Components/$(basename "$AU")"
ditto --norsrc --noextattr --noqtn "$APP"  "$ROOT/Applications/$(basename "$APP")"
ditto --norsrc --noextattr --noqtn "$AAX"  "$ROOT/Library/Application Support/Avid/Audio/Plug-Ins/$(basename "$AAX")"

# Every bundle pkgbuild finds, non-relocatable. -replace also adds the key
# where pkgbuild left it out.
pkgbuild --analyze --root "$ROOT" "$WORK/components.plist" >/dev/null
i=0
while /usr/libexec/PlistBuddy -c "Print :$i" "$WORK/components.plist" >/dev/null 2>&1; do
  plutil -replace "$i.BundleIsRelocatable" -bool NO "$WORK/components.plist"
  i=$((i + 1))
done
[[ "$i" -ge 4 ]] || { echo "error: pkgbuild found $i bundles, expected the 4 formats" >&2; exit 1; }

SIGN=()
if [[ -n "${SIGN_IDENTITY:-}" ]]; then
  SIGN=(--sign "$SIGN_IDENTITY" --timestamp)
  if [[ -n "${SIGN_KEYCHAIN:-}" ]]; then
    SIGN+=(--keychain "$SIGN_KEYCHAIN")
  fi
fi
pkgbuild \
  --root "$ROOT" \
  --component-plist "$WORK/components.plist" \
  --identifier com.zandersaudio.predrop.installer \
  --version "$PKG_VERSION" \
  --install-location / \
  --ownership recommended \
  ${SIGN[@]+"${SIGN[@]}"} \
  "$OUTPUT"

# The guarantee this script exists for: nothing in the package may relocate.
CHECK="$WORK/check"
pkgutil --expand "$OUTPUT" "$CHECK"
if grep -A3 '<relocate>' "$CHECK/PackageInfo" | grep -q '<bundle'; then
  echo "error: the package still has relocatable bundles:" >&2
  grep -A6 '<relocate>' "$CHECK/PackageInfo" >&2
  exit 1
fi

echo "Built installer: $OUTPUT ($PKG_VERSION)"
