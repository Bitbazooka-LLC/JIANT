#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build the isolated classic beta installer and add its selector to Studio."""
import hashlib
import json
import re
import shutil
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MARK = "fm-install-channel"
VERSION = "V10.9.28-preview"


def once(s, old, new):
    if s.count(old) != 1:
        raise ValueError(f"Expected one Studio anchor {old!r}, found {s.count(old)}")
    return s.replace(old, new, 1)


def studio(directory):
    hp, jp = directory / "index.html", directory / "studio.js"
    h, j = hp.read_text(encoding="utf-8"), jp.read_text(encoding="utf-8")
    if MARK not in h:
        h = once(h, '    <p class="note safe" data-t="instSafe"></p>',
                 '''    <p class="note safe" data-t="instSafe"></p>
    <span class="seg" id="fm-install-channel" role="group" data-t-label="instChannel" hidden>
      <button type="button" data-classic="0" data-t="emuVerRec" aria-pressed="true"></button>
      <button type="button" data-classic="1" data-t="instClassic" aria-pressed="false"></button>
    </span>''')
    if "let classicInstall = false;" not in j:
        j = once(j, '    instSafe: "Mientras', '    instChannel: "Versión de instalación", instClassic: "Beta clásica",\n    instSafe: "Mientras')
        j = once(j, '    instSafe: "While', '    instChannel: "Install version", instClassic: "Classic beta",\n    instSafe: "While')
        j = once(j, "const frames = {", "let classicInstall = false;\nconst frames = {")
        j = once(j, 'const VIEW_FRAME = {', '''document.querySelectorAll("#fm-install-channel [data-classic]").forEach((b) => b.addEventListener("click", () => {
  const next = b.dataset.classic === "1";
  if (classicInstall === next) return;
  classicInstall = next;
  frames.install.fw = null;
  if (state.view === "install" && state.fw === "fm") loadFrame("install");
  render();
}));
const VIEW_FRAME = {''')
        j = once(j, "  f.fw = state.fw;\n  const q = k ===", '''  f.fw = state.fw;
  if (k === "install" && state.fw === "fm" && classicInstall) {
    f.el.src = new URL("classic/webapp/installer/", location.href).href;
    return;
  }
  const q = k ===''')
        j = once(j, '  $("insttitle").textContent = t(', '''  $("fm-install-channel").hidden = state.fw !== "fm";
  document.querySelectorAll("#fm-install-channel [data-classic]").forEach((b) =>
    b.setAttribute("aria-pressed", String((b.dataset.classic === "1") === classicInstall)));
  $("insttitle").textContent = t(''')
    if MARK not in h or "let classicInstall = false;" not in j:
        raise ValueError("Incomplete Studio selector")
    hp.write_text(h, encoding="utf-8")
    jp.write_text(j, encoding="utf-8")


def publish(pages):
    manifest = json.loads((ROOT / "web/STUDIO_CLASSIC.json").read_text())
    package = ROOT / "web/studio/classic/felucca.fwsc"
    if hashlib.sha256(package.read_bytes()).hexdigest() != manifest["sha256"]:
        raise ValueError("Classic firmware checksum mismatch")
    if manifest["version"] != VERSION:
        raise ValueError("Classic firmware version mismatch")
    sys.path.insert(0, str(ROOT / "web"))
    import make_site
    with tempfile.TemporaryDirectory() as tmp:
        generated = Path(tmp)
        make_site.main(package, VERSION, generated)
        installer = generated / "webapp/installer/index.html"
        h = installer.read_text(encoding="utf-8")
        pattern = r"(?m)^const meta = (.*);$"
        matches = re.findall(pattern, h)
        if len(matches) != 1:
            raise ValueError("Installer metadata not found")
        meta = json.loads(matches[0])
        meta["versions"][0].update(edition="CLÁSICA", status="beta")
        h = re.sub(pattern, lambda _: "const meta = " + json.dumps(meta) + ";", h, count=1)
        h = once(h, '>BETA</p>', '>BETA CLÁSICA</p>')
        h = once(h, '  $("edition-info").textContent = t((v.edition || "").startsWith("SAMPLE") ? "editionSample" : (v.edition || "").startsWith("ADDITIVE") ? "editionAdd" : "editionStandard");',
                 '  $("edition-info").textContent = lang === "es" ? "Beta con la interfaz clásica de parámetros." : "Beta with the classic parameter interface.";')
        installer.write_text(h, encoding="utf-8")
        versions = generated / "firmware/versions.json"
        v = json.loads(versions.read_text())
        v[0].update(edition="CLÁSICA", status="beta")
        versions.write_text(json.dumps(v, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
        target = pages / "studio/classic"
        if target.exists():
            shutil.rmtree(target)
        (target / "webapp").mkdir(parents=True)
        shutil.copytree(generated / "webapp/installer", target / "webapp/installer")
        shutil.copytree(generated / "firmware", target / "firmware")
    studio(pages / "studio")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: publish_studio_classic.py PAGES_DIR | --source")
    if sys.argv[1] == "--source":
        studio(ROOT / "web/studio")
    else:
        publish(Path(sys.argv[1]).resolve())
