#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Package a self-contained, hardware-free JIANT FM preview."""
import base64
import html
from pathlib import Path

root = Path("build/emu")
h = (root / "index.html").read_text(encoding="utf-8")
def b64(p):
    return base64.b64encode(p.read_bytes()).decode("ascii")
def once(old, new):
    global h
    if h.count(old) != 1:
        raise SystemExit(f"Expected one match for {old[:90]!r}, found {h.count(old)}")
    h = h.replace(old, new, 1)

start = h.index("// ------------------------------------------------------------------ the FM-1 panel")
end = h.index("// ------------------------------------------------------------------ switching on", start)
h = h[:start] + "let xfer = null, bar = null, pmPanel = null;\n\n" + h[end:]
once('<div class="emubar" id="emubar"></div>', '')
once('<details class="stems" id="pm"><summary>Project manager</summary></details>', '')
once('<details class="stems" id="xfer"><summary>FM-1 ⇄ emulator</summary></details>', '')
once('url("fonts/DotGothic16-subset.woff")',
     'url("data:font/woff;base64,' + b64(root / "fonts/DotGothic16-subset.woff") + '")')
once(next(line.strip().removesuffix(",") for line in h.splitlines() if 'fetch("felucca.wasm"' in line),
     'Promise.resolve(embedded("jiant-wasm").buffer)')
once('ac.audioWorklet.addModule("worklet.js?v=" + Date.now())',
     'loadEmbeddedWorklet(ac)')
once('<script type="module">', '''<script id="jiant-wasm" type="application/octet-stream">''' +
     b64(root / "felucca.wasm") + '''</script>
<script id="jiant-worklet" type="application/octet-stream">''' + b64(root / "worklet.js") + '''</script>
<script type="module">
const embedded = (id) => Uint8Array.from(atob(document.getElementById(id).textContent.trim()), c => c.charCodeAt(0));
async function loadEmbeddedWorklet(ac) {
  const url = URL.createObjectURL(new Blob([embedded("jiant-worklet")], { type: "text/javascript" }));
  try { await ac.audioWorklet.addModule(url); } finally { URL.revokeObjectURL(url); }
}
''')
once('const STORE = "jiant-emu-additive-flash-v1";', 'const STORE = "jiant-emu-classic-10928-flash-v1";')
once('JIANT FM V10.9.28 · BIO Synthetic System', 'JIANT FM V10.9.28 · Beta clásica')
once('<button id="go" type="button">Switch on</button>', '<button id="go" type="button">Encender emulador</button>')
once('<nav><a href="../">JIANT home</a>', '<nav><a href="https://juanjiant-bit.github.io/JIANT/studio/">JIANT Studio</a>')
# The portable preview has no adjacent installer or editor.
once('<a href="devices.html" target="_top">Other devices (SMK-37, MPC Sample)</a> · ', '')
once('<a href="../webapp/installer/">Installer (approved version)</a> ·\n    <a href="../webapp/editor/">Editor</a>', '')
license_text = html.escape((root / "fonts/OFL.txt").read_text(encoding="utf-8"))
once('</body>', '<details style="margin:16px"><summary>DotGothic16 · SIL OFL 1.1</summary><pre style="white-space:pre-wrap">' + license_text + '</pre></details>\n</body>')
once('<a href="fonts/OFL.txt">SIL OFL 1.1</a>', 'SIL OFL 1.1')
out = Path("build/JIANT-FM-V10.9.28-emulador.html")
out.write_text(h, encoding="utf-8")
print(f"Portable emulator: {out}, {out.stat().st_size} bytes")
