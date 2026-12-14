#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""v2 bank: 16 multi-frame tables in the WT_Z budget (Rice, 128-point, KEPT 1/2/8).

Same decoder as eng_wave.c wv_frame / wv_step. Not wired into the firmware.
Renders POS sweeps (WAVE) and drum hits whose frame follows the envelope
(the recommended DRUM-X hook) for the factory tables and for this bank.
"""
import math
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
sys.path.insert(0, HERE)
import gen_wave_tables as g  # noqa: E402
import curar_waves as cw  # noqa: E402

N = 128
FS = 44100
PEAK = 104
BUDGET = 8186
NAMES = ["SINE", "FM2", "FMR", "TRISY", "SAWSQ", "DRIVE", "RING", "FOLD",
         "ODD", "PULSE", "STEP", "BITS", "FORMT", "NOISE", "SINTR", "SATUR"]
# drum: midi, decay 0..127, bright-first (attack = frame 7)
DRUM = {
    "SINE": (40, 78), "FM2": (76, 46), "FMR": (79, 42), "TRISY": (48, 70),
    "SAWSQ": (46, 64), "DRIVE": (42, 60), "RING": (81, 38), "FOLD": (74, 44),
    "ODD": (50, 66), "PULSE": (88, 22), "STEP": (70, 36), "BITS": (84, 20),
    "FORMT": (55, 58), "NOISE": (70, 28), "SINTR": (43, 74), "SATUR": (44, 62),
}
PERC_NAMES = ["SUB", "CLICK", "METAL", "COWBELL", "CONGA", "TOM", "HAT", "RIM"]
PERC_PITCH = {"SUB": (36, 90), "CLICK": (78, 18), "METAL": (80, 40), "COWBELL": (74, 36),
              "CONGA": (52, 48), "TOM": (46, 70), "HAT": (78, 14), "RIM": (86, 12)}


def harm(coefs):
    x = [0.0] * N
    for k, a, ph in coefs:
        if k <= 0 or k >= N // 2 or a == 0:
            continue
        for i in range(N):
            x[i] += a * math.sin(2 * math.pi * k * i / N + ph)
    return x


def bandlimit(x, kmax):
    # real DFT, drop bins above kmax, back. 128 points, cheap.
    re = [0.0] * (N // 2 + 1)
    im = [0.0] * (N // 2 + 1)
    for k in range(N // 2 + 1):
        sr = si = 0.0
        for i, v in enumerate(x):
            ang = 2 * math.pi * k * i / N
            sr += v * math.cos(ang)
            si -= v * math.sin(ang)
        re[k] = sr
        im[k] = si
    y = [0.0] * N
    for i in range(N):
        s = re[0]
        for k in range(1, min(kmax, N // 2) + 1):
            ang = 2 * math.pi * k * i / N
            s += 2 * (re[k] * math.cos(ang) - im[k] * math.sin(ang))
        if kmax >= N // 2:
            s += re[N // 2] * math.cos(math.pi * i)
        y[i] = s / N
    return y


def place_peak(x, at=N // 4):
    """Every frame's crest on the same sample, so POS interpolates instead of sliding,
    and the wrap sits opposite the crest."""
    i = max(range(N), key=lambda j: x[j])
    return [x[(j - at + i) % N] for j in range(N)]


def to_i8(x, peak=PEAK):
    m = sum(x) / N
    y = [v - m for v in x]
    pk = max(abs(v) for v in y) or 1.0
    out = []
    for v in y:
        q = int(round(v / pk * peak))
        out.append(max(-120, min(120, q)))
    # one-sample seam polish: if the wrap jumps more than the body, nudge the ends
    return out


def quantize_frames(raw_frames, lock_peak=True):
    seq = [place_peak(f) for f in raw_frames] if lock_peak else raw_frames
    return [to_i8(f) for f in seq]


def lin(a, b, t):
    return [(1 - t) * a[i] + t * b[i] for i in range(len(a))]


def design():
    two = math.tau if hasattr(math, "tau") else 2 * math.pi
    frames = []

    def pack(seq, lock_peak=True):
        frames.append(quantize_frames(seq, lock_peak))

    # SINE: one shape, the decoder copies it across POS
    s = harm([(1, 1.0, 0.0)])
    pack([s] * 8)

    # FM2: ratio 2, index 0 → 0.9, band-limited so the index doesn't alias
    seq = []
    for k in range(8):
        idx = 0.15 * k
        x = []
        for i in range(N):
            ph = two * i / N
            x.append(math.sin(ph + idx * math.sin(2 * ph)))
        seq.append(bandlimit(x, 24))
    pack(seq)

    # FMR: ratio 3, a bell that opens
    seq = []
    for k in range(8):
        idx = 0.18 * k
        x = []
        for i in range(N):
            ph = two * i / N
            x.append(math.sin(ph + idx * math.sin(3 * ph)))
        seq.append(bandlimit(x, 28))
    pack(seq)

    # TRISY: add the triangle's odds
    seq = []
    for k in range(8):
        coefs = [(1, 1.0, 0.0)]
        depth = k / 7
        for h, sgn in ((3, -1), (5, 1), (7, -1), (9, 1)):
            coefs.append((h, depth * sgn / (h * h), 0.0))
        seq.append(harm(coefs))
    pack(seq)

    # SAWSQ: sine → saw (12) → square (odds), three-way along 8 frames
    saw = [(h, 1.0 / h, 0.0) for h in range(1, 21)]
    sqr = [(h, 1.0 / h, 0.0) for h in range(1, 21, 2)]
    sine = harm([(1, 1.0, 0.0)])
    saw_w = harm(saw)
    sqr_w = harm(sqr)
    seq = []
    for k in range(8):
        t = k / 7
        if t < 0.5:
            seq.append(lin(sine, saw_w, t / 0.5))
        else:
            seq.append(lin(saw_w, sqr_w, (t - 0.5) / 0.5))
    pack(seq)

    # DRIVE: tanh amount, then band-limit (the clip's aliases die)
    seq = []
    for k in range(8):
        g = 1 + 0.55 * k
        x = [math.tanh(g * math.sin(two * i / N)) for i in range(N)]
        seq.append(bandlimit(x, 20))
    pack(seq)

    # RING: sin * sin(3) depth
    seq = []
    for k in range(8):
        d = k / 7
        x = []
        for i in range(N):
            a = math.sin(two * i / N)
            b = math.sin(3 * two * i / N)
            x.append((1 - d) * a + d * a * b)
        seq.append(bandlimit(x, 16))
    pack(seq)

    # FOLD: one fold, amount 0 → 1, then band-limit
    seq = []
    for k in range(8):
        thr = 1.0 - 0.08 * k
        x = []
        for i in range(N):
            s = math.sin(two * i / N)
            if s > thr:
                s = thr - (s - thr)
            elif s < -thr:
                s = -thr - (s + thr)
            x.append(s)
        seq.append(bandlimit(x, 22))
    pack(seq)

    # ODD: build 1, 3, 5, 7, 9
    seq = []
    for k in range(8):
        coefs = []
        for n, h in enumerate((1, 3, 5, 7, 9, 11, 13, 15)):
            coefs.append((h, (1 if n <= k else k / 7) / h, 0.0))
        seq.append(harm(coefs))
    pack(seq)

    # PULSE: width 0.50 → 0.18, 18 harmonics of the Fourier series
    seq = []
    for k in range(8):
        pw = 0.50 - 0.32 * k / 7
        coefs = []
        for h in range(1, 19):
            coefs.append((h, math.sin(h * math.pi * pw) / h, 0.0))
        seq.append(harm(coefs))
    pack(seq)

    # STEP: equal-amplitude partials, 1 then up to 8. A buzz that grows, the wrap is a zero.
    seq = []
    for top in range(1, 9):
        coefs = [(h, 1.0, 0.0) for h in range(1, top + 1)]
        seq.append(harm(coefs))
    pack(seq)

    # BITS: quantize a sine to 16..3 levels, then band-limit so the steps don't alias
    seq = []
    for levels in (16, 12, 9, 7, 6, 5, 4, 3):
        raw = []
        for i in range(N):
            s = math.sin(two * i / N)
            v = int(round((s * 0.5 + 0.5) * (levels - 1)))
            raw.append(v / (levels - 1) * 2 - 1)
        seq.append(bandlimit(raw, 16))
    pack(seq)

    # FORMT: ah → oh → eh → ee, clusters around a moving formant (integer harmonics)
    seq = []
    centers = (2, 3, 4, 5, 6, 7, 8, 9)
    for c in centers:
        coefs = [(1, 0.55, 0.0), (2, 0.25, 0.0)]
        for h in range(1, 18):
            w = math.exp(-((h - c) ** 2) / 4.5)
            coefs.append((h, 0.9 * w, 0.0))
        seq.append(harm(coefs))
    pack(seq)

    # NOISE: one phase set, a tilt that opens the top. Same phases ⇒ the morph is a filter.
    rng = __import__("random").Random(11)
    phases = [rng.random() * two for _ in range(2, 21)]
    seq = []
    for k in range(8):
        coefs = [(1, 0.25, 0.0)]
        for n, h in enumerate(range(2, 21)):
            tilt = (k / 7) ** 1.4
            amp = 0.15 + tilt * (0.55 if h < 8 else 1.0) * (1.0 if h < 16 else 0.45)
            coefs.append((h, amp, phases[n]))
        seq.append(harm(coefs))
    pack(seq, lock_peak=False)

    # SINTR: a short sine→triangle, stored as 8 so POS is even (nearly linear)
    seq = []
    for k in range(8):
        d = 0.45 * k / 7
        seq.append(harm([(1, 1.0, 0.0), (3, -d / 9, 0.0), (5, d / 25, 0.0)]))
    pack(seq)

    # SATUR: asymmetric soft clip (even harmonics), band-limited
    seq = []
    for k in range(8):
        a = 0.05 * k
        g = 1 + 0.35 * k
        x = []
        for i in range(N):
            s = math.sin(two * i / N)
            x.append(math.tanh(g * s) + a * s * s)
        seq.append(bandlimit(x, 18))
    pack(seq)

    assert len(frames) == 16 and all(len(t) == 8 and len(t[0]) == 128 for t in frames)
    return frames


def design_perc():
    """Eight drum cycles. Integer partials only, so the loop does not click.
    Played lower than a hat's MIDI so the partials land in the metal band."""
    two = 2 * math.pi
    frames = []

    def pack(seq, lock_peak=True):
        frames.append(quantize_frames(seq, lock_peak))

    # SUB: a little 2nd falls away, the tail is the fundamental
    pack([harm([(1, 1.0, 0.0), (2, 0.45 * (1 - k / 7), 0.0)]) for k in range(8)])
    # CLICK: bright buzz (partials 3..10) into a sine
    seq = []
    for k in range(8):
        d = 1 - k / 7
        coefs = [(1, 0.4 + 0.6 * (k / 7), 0.0)]
        for h in range(3, 11):
            coefs.append((h, d * 0.7, 0.0))
        seq.append(harm(coefs))
    pack(seq)
    # METAL: 5, 7, 11, 13, 17 coming in together
    seq = []
    for k in range(8):
        d = k / 7
        coefs = [(1, 0.35, 0.0)]
        for h, a in ((5, 1.0), (7, 0.85), (11, 0.7), (13, 0.5), (17, 0.35)):
            coefs.append((h, d * a, 0.0))
        seq.append(harm(coefs))
    pack(seq)
    # COWBELL: two fixed clusters, the upper one opens
    seq = []
    for k in range(8):
        d = 0.35 + 0.65 * k / 7
        seq.append(harm([(6, 1.0, 0.0), (7, 0.6, 0.4), (9, d, 0.2), (10, d * 0.7, 0.8)]))
    pack(seq)
    # CONGA: a low formant that loses its top
    seq = []
    for k in range(8):
        d = 1 - k / 7
        seq.append(harm([(1, 0.5, 0.0), (2, 0.8, 0.0), (3, 1.0, 0.0), (4, 0.7 * d, 0.0),
                         (5, 0.45 * d, 0.0), (6, 0.25 * d, 0.0)]))
    pack(seq)
    # TOM: body partials 1–4
    seq = []
    for k in range(8):
        d = k / 7
        seq.append(harm([(1, 1.0, 0.0), (2, 0.35 + 0.4 * d, 0.0), (3, 0.15 * d, 0.0), (4, 0.08 * d, 0.0)]))
    pack(seq)
    # HAT: the same phases as a filter opening, partials 4..16 (played at MIDI 78, top ~6 kHz)
    rng = __import__("random").Random(19)
    phases = [rng.random() * two for _ in range(4, 17)]
    seq = []
    for k in range(8):
        coefs = []
        for n, h in enumerate(range(4, 17)):
            coefs.append((h, 0.25 + (k / 7) * (1.0 if h < 12 else 0.6), phases[n]))
        seq.append(harm(coefs))
    pack(seq, lock_peak=False)
    # RIM: a short stack 8, 11, 14
    seq = []
    for k in range(8):
        d = 0.4 + 0.6 * k / 7
        seq.append(harm([(8, 1.0, 0.0), (11, d, 0.3), (14, d * 0.6, 0.6)]))
    pack(seq)
    assert len(frames) == 8
    return frames


def linearity(frames):
    """1 when the 8 frames are the device's linear blend of the ends."""
    a, b = frames[0], frames[7]
    err = 0
    energy = 0
    for k in range(1, 7):
        for i in range(N):
            mix = ((a[i] * (7 - k) + b[i] * k + 896) * 2 + 7) // 14 - 128
            d = frames[k][i] - mix
            err += d * d
            energy += frames[k][i] ** 2
    return 1 - err / max(energy, 1)


def encode(frames, kept):
    z = bytearray()
    offs = []
    prev_bank = []
    for f, nkeep in enumerate(kept):
        seq = [frames[f][0]] if nkeep == 1 else [frames[f][0], frames[f][7]] if nkeep == 2 else frames[f]
        prev = None
        for fr in seq:
            offs.append(len(z))
            c = g.code_frame(fr, prev)
            assert g.decode_frame(c, prev) == fr
            z += c
            prev = fr
        prev_bank.append(seq)
    offs.append(len(z))
    return bytes(z), offs


def choose_kept(frames):
    """8 frames where the morph bends; 2 where a linear blend matches; sine stays 1."""
    kept = []
    for f, fr in enumerate(frames):
        if f == 0:
            kept.append(1)
            continue
        lin_score = linearity(fr)
        # FM, fold, formant, noise, pulse, bits, step bend; the rest can be two ends
        if lin_score > 0.985 and NAMES[f] in ("TRISY", "SINTR", "ODD", "SAWSQ"):
            kept.append(2)
        else:
            kept.append(8)
    z, offs = encode(frames, kept)
    if len(z) > BUDGET:
        for f, name in enumerate(NAMES):
            if kept[f] == 8 and name in ("SINTR", "DRIVE", "SATUR", "RING"):
                kept[f] = 2
        z, offs = encode(frames, kept)
    return kept, z, offs


def stats(fr):
    xs = [int(v) for v in fr]
    pk = max(abs(v) for v in xs) or 1
    rms = math.sqrt(sum(v * v for v in xs) / N)
    dif = [abs(xs[i] - xs[i - 1]) for i in range(1, N)] + [abs(xs[0] - xs[-1])]
    edge = sum(dif) / N
    pwr = []
    for k in range(1, N // 2):
        sr = si = 0.0
        for i, v in enumerate(xs):
            ang = 2 * math.pi * k * i / N
            sr += v * math.cos(ang)
            si -= v * math.sin(ang)
        pwr.append(sr * sr + si * si)
    tot = sum(pwr) or 1
    cen = sum((k + 1) * pwr[k] for k in range(len(pwr))) / tot
    hi = sum(pwr[24:]) / tot
    return pk, rms, edge, dif[-1], cen, hi


def expand_device(frames, nkeep):
    if nkeep == 1:
        return [frames[0]] * 8
    if nkeep == 2:
        a, b = frames[0], frames[7]
        return [[((a[i] * (7 - k) + b[i] * k + 896) * 2 + 7) // 14 - 128 for i in range(N)] for k in range(8)]
    return frames


def wav(path, samples):
    fade = FS // 80
    n = len(samples)
    pk = max(1, max(abs(v) for v in samples))
    body = bytearray()
    for i, v in enumerate(samples):
        s = int(v * 22000 / pk)
        if i < fade:
            s = s * i // fade
        if i + fade > n:
            s = s * (n - i) // fade
        body += struct.pack("<h", max(-32768, min(32767, s)))
    hdr = struct.pack("<4sI4s4sIHHIIHH4sI", b"RIFF", 36 + len(body), b"WAVE", b"fmt ", 16, 1, 1,
                      FS, FS * 2, 2, 16, b"data", len(body))
    open(path, "wb").write(hdr + body)


def play_cycle(frames8, seconds, midi, pos0, pos1):
    """128-point table, POS sweeps pos0→pos1 (0..127). Melodic, full rate."""
    f0 = 440.0 * 2 ** ((midi - 69) / 12)
    n = int(FS * seconds)
    step = f0 * N / FS
    acc = 0.0
    y = []
    for i in range(n):
        pos = pos0 + (pos1 - pos0) * i / max(n - 1, 1)
        g = pos / (127 / 7)
        g0 = int(g) if g < 7 else 6
        t = g - g0 if g < 7 else 1
        fr = frames8[g0]
        fr2 = frames8[min(g0 + 1, 7)]
        p = acc % N
        i0 = int(p) % N
        i1 = (i0 + 1) % N
        f = p - int(p)
        a = fr[i0] * (1 - f) + fr[i1] * f
        b = fr2[i0] * (1 - f) + fr2[i1] * f
        y.append(a * (1 - t) + b * t)
        acc += step
    return y


def play_drum(frames8, seconds, midi, decay):
    """64-point read (even samples, as dx_cyc_fill). Attack = frame 7, tail = frame 0."""
    f0 = 440.0 * 2 ** ((midi - 69) / 12)
    n = int(FS * seconds)
    cyc = [[fr[i] for i in range(0, N, 2)] for fr in frames8]
    step = f0 * 64 / FS
    tau = 0.003 * 2 ** (9 * decay / 127.0)
    acc = 0.0
    y = []
    for i in range(n):
        t = i / FS
        env = math.exp(-t / tau)
        # bright while the hit is loud
        bright = min(1.0, env * 1.4)
        g = bright * 7
        g0 = int(g) if g < 7 else 6
        u = g - g0 if g < 7 else 1
        fr, fr2 = cyc[g0], cyc[min(g0 + 1, 7)]
        p = acc % 64
        i0 = int(p) % 64
        i1 = (i0 + 1) % 64
        f = p - int(p)
        a = fr[i0] * (1 - f) + fr[i1] * f
        b = fr2[i0] * (1 - f) + fr2[i1] * f
        y.append((a * (1 - u) + b * u) * env * 200)
        acc += step
    return y


def emit(path, frames, kept, z, offs, pz, poffs, pkept):
    def blob(name, raw):
        lines = ["static const uint8_t %s[%d] = {" % (name, len(raw))]
        for i in range(0, len(raw), 24):
            lines.append("    " + ", ".join("0x%02x" % b for b in raw[i:i + 24]) + ",")
        lines.append("};")
        return lines
    lines = [
        "/* v2. WAVE bank + DRUM bank, 128-point, Rice, KEPT 1/2/8, same wv_frame.",
        " * Together they fit in today's WT_Z (8186). Not included by the firmware. */",
        "#pragma once",
        "#define V2_NF 16u",
        "#define V2_PNF 8u",
        "#define V2_ZSIZE %du" % len(z),
        "#define V2_PZSIZE %du" % len(pz),
        "#define V2_ALL %du" % (len(z) + len(pz)),
        "static const uint8_t V2_KEPT[16] = {%s};" % ", ".join(str(k) for k in kept),
        "static const uint8_t V2_PKEPT[8] = {%s};" % ", ".join(str(k) for k in pkept),
        "static const uint16_t V2_FOFF[%d] = {" % len(offs),
        "    " + ", ".join(str(v) for v in offs),
        "};",
        "static const uint16_t V2_PFOFF[%d] = {" % len(poffs),
        "    " + ", ".join(str(v) for v in poffs),
        "};",
    ]
    lines += blob("V2_Z", z)
    lines += blob("V2_PZ", pz)
    open(path, "w").write("\n".join(lines) + "\n")


def main():
    data = os.path.join(ROOT, "docs", "curacion", "data")
    out = os.path.join(ROOT, "docs", "curacion", "renders", "v2")
    for sub in ("before/wave", "after/wave", "before/drum", "after/drum", "hero"):
        os.makedirs(os.path.join(out, sub), exist_ok=True)
    frames = design()
    kept, z, offs = choose_kept(frames)
    perc = design_perc()
    pkept = [8] * 8
    pz, poffs = encode(perc, pkept)
    assert len(z) + len(pz) <= BUDGET, (len(z), len(pz))
    emit(os.path.join(data, "wave_tables_v2.h"), frames, kept, z, offs, pz, poffs, pkept)

    factory_kept, factory_off, factory_z = cw.load_header(os.path.join(ROOT, "firmware", "src", "wave_tables.h"))
    factory = cw.decode_tables(factory_kept, factory_off, factory_z)

    rep = ["v2 WAVE %d B + DRUM %d B = %d B (budget %d, factory %d). KEPT %s" % (
        len(z), len(pz), len(z) + len(pz), BUDGET, len(factory_z), kept)]
    met = ["set\tname\tkept\tbytes\tpk\trms\tedge\tseam\tcen\thi\tadj"]
    base = 0
    for f, name in enumerate(NAMES):
        dev = expand_device(frames[f], kept[f])
        nfr = kept[f]
        nbytes = offs[base + nfr] - offs[base]
        base += nfr
        pk, rms, edge, seam, cen, hi = stats(dev[0])
        pk7, rms7, edge7, seam7, cen7, hi7 = stats(dev[7])
        adj = cw.corr(dev[0], dev[1])
        rep.append("%-6s kept %d  %4d B  f0 pk %3d seam %2d cen %4.1f | f7 pk %3d seam %2d cen %4.1f | adj %.2f" % (
            name, nfr, nbytes, pk, seam, cen, pk7, seam7, cen7, adj))
        met.append("after\t%s\t%d\t%d\t%d\t%.1f\t%.1f\t%d\t%.2f\t%.3f\t%.3f" % (
            name, nfr, nbytes, pk, rms, edge, seam, cen, hi, adj))
        wav(os.path.join(out, "after/wave", "%s.wav" % name), play_cycle(dev, 0.90, 67, 0, 127))
        midi, dec = DRUM[name]
        wav(os.path.join(out, "after/drum", "%s.wav" % name), play_drum(dev, 0.42, midi, dec))
        fac = factory[f]
        wav(os.path.join(out, "before/wave", "%s.wav" % name), play_cycle(fac, 0.90, 67, 0, 127))
        wav(os.path.join(out, "before/drum", "%s.wav" % name), play_drum(fac, 0.42, midi, dec))
    os.makedirs(os.path.join(out, "after/perc"), exist_ok=True)
    pbase = 0
    for f, name in enumerate(PERC_NAMES):
        dev = expand_device(perc[f], pkept[f])
        nbytes = poffs[pbase + pkept[f]] - poffs[pbase]
        pbase += pkept[f]
        pk, rms, edge, seam, cen, hi = stats(dev[0])
        rep.append("P%-7s %4d B  f0 cen %4.1f seam %2d | f7 cen %4.1f seam %2d" % (
            name, nbytes, cen, seam, stats(dev[7])[4], stats(dev[7])[3]))
        met.append("perc\t%s\t%d\t%d\t%d\t%.1f\t%.1f\t%d\t%.2f\t%.3f\t%.3f" % (
            name, pkept[f], nbytes, pk, rms, edge, seam, cen, hi, cw.corr(dev[0], dev[1])))
        midi, dec = PERC_PITCH[name]
        wav(os.path.join(out, "after/perc", "%s.wav" % name), play_drum(dev, 0.45, midi, dec))
        fp, fr, fe, fs_, fc, fh = stats(fac[0])
        met.append("before\t%s\t%d\t%d\t%d\t%.1f\t%.1f\t%d\t%.2f\t%.3f\t%.3f" % (
            name, factory_kept[f], 0, fp, fr, fe, fs_, fc, fh, cw.corr(fac[0], fac[min(1, 7)])))
    # heroes: the morph you can hear in one take
    heroes = [("FM2", "wave"), ("FORMT", "wave"), ("FOLD", "wave"), ("NOISE", "drum"), ("SAWSQ", "wave")]
    for name, kind in heroes:
        src = os.path.join(out, "after", kind, "%s.wav" % name)
        dst = os.path.join(out, "hero", "%s_%s.wav" % (kind, name))
        open(dst, "wb").write(open(src, "rb").read())
    for name in ("CLICK", "METAL", "HAT", "CONGA", "COWBELL"):
        src = os.path.join(out, "after/perc", "%s.wav" % name)
        open(os.path.join(out, "hero", "perc_%s.wav" % name), "wb").write(open(src, "rb").read())
    text = "\n".join(rep) + "\n"
    open(os.path.join(data, "waves_v2_report.txt"), "w").write(text)
    open(os.path.join(out, "metrics.tsv"), "w").write("\n".join(met) + "\n")
    print(text)
    print("wav bytes", sum(os.path.getsize(os.path.join(dp, f)) for dp, _, fs in os.walk(out) for f in fs if f.endswith(".wav")))


if __name__ == "__main__":
    main()
