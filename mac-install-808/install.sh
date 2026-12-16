#!/bin/bash
# Installs Embril 808 Lab on this Mac. No developer tools needed.
# Run from Terminal:  bash ~/Downloads/Embril808-Mac/install.sh
set -e
cd "$(dirname "$0")"
AU="$HOME/Library/Audio/Plug-Ins/Components"; V3="$HOME/Library/Audio/Plug-Ins/VST3"
mkdir -p "$AU" "$V3"
rm -rf "$AU/Embril808.component" "$V3/Embril808.vst3"
cp -R Embril808.component "$AU/"
cp -R Embril808.vst3 "$V3/"
# macOS blocks plug-ins downloaded from the internet that aren't signed by Apple. This lifts that block for these two.
xattr -dr com.apple.quarantine "$AU/Embril808.component" "$V3/Embril808.vst3" 2>/dev/null || true
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true
echo ""
echo "Embril 808 Lab installed:"
echo "  $AU/Embril808.component  (Audio Unit - Logic)"
echo "  $V3/Embril808.vst3       (VST3)"
echo "Restart Logic, make a Software Instrument track, then pick"
echo "  Instrument slot > AU Instruments > Embril > Embril 808 Lab"
