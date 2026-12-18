#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
src=$(realpath "$1")
shell=$(realpath "$2")
out=$(realpath -m "$3")
test "$(git -C "$src" rev-parse HEAD)" = 4ab0d6e2e98f3ec6e85d8837304af692e947bf19
test "$(git -C "$shell" rev-parse HEAD)" = 23f4a2a23865738982441562cb291fce4de6ed92
cd "$src"
python3 -c "import sys;sys.path.insert(0,'tools');import build;build.generate()"
for api in additive transfer pm wt notes; do
  cp "$shell/web/emu/${api}-api.h" "web/emu/${api}-api.h"
  cat "web/emu/${api}-api.h" >> web/emu/felucca_web.c
done
sh web/emu/build.sh
cp "$shell/web/emu/index-additive.html" build/emu/index.html
python3 - <<'PY'
from pathlib import Path
p=Path('build/emu/index.html')
s=p.read_text().replace('@VERSION@','V10.9.28').replace('@PREVIEW@',' (beta clásica)')
for a,b in [
 ('JIANT FM V10.9.28 · BIO Synthetic System','JIANT FM V10.9.28 · Beta clásica'),
 ('const STORE = "jiant-emu-additive-flash-v1";','const STORE = "jiant-emu-classic-10928-flash-v1";'),
 ('href="../">JIANT home','href="../../">JIANT Studio'),
 ('href="devices.html" target="_top"','href="../../../emu/devices.html" target="_top"'),
 ('href="../webapp/installer/"','href="../../#install"'),
 ('href="../webapp/editor/"','href="../../#editor"')
]:
 if s.count(a)!=1: raise ValueError(a)
 s=s.replace(a,b)
p.write_text(s)
PY
for f in worklet.js devices.html transfer.js transfer-ui.js pm.js pm-fm.js pm-ui.js stems.js emu-bar.js; do
  cp "$shell/web/emu/$f" "build/emu/$f"
done
cp "$shell/web/fm1backup.js" build/emu/fm1backup.js
node "$shell/web/emu/additive-boot-test.mjs" build/emu/felucca.wasm
node "$shell/web/emu/wavetable-test.mjs" build/emu/felucca.wasm
node "$shell/web/emu/midi_test.mjs" build/emu/felucca.wasm
node "$shell/web/emu/stems_test.mjs" build/emu/felucca.wasm
cp -r LICENSE LICENSES LICENSING.md build/emu/
mkdir -p "$out"
cp -a build/emu/. "$out/"
sha256sum "$out/felucca.wasm"
