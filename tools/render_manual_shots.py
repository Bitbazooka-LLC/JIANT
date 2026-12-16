#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Refresh the interactive manual's key screens from the public firmware tree."""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
fw = Path(sys.argv[1]).resolve()
version = re.search(r'#define FELUCCA_VERSION "([^"]+)"',
                    (fw / "firmware/src/felucca.c").read_text()).group(1)
with tempfile.TemporaryDirectory(prefix="jiant-manual-") as tmp:
    out = Path(tmp)
    (out / "ppm").mkdir()
    exe = out / "render"
    subprocess.run([
        "cc", "-O1", "-w", f'-DFELUCCA_VERSION="{version}"',
        "-I" + str(fw / "build/gen"), "-I" + str(fw / "firmware/src"),
        "-I" + str(fw / "tests"), "-o", str(exe),
        str(ROOT / "tools/render_manual_shots.c"), "-lm",
    ], check=True)
    subprocess.run([str(exe), str(out)], check=True)
    for ppm in (out / "ppm").glob("JIANT_*.ppm"):
        name = ppm.stem.removeprefix("JIANT_")
        with Image.open(ppm) as image:
            image.convert("RGB").save(ROOT / "web/manual/shots" / (name + ".png"), optimize=True)
