#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""Decode WT_Z, score the 16 factory tables, write a same-slot candidate of designed
single cycles (Rice, KEPT 1, size <= WT_ZSIZE) and short mono WAVs. Does not touch firmware."""
import math
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import gen_wave_tables as g  # noqa: E402

NAMES = g.NAMES
N = 128
FS = 44100
PEAK = 108


def load_header(path):
    text = open(path).read()
    kept, offs, z = [], [], bytearray()
    mode = None
    for line in text.splitlines():
        if "WT_KEPT" in line and "{" in line:
            kept = [int(x) for x in line.split("{", 1)[1].split("}")[0].split(",") if x.strip()]
        elif "WT_FOFF" in line:
            mode = "off"
        elif "WT_Z[" in line:
            mode = "z"
        elif mode == "off":
            if "};" in line:
                mode = None
                continue
            offs += [int(x) for x in line.split(",") if x.strip().isdigit() or (x.strip()[:1].isdigit())]
        elif mode == "z":
            if "};" in line:
                mode = None
                continue
            for tok in line.split(","):
                tok = tok.strip().rstrip(",")
                if tok.startswith("0x"):
                    z.append(int(tok, 16))
    offs = [int(x) for x in offs]
    return kept, offs, bytes(z)


def decode_tables(kept, offs, z):
    tables = []
    j = 0
    for f, n in enumerate(kept):
        frames = []
        prev = None
        for s in range(n):
            raw = z[offs[j + s]:offs[j + s + 1]]
            fr = g.decode_frame(raw, prev)
            assert len(fr) == N
            frames.append(fr)
            prev = fr
        j += n
        if n == 1:
            exp = frames * 8
        elif n == 2:
            a, b = frames
            exp = [[((a[i] * (7 - k) + b[i] * k + 896) * 2 + 7) // 14 - 128 for i in range(N)] for k in range(8)]
        else:
            exp = frames
        tables.append(exp)
    return tables


def stats(fr):
    xs = [int(v) for v in fr]
    pk = max(abs(v) for v in xs) or 1
    mean = sum(xs) / N
    rms = math.sqrt(sum(v * v for v in xs) / N)
    dif = [abs(xs[i] - xs[i - 1]) for i in range(1, N)]
    dif.append(abs(xs[0] - xs[-1]))
    edge = sum(dif) / N
    seam = dif[-1]
    med = sorted(dif)[N // 2]
    # harmonics of one cycle: bin k is harmonic k
    re = [0.0] * (N // 2)
    im = [0.0] * (N // 2)
    for k in range(N // 2):
        sr = si = 0.0
        for i, v in enumerate(xs):
            ang = 2 * math.pi * k * i / N
            sr += v * math.cos(ang)
            si -= v * math.sin(ang)
        re[k] = sr
        im[k] = si
    pwr = [re[k] * re[k] + im[k] * im[k] for k in range(N // 2)]
    tot = sum(pwr[1:]) or 1.0
    cen = sum(k * pwr[k] for k in range(1, N // 2)) / tot
    hi = sum(pwr[17:]) / tot
    return dict(pk=pk, mean=mean, rms=rms, edge=edge, seam=seam, med=med, cen=cen, hi=hi,
                seam_bad=seam > max(6, med * 3))


def corr(a, b):
    a = [float(v) for v in a]
    b = [float(v) for v in b]
    ma = sum(a) / N
    mb = sum(b) / N
    va = sum((v - ma) ** 2 for v in a)
    vb = sum((v - mb) ** 2 for v in b)
    if va < 1e-6 or vb < 1e-6:
        return 1.0
    return sum((a[i] - ma) * (b[i] - mb) for i in range(N)) / math.sqrt(va * vb)


def cycle_from(samples):
    xs = [float(v) for v in samples]
    m = sum(xs) / N
    xs = [v - m for v in xs]
    pk = max(abs(v) for v in xs) or 1.0
    y = [int(round(v / pk * PEAK)) for v in xs]
    return [max(-108, min(108, v)) for v in y]


def harm(amps, phases=None):
    def fn(i):
        s = 0.0
        for k, a in enumerate(amps, 1):
            ph = 0.0 if not phases else phases[k - 1]
            s += a * math.sin(2 * math.pi * k * i / N + ph)
        return s
    return cycle_from(fn(i) for i in range(N))


def sample(fn):
    return cycle_from(fn(i) for i in range(N))


def design():
    two_pi = 2 * math.pi

    def fm(i, ratio, index):
        ph = two_pi * i / N
        return math.sin(ph + index * math.sin(ratio * ph))

    def fold(i):
        s = math.sin(two_pi * i / N)
        t = 0.55
        if s > t:
            s = t - (s - t)
        elif s < -t:
            s = -t - (s + t)
        return s

    def drive(i, g, asym=0.0):
        s = math.sin(two_pi * i / N)
        return math.tanh(g * s) + asym * s * s

    def quant(levels):
        raw = [math.sin(two_pi * i / N) for i in range(N)]
        q = []
        for s in raw:
            v = int(round((s * 0.5 + 0.5) * (levels - 1)))
            q.append(v / (levels - 1) * 2 - 1)
        return cycle_from(q)

    def steps(nstep):
        w = N // nstep
        centers = [math.sin(two_pi * (s * w + w / 2) / N) for s in range(nstep)]
        raw = []
        for i in range(N):
            s = i // w
            u = (i % w) / (w - 1)                    # 1 on the last sample, matches the next step
            if u > 0.65:
                t = (u - 0.65) / 0.35
                a = centers[s]
                b = centers[(s + 1) % nstep]
                raw.append(a * (1 - t) + b * t)
            else:
                raw.append(centers[s])
        return cycle_from(raw)

    def pulse(pw):
        amps = []
        for k in range(1, 24):
            amps.append(math.sin(k * math.pi * pw) / k)
        return harm(amps)

    rng = __import__("random").Random(7)
    phases = [rng.random() * two_pi for _ in range(16)]
    noise_amps = [0.35] + [0.15] + [1.0] * 12 + [0.45, 0.25]   # a body, then a flat band to h16

    return [
        harm([1]),                                              # SINE
        sample(lambda i: fm(i, 2, 0.55)),                      # FM2
        sample(lambda i: fm(i, 3, 0.40)),                      # FMR  3:1, modest
        harm([1, 0, 1 / 9, 0, 1 / 25, 0, 1 / 49]),             # TRISY
        harm([0.55 / k + (0.45 / k if k % 2 else 0) for k in range(1, 13)],
             [-2 * math.pi * k * 40 / N for k in range(1, 13)]),  # SAWSQ, jump off the seam
        sample(lambda i: drive(i, 2.2)),                       # DRIVE
        sample(lambda i: math.sin(two_pi * i / N) * math.sin(3 * two_pi * i / N)),  # RING
        sample(fold),                                          # FOLD
        harm([1, 0, 1 / 3, 0, 1 / 5, 0, 1 / 7, 0, 1 / 9],
             [-2 * math.pi * k * 16 / N for k in range(1, 10)]),  # ODD
        pulse(0.28),                                           # PULSE
        steps(8),                                              # STEP
        quant(7),                                              # BITS
        harm([1, 0.05, 0.08, 0.12, 0.55, 0.72, 0.40, 0.12],
             [-2 * math.pi * k * 20 / N for k in range(1, 9)]),  # FORMT
        harm(noise_amps, phases),                              # NOISE (band-limited, periodic)
        harm([1, 0, 0.22]),                                    # SINTR
        sample(lambda i: drive(i, 1.4, 0.22)),                 # SATUR
    ]


def wav(path, frames_i8, seconds=0.40):
    n = int(FS * seconds)
    acc = 0
    step = (N << 16) // N                                       # one table sample per output sample, 344.5 Hz
    y = []
    fr = frames_i8
    for _ in range(n):
        p = (acc >> 16) & (N - 1)
        q = (p + 1) & (N - 1)
        f = acc & 65535
        a = fr[p] << 8
        b = fr[q] << 8
        y.append(a + ((b - a) * f >> 16))
        acc += step
    pk = max(abs(v) for v in y) or 1
    fade = FS // 200
    out = bytearray()
    for i, v in enumerate(y):
        s = int(v * 23170 / pk)
        if i + fade > n:
            s = s * (n - i) // fade
        s = max(-32768, min(32767, s))
        out += struct.pack("<h", s)
    hdr = struct.pack("<4sI4s4sIHHIIHH4sI", b"RIFF", 36 + len(out), b"WAVE", b"fmt ", 16, 1, 1, FS, FS * 2, 2, 16,
                      b"data", len(out))
    open(path, "wb").write(hdr + out)


def encode(frames):
    z = bytearray()
    offs = []
    for fr in frames:
        offs.append(len(z))
        c = g.code_frame(fr, None)
        assert g.decode_frame(c, None) == fr
        z += c
    offs.append(len(z))
    return bytes(z), offs


def emit_header(path, frames, z, offs):
    lines = [
        "/* Candidate WAVE factory tables. 16 single cycles, int8, Rice, same decoder as eng_wave.c.",
        " * KEPT is 1 for every table (POS does not morph, as SINE already). Not wired in.",
        " * Generated by docs/curacion/tools/curar_waves.py. */",
        "#pragma once",
        "#define CAND_WT_NF 16u",
        "#define CAND_WT_ZSIZE %du" % len(z),
        "static const uint8_t CAND_WT_KEPT[16] = {%s};" % ", ".join(["1"] * 16),
        "static const uint16_t CAND_WT_FOFF[%d] = {" % len(offs),
        "    " + ", ".join(str(v) for v in offs),
        "};",
        "static const int8_t CAND_WT_RAW[16][128] = {",
    ]
    for fr in frames:
        lines.append("    {" + ", ".join(str(v) for v in fr) + "},")
    lines.append("};")
    lines.append("static const uint8_t CAND_WT_Z[CAND_WT_ZSIZE] = {")
    for i in range(0, len(z), 24):
        lines.append("    " + ", ".join("0x%02x" % b for b in z[i:i + 24]) + ",")
    lines.append("};")
    open(path, "w").write("\n".join(lines) + "\n")


def main():
    data = os.path.join(ROOT, "docs", "curacion", "data")
    before = os.path.join(ROOT, "docs", "curacion", "renders", "before")
    after = os.path.join(ROOT, "docs", "curacion", "renders", "after")
    os.makedirs(before, exist_ok=True)
    os.makedirs(after, exist_ok=True)
    kept, offs, z = load_header(os.path.join(ROOT, "firmware", "src", "wave_tables.h"))
    tables = decode_tables(kept, offs, z)
    report = ["# WT_Z fabrica", ""]
    report.append("WT_ZSIZE %d, frames kept %s, raw frames %d" % (len(z), kept, sum(kept)))
    pair = []
    for f, exp in enumerate(tables):
        st = [stats(fr) for fr in exp]
        s0 = st[0]
        spread = 1 - max(corr(exp[0], exp[k]) for k in range(1, 8))
        near = []
        if s0["rms"] < 2:
            near = ["SILENCE"]
        else:
            near = [NAMES[g] for g in range(16) if g != f and stats(tables[g][0])["rms"] >= 2 and corr(exp[0], tables[g][0]) > 0.92]
        pair.append((f, s0, spread, near, st))
        wav(os.path.join(before, "W%02u_%s.wav" % (f, NAMES[f])), exp[0])
        report.append("W%02u %-6s kept %d  pk %3d rms %5.1f edge %5.1f seam %2d (med %4.1f) cen %4.1f hi %4.0f%% spread %.2f %s" % (
            f, NAMES[f], kept[f], s0["pk"], s0["rms"], s0["edge"], s0["seam"], s0["med"], s0["cen"], 100 * s0["hi"],
            spread, "DUP " + ",".join(near) if near else ("SEAM" if s0["seam_bad"] else "")))
    frames = design()
    assert len(frames) == 16
    z2, offs2 = encode(frames)
    assert len(z2) <= len(z)
    emit_header(os.path.join(data, "wave_tables_candidate.h"), frames, z2, offs2)
    report.append("")
    report.append("# candidato (ciclo unico, pico %d)" % PEAK)
    report.append("coded %d B (fabrica %d B)" % (len(z2), len(z)))
    for f, fr in enumerate(frames):
        s0 = stats(fr)
        wav(os.path.join(after, "W%02u_%s.wav" % (f, NAMES[f])), fr)
        report.append("W%02u %-6s pk %3d rms %5.1f edge %5.1f seam %2d cen %4.1f hi %4.0f%%" % (
            f, NAMES[f], s0["pk"], s0["rms"], s0["edge"], s0["seam"], s0["cen"], 100 * s0["hi"]))
    rep = os.path.join(data, "waves_report.txt")
    open(rep, "w").write("\n".join(report) + "\n")
    print("\n".join(report))


if __name__ == "__main__":
    main()
