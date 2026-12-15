#!/bin/bash
# Installs Embril Chords on this Mac. No developer tools needed.
# Run from Terminal:  bash ~/Downloads/EmbrilChords-Mac/install.sh
set -e
cd "$(dirname "$0")"
AU="$HOME/Library/Audio/Plug-Ins/Components"; V3="$HOME/Library/Audio/Plug-Ins/VST3"
mkdir -p "$AU" "$V3"
rm -rf "$AU/EmbrilChords.component" "$V3/EmbrilChords.vst3"
cp -R EmbrilChords.component "$AU/"
cp -R EmbrilChords.vst3 "$V3/"
# macOS blocks plug-ins downloaded from the internet that aren't signed by Apple. This lifts that block for these two.
xattr -dr com.apple.quarantine "$AU/EmbrilChords.component" "$V3/EmbrilChords.vst3" 2>/dev/null || true
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true
echo ""
echo "Embril Chords installed:"
echo "  $AU/EmbrilChords.component  (Audio Unit)"
echo "  $V3/EmbrilChords.vst3       (VST3)"
echo "Restart LUNA, then load Embril Chords on an instrument track."
