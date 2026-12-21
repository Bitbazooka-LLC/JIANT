#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
# (JIANT EAR) the site's pages in the receiver's LED look: web/ear/ear.css (JetBrains Mono as "EAR Mono", inlined) before </head>
# of every page, the dot band after <body>, the emulator's skin "ear".   skin.py SITE_DIR
import base64, pathlib, re, sys
here = pathlib.Path(__file__).resolve().parent
css = (here / "ear.css").read_text(encoding="utf-8")
for mark, f in (("@MONO0@", "EARMono-Regular.woff"), ("@MONO1@", "EARMono-ExtraBold.woff")):
    css = css.replace(mark, base64.b64encode((here / "fonts" / f).read_bytes()).decode())
site = pathlib.Path(sys.argv[1])
n = 0
for p in sorted(site.rglob("*.html")):
    if "LICENSES" in p.parts:
        continue
    h = p.read_text(encoding="utf-8")
    if 'id="ear-skin"' in h or "</head>" not in h:
        continue
    h = h.replace('data-skin="fm"', 'data-skin="ear"', 1)
    h = h.replace("</head>", '<style id="ear-skin">\n' + css + "</style>\n</head>", 1)
    h = re.sub(r"(<body[^>]*>)", r'\1<div class="ear-band" aria-hidden="true"><i></i></div>', h, count=1)
    p.write_text(h, encoding="utf-8")
    n += 1
(site / "fonts").mkdir(exist_ok=True)
for lic in ("OFL-Inter.txt", "OFL-JetBrainsMono.txt"):
    (site / "fonts" / lic).write_text((here / "fonts" / lic).read_text(encoding="utf-8"), encoding="utf-8")
print(f"skin: {n} pages")
