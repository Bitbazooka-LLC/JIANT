#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Score every factory preset through tests/hostsim (dry, one note). Writes a TSV.
A few short mono clips of the flagged ones go under renders/before/presets/.
Does not change firmware. hostsim must already be built at /tmp/hostsim."""
import math
import os
import re
import struct
import subprocess
import pathlib

ROOT = pathlib.Path(__file__).resolve().parents[3]
HOST = os.environ.get("HOSTSIM", "/tmp/hostsim")
ORDER = [
    (0, "ANALOG", "eng_analog.c"),
    (2, "PHASE", "eng_phase.c"),
    (3, "MATH", "eng_lofi.c"),
    (5, "VOICE", "eng_formant.c"),
    (7, "WHEEL", "eng_wheel.c"),
    (8, "STRING", "eng_string.c"),
    (9, "WAVE", "eng_wave.c"),
    (10, "DRUM", "eng_drum.c"),
    (11, "WEST", "eng_west.c"),
    (12, "FM6", "eng_fm6.c"),
    (13, "ADD", "eng_add.c"),
    (14, "ANIMAL", "eng_animal.c"),
    (15, "INPUT", "eng_input.c"),
]


def names_of(fn):
    t = (ROOT / "firmware/src" / fn).read_text()
    m = re.search(r"static const preset_t \w+\[\] = \{(.*?)\n\};", t, re.S)
    return re.findall(r'\n    \{"([^"]+)"', m.group(1))


def corr(a, b):
    n = min(len(a), len(b))
    if n < 8:
        return 0.0
    a, b = a[:n], b[:n]
    ma, mb = sum(a) / n, sum(b) / n
    va = sum((v - ma) ** 2 for v in a)
    vb = sum((v - mb) ** 2 for v in b)
    if va < 1 or vb < 1:
        return 1.0 if va < 1 and vb < 1 else 0.0
    return sum((a[i] - ma) * (b[i] - mb) for i in range(n)) / math.sqrt(va * vb)


def mono(path):
    raw = path.read_bytes()[44:]
    xs = []
    for i in range(0, len(raw) - 3, 4):
        l, r = struct.unpack_from("<hh", raw, i)
        xs.append((l + r) // 2)
    a, b = int(0.06 * 44100), int(0.48 * 44100)
    return xs[a:b]


def wav_mono(path, xs):
    fade = 200
    out = bytearray()
    pk = max(1, max(abs(v) for v in xs))
    n = len(xs)
    for i, v in enumerate(xs):
        s = int(v * 20000 / pk)
        if i + fade > n:
            s = s * (n - i) // fade
        s = max(-32768, min(32767, s))
        out += struct.pack("<h", s)
    hdr = struct.pack("<4sI4s4sIHHIIHH4sI", b"RIFF", 36 + len(out), b"WAVE", b"fmt ", 16, 1, 1,
                      44100, 44100 * 2, 2, 16, b"data", len(out))
    path.write_bytes(hdr + out)


def main():
    rows = []
    audio = {}
    env = os.environ.copy()
    env.update(SECS="1", NOTE="7", SENDS="0,0,0", PRESET="1")
    tmp = pathlib.Path("/tmp/preset_one.wav")
    for idx, eng, fn in ORDER:
        nms = names_of(fn)
        audio[idx] = []
        for pi, name in enumerate(nms):
            subprocess.check_call([HOST, str(idx), str(pi), "1", str(tmp)], env=env,
                                  stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            seg = mono(tmp)
            pk = max(abs(v) for v in seg) if seg else 0
            rms = math.sqrt(sum(v * v for v in seg) / len(seg)) if seg else 0
            edge = sum(abs(seg[i] - seg[i - 1]) for i in range(1, len(seg))) / len(seg) if seg else 0
            dc = sum(seg) / len(seg) if seg else 0
            rows.append([idx, eng, pi, name, pk, rms, edge, dc, seg])
            audio[idx].append(seg[::4])
        print(eng, len(nms), flush=True)
    by = {}
    for r in rows:
        by.setdefault(r[0], []).append(r)
    lines = ["eng\tpreset\tname\tpeak\trms\tedge\tdc\tflag"]
    keep = []
    for idx, eng, fn in ORDER:
        group = by[idx]
        for i, r in enumerate(group):
            flags = []
            if r[5] < 80 and eng != "DRUM":
                flags.append("QUIET")
            if r[6] > 1800 and r[5] > 400:
                flags.append("EDGE")
            dups = [group[j][3] for j in range(len(group)) if j != i and corr(audio[idx][i], audio[idx][j]) > 0.985]
            if dups:
                flags.append("DUP:" + ",".join(dups[:2]))
            r.append(";".join(flags))
            lines.append(f"{eng}\t{r[2]}\t{r[3]}\t{r[4]:.0f}\t{r[5]:.0f}\t{r[6]:.0f}\t{r[7]:.1f}\t{r[9]}")
            if flags and eng != "INPUT" and len(keep) < 14:
                keep.append(r)
    # one clean reference per engine that had no flag on preset 0
    for idx, eng, fn in ORDER:
        if eng in ("INPUT", "DRUM"):
            continue
        r = by[idx][0]
        if not any(k[1] == eng and k[2] == 0 for k in keep):
            keep.append(r)
    dest = ROOT / "docs/curacion/renders/before/presets"
    dest.mkdir(parents=True, exist_ok=True)
    for r in keep:
        slug = re.sub(r"[^A-Za-z0-9]+", "_", r[3]).strip("_")
        wav_mono(dest / f"{r[1]}_{r[2]:02d}_{slug}.wav", r[8][:16000])
    out = ROOT / "docs/curacion/data/presets_metrics.tsv"
    out.write_text("\n".join(lines) + "\n")
    nflag = sum(1 for r in rows if r[9])
    print("presets", len(rows), "flagged", nflag, "clips", len(list(dest.glob('*.wav'))))


if __name__ == "__main__":
    main()
