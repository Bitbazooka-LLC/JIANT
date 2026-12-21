#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
# (JIANT EAR) The test site, one folder for a phone: web/ear/index.html at the root, the emulator under emu/, the
# installer and the editor under webapp/ with this build's package under firmware/. After ./build.sh, with emcc.
#   web/ear/make_site.sh [VERSION]  ->  build/ear_site
set -e
cd "$(dirname "$0")/../.."
V=${1:-EAR-$(git rev-parse --short HEAD)}
EMU_PREVIEW=0 sh web/emu/build.sh
rm -rf build/ear_site
python3 web/make_site.py build/felucca.fwsc "$V" build/ear_site
mkdir -p build/ear_site/emu
cp -r build/emu/index.html build/emu/worklet.js build/emu/stems.js build/emu/radio-vis.js build/emu/fm1backup.js build/emu/felucca.wasm build/emu/fonts build/ear_site/emu/
cp web/ear/index.html web/ear/led.js build/ear_site/ && cp -r web/ear/img build/ear_site/   # (beta91: the LED front page, its dot panels and the device's screens)
mkdir -p build/ear_site/guia && cp web/ear/guia.html build/ear_site/guia/index.html && cp web/ear/guide.html build/ear_site/guia/en.html   # (the guide; beta43: in English too)
cp web/ear/smpwav.js build/ear_site/webapp/editor/   # (JIANT EAR) SAMPLES: the WAV converter (editor.html)
python3 web/ear/skin.py build/ear_site             # (the playful look on every page: web/ear/ear.css)
echo "ear: build/ear_site ($V)"
# (for hosts that serve no .fwsc, as the claude.ai pages) the package as base64 text instead; the installer decodes it
if [ "${B64:-0}" = 1 ]; then
  F=build/ear_site/firmware/felucca-$V.fwsc
  base64 -w 76 "$F" > "$F.b64.txt" && rm "$F"
  sed -i "s|felucca-$V\.fwsc\"|felucca-$V.fwsc.b64.txt\"|g" build/ear_site/webapp/installer/index.html build/ear_site/firmware/versions.json
fi
