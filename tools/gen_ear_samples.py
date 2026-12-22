#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""JIANT EAR's factory samples -> build/gen/ear_samples.h (firmware/src/smp.c).

Sixteen slots: 1..8 the kit DRUM-S plays (KICK SNARE CLAP CHAT OHAT TOM RIM COWB, its lanes' order: kit.c DV_*), 9..16
tonal and textures (KEYS PAD VOX BASS BELL AIR BREAK METAL). Each is synthesized here (no float on the target, all of it
here), or read from assets/ear/NN.wav when that file exists (NN = 01..16; 16-bit PCM, mono or stereo, any rate: mixed to
mono, resampled linearly to the slot's rate, cut to its length cap).

Two formats, a slot each (smp.c, docs/JIANT-EAR.es.md 0.2):
- 'U' 8-bit mu-law (G.711, smp.c ulaw_*): a byte a frame, ~38 dB at any level; the kit and VOX (the noisy, bright sounds
  IMA-ADPCM blurs most).
- 'A' IMA-ADPCM in blocks of 32 frames, 20 bytes a block (5 bits a frame): int16 the block's first frame exactly, uint8
  the step index, a spare byte, then 31 nibbles (frame k -> k + 1, low nibble first). A block decodes on its own: any
  frame is at most 31 steps from its block's head. The encoder here searches: each block's starting step index among
  a few (the decoder takes any), each nibble with a frame of lookahead (+2..9 dB over the plain greedy one, the decoder
  the same).
A slot plays at FS >> sh (sh 0 44.1 kHz, 1 22.05 kHz, 2 11.025 kHz); its root is the MIDI note at which it plays as
recorded. The search is slow (~30 s): the header is kept while this file, the assets and EAR_SMP_SCALE stay the same
(its .stamp beside it).
"""
import math
import random
import struct
import sys
import wave
from pathlib import Path

FS = 44100
BLK = 32
BLK_BYTES = 20
MAX_FR = 65535 // BLK * BLK            # Q16 positions in 32 bits (smp.c): a slot's frames < 65536

STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
        107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
        876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
        5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623,
        27086, 29794, 32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8]


def adp_step(pred, idx, n):
    """the decoder's step (smp.c adp_dec): the next frame from nibble n"""
    st = STEP[idx]
    d = st >> 3
    if n & 1:
        d += st >> 2
    if n & 2:
        d += st >> 1
    if n & 4:
        d += st
    pred = pred - d if n & 8 else pred + d
    pred = max(-32768, min(32767, pred))
    idx = max(0, min(88, idx + IDX[n & 7]))
    return pred, idx


def adp_block(x, b, idx, look):
    """block b coded from step index idx: (the frames decoded, the index after, the squared error)"""
    pred, out, err = x[b], [x[b]], 0
    for k in range(1, BLK):
        t, t2, best = x[b + k], x[b + k + 1] if look and k + 1 < BLK else None, None
        for n in range(16):
            p2, i2 = adp_step(pred, idx, n)
            e = (p2 - t) ** 2
            if t2 is not None:
                e += min((adp_step(p2, i2, m)[0] - t2) ** 2 for m in range(16))
            if best is None or e < best[0]:
                best = (e, n, p2, i2)
        _, n, pred, idx = best
        out.append(n)
        err += (pred - t) ** 2
    return out, idx, err


def adp_encode(x):
    """frames (ints, a multiple of BLK long) -> the blocks"""
    out = bytearray()
    idx = 0
    for b in range(0, len(x), BLK):
        d = sum(abs(x[b + k] - x[b + k - 1]) for k in range(1, BLK)) / (BLK - 1)
        ideal = min(range(89), key=lambda i: abs(STEP[i] - d * 1.2)) if d else 0
        cand = {idx, ideal, max(0, idx - 8), min(88, idx + 8)}
        start = min(cand, key=lambda i: adp_block(x, b, i, False)[2])
        nib, nidx, _ = adp_block(x, b, start, True)
        out += struct.pack("<hBB", x[b], start, 0)
        nib = nib[1:] + [0]
        for k in range(0, BLK, 2):
            out.append(nib[k] | nib[k + 1] << 4)
        idx = nidx
    return bytes(out)


# 8-bit mu-law, G.711 (smp.c ulaw_enc / EAR_ULAW)
def ulaw_enc(x):
    sign = 0x80 if x < 0 else 0
    x = min(32635, -x if x < 0 else x) + 0x84
    e = max(0, min(7, x.bit_length() - 8))
    return ~(sign | e << 4 | (x >> (e + 3)) & 15) & 0xFF


def ulaw_dec(u):
    u = ~u & 0xFF
    e, m = u >> 4 & 7, u & 15
    x = ((m << 3) + 0x84 << e) - 0x84
    return -x if u & 0x80 else x


def adp_decode(d):
    x = []
    for b in range(0, len(d), BLK_BYTES):
        pred, idx, _ = struct.unpack_from("<hBB", d, b)
        x.append(pred)
        for k in range(BLK - 1):
            n = d[b + 4 + (k >> 1)] >> (4 * (k & 1)) & 15
            pred, idx = adp_step(pred, idx, n)
            x.append(pred)
    return x


# ------------------------------------------------------------------------------------------------- synthesis ---
rnd = random.Random(0xEA2)


def noise():
    return rnd.uniform(-1.0, 1.0)


class Biquad:
    def __init__(self, kind, f, q, fs):
        w = 2 * math.pi * f / fs
        a = math.sin(w) / (2 * q)
        c = math.cos(w)
        if kind == "lp":
            b0, b1, b2 = (1 - c) / 2, 1 - c, (1 - c) / 2
        elif kind == "hp":
            b0, b1, b2 = (1 + c) / 2, -(1 + c), (1 + c) / 2
        else:                                         # band pass, peak 0 dB
            b0, b1, b2 = a, 0.0, -a
        a0, a1, a2 = 1 + a, -2 * c, 1 - a
        self.b = (b0 / a0, b1 / a0, b2 / a0)
        self.a = (a1 / a0, a2 / a0)
        self.z = [0.0, 0.0, 0.0, 0.0]

    def __call__(self, x):
        b0, b1, b2 = self.b
        a1, a2 = self.a
        x1, x2, y1, y2 = self.z
        y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2
        self.z = [x, x1, y, y1]
        return y


def env_exp(t, tau):
    return math.exp(-t / tau)


def s_kick(fs, n):
    out, ph = [], 0.0
    for i in range(n):
        t = i / fs
        f = 45 + 110 * math.exp(-t / 0.035)
        ph += 2 * math.pi * f / fs
        y = math.sin(ph) * env_exp(t, 0.22) * (1 - math.exp(-t / 0.0008))
        y += 0.35 * noise() * env_exp(t, 0.003)
        out.append(math.tanh(1.6 * y))
    return out


def s_snare(fs, n):
    bp, hp, out, ph = Biquad("bp", 2400, 0.7, fs), Biquad("hp", 900, 0.7, fs), [], 0.0
    for i in range(n):
        t = i / fs
        ph += 2 * math.pi * (185 + 40 * math.exp(-t / 0.02)) / fs
        tone = math.sin(ph) * env_exp(t, 0.05)
        nz = hp(bp(noise()) * 2.5) * env_exp(t, 0.09)
        out.append(math.tanh(0.8 * tone + 1.1 * nz))
    return out


def s_clap(fs, n):
    bp, out = Biquad("bp", 1300, 1.4, fs), []
    for i in range(n):
        t = i / fs
        e = 0.0
        for k, d in enumerate((0.0, 0.011, 0.022, 0.034)):
            if t >= d:
                e = max(e, env_exp(t - d, 0.006 if k < 3 else 0.12))
        out.append(math.tanh(3.0 * bp(noise()) * e))
    return out


def s_hat(fs, n, tau):
    hp, bp, out = Biquad("hp", 7000, 0.7, fs), Biquad("bp", 10000, 0.9, fs), [],
    ratios = (2.0, 3.0, 4.16, 5.43, 6.79, 8.21)
    ph = [0.0] * 6
    out = []
    for i in range(n):
        t = i / fs
        m = 0.0
        for k, r in enumerate(ratios):
            ph[k] += 2 * math.pi * 40 * r * 4.2 / fs
            m += 1.0 if math.sin(ph[k]) > 0 else -1.0
        y = hp(bp(m / 6 + 0.6 * noise())) * env_exp(t, tau)
        out.append(math.tanh(2.5 * y))
    return out


def s_tom(fs, n):
    out, ph = [], 0.0
    for i in range(n):
        t = i / fs
        ph += 2 * math.pi * (95 + 60 * math.exp(-t / 0.05)) / fs
        out.append(math.tanh(1.3 * math.sin(ph) * env_exp(t, 0.16) + 0.15 * noise() * env_exp(t, 0.004)))
    return out


def s_rim(fs, n):
    bp, out, ph = Biquad("bp", 1700, 3.0, fs), [], 0.0
    for i in range(n):
        t = i / fs
        ph += 2 * math.pi * 1700 / fs
        out.append(math.tanh(2.0 * (bp(noise()) * 2 + 0.6 * math.sin(ph)) * env_exp(t, 0.012)))
    return out


def s_cowbell(fs, n):
    bp, out, a, b = Biquad("bp", 900, 1.2, fs), [], 0.0, 0.0
    for i in range(n):
        t = i / fs
        a += 540 / fs
        b += 800 / fs
        sq = (1 if a % 1 < 0.5 else -1) + (1 if b % 1 < 0.5 else -1)
        out.append(math.tanh(1.8 * bp(sq) * (0.6 * env_exp(t, 0.012) + 0.5 * env_exp(t, 0.12))))
    return out


def midi_hz(n):
    return 440.0 * 2 ** ((n - 69) / 12)


def s_keys(fs, n, root):
    f, out = midi_hz(root), []
    for i in range(n):
        t = i / fs
        idx = 1.6 * env_exp(t, 0.35)
        m = math.sin(2 * math.pi * f * 7 * t) * 0.15 * env_exp(t, 0.02)
        y = math.sin(2 * math.pi * f * t + idx * math.sin(2 * math.pi * f * t) + m)
        out.append(0.8 * y * env_exp(t, 0.6) * (1 - math.exp(-t / 0.002)))
    return out


def s_pad(fs, n, root):
    f, lp, out = midi_hz(root), Biquad("lp", 2200, 0.8, fs), []
    det = (-0.11, -0.04, 0.0, 0.05, 0.12)
    ph = [rnd.random() for _ in det]
    for i in range(n):
        y = 0.0
        for k, d in enumerate(det):
            ph[k] = (ph[k] + f * 2 ** (d / 12) / fs) % 1.0
            y += 2 * ph[k] - 1
        out.append(0.5 * lp(y / len(det)))
    return out


def s_vox(fs, n, root):
    f, out = midi_hz(root), []
    fil = [Biquad("bp", fr, q, fs) for fr, q in ((750, 6.0), (1150, 8.0), (2800, 10.0))]
    gains = (1.0, 0.6, 0.25)
    ph = 0.0
    for i in range(n):
        t = i / fs
        ph = (ph + f * (1 + 0.004 * math.sin(2 * math.pi * 5.2 * t)) / fs) % 1.0
        src = (2 * ph - 1) + 0.05 * noise()
        y = sum(g * flt(src) for g, flt in zip(gains, fil))
        out.append(1.6 * y * min(1.0, t / 0.05))
    return out


def s_bass(fs, n, root):
    f, out, ph, z = midi_hz(root), [], 0.0, 0.0
    for i in range(n):
        t = i / fs
        ph = (ph + f / fs) % 1.0
        saw = 2 * ph - 1
        c = 0.02 + 0.5 * env_exp(t, 0.08)
        z += c * (saw - z)
        out.append(math.tanh(1.5 * z) * env_exp(t, 0.5))
    return out


def s_bell(fs, n, root):
    f, out = midi_hz(root), []
    for i in range(n):
        t = i / fs
        y = math.sin(2 * math.pi * f * t + 2.2 * env_exp(t, 0.4) * math.sin(2 * math.pi * f * 3.5 * t))
        y += 0.3 * math.sin(2 * math.pi * f * 2.76 * t) * env_exp(t, 0.25)
        out.append(0.7 * y * env_exp(t, 0.55))
    return out


def s_air(fs, n):
    bp1, bp2, out = Biquad("bp", 500, 2.0, fs), Biquad("bp", 1500, 3.0, fs), []
    for i in range(n):
        t = i / fs
        sw = 0.5 + 0.5 * math.sin(2 * math.pi * 0.7 * t)
        y = bp1(noise()) * (1 - sw) + bp2(noise()) * sw + 0.2 * math.sin(2 * math.pi * 110 * t)
        out.append(1.4 * y * min(1.0, t / 0.2, (n / fs - t) / 0.2))
    return out


def s_metal(fs, n):
    out, ph = [], [0.0] * 4
    fr = (420, 1067, 1592, 2513)
    for i in range(n):
        t = i / fs
        y = 0.0
        for k, f in enumerate(fr):
            ph[k] += 2 * math.pi * f / fs
            y += math.sin(ph[k] + 1.5 * math.sin(ph[(k + 1) % 4])) * env_exp(t, 0.1 + 0.08 * k)
        out.append(math.tanh(0.6 * y))
    return out


ULAW = {"KICK", "SNARE", "CLAP", "CHAT", "OHAT", "TOM", "RIM", "COWB", "VOX"}   # (the rest: IMA-ADPCM)


def mix_into(dst, src, at, g=1.0):
    for i, v in enumerate(src):
        if at + i < len(dst):
            dst[at + i] += g * v


def s_break(fs, n):
    """one bar at 120 BPM: the kit's sounds, a breakbeat"""
    out = [0.0] * n
    st = int(fs * 60 / 120 / 4)                       # a sixteenth
    kick, snare = s_kick(fs, int(0.4 * fs)), s_snare(fs, int(0.25 * fs))
    hat = s_hat(fs, int(0.05 * fs), 0.02)
    for k in (0, 6, 10):
        mix_into(out, kick, k * st, 0.9)
    for k in (4, 12, 15):
        mix_into(out, snare, k * st, 0.7 if k != 15 else 0.35)
    for k in range(0, 16, 2):
        mix_into(out, hat, k * st, 0.35)
    return [math.tanh(v) for v in out]


# (name, synth, sh, seconds, root): sh the rate (FS >> sh); the kit's lanes in kit.c DV_* order
SLOTS = [
    ("KICK", lambda fs, n: s_kick(fs, n), 1, 0.45, 60),
    ("SNARE", lambda fs, n: s_snare(fs, n), 1, 0.25, 60),
    ("CLAP", lambda fs, n: s_clap(fs, n), 1, 0.25, 60),
    ("CHAT", lambda fs, n: s_hat(fs, n, 0.018), 0, 0.06, 60),
    ("OHAT", lambda fs, n: s_hat(fs, n, 0.12), 1, 0.35, 60),
    ("TOM", lambda fs, n: s_tom(fs, n), 1, 0.35, 60),
    ("RIM", lambda fs, n: s_rim(fs, n), 0, 0.05, 60),
    ("COWB", lambda fs, n: s_cowbell(fs, n), 1, 0.25, 60),
    ("KEYS", lambda fs, n: s_keys(fs, n, 60), 1, 0.8, 60),
    ("PAD", lambda fs, n: s_pad(fs, n, 48), 1, 0.8, 48),
    ("VOX", lambda fs, n: s_vox(fs, n, 48), 1, 0.8, 48),
    ("BASS", lambda fs, n: s_bass(fs, n, 36), 1, 0.6, 36),
    ("BELL", lambda fs, n: s_bell(fs, n, 72), 1, 0.8, 72),
    ("AIR", lambda fs, n: s_air(fs, n), 2, 1.5, 60),
    ("BREAK", lambda fs, n: s_break(fs, n), 2, 2.0, 60),
    ("METAL", lambda fs, n: s_metal(fs, n), 1, 0.4, 60),
]


def read_wav(path, fs, n):
    with wave.open(str(path), "rb") as w:
        ch, sw, rate, nf = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
        if sw != 2:
            raise SystemExit(f"{path}: 16-bit PCM only")
        raw = struct.unpack(f"<{nf * ch}h", w.readframes(nf))
    mono = [sum(raw[i * ch:(i + 1) * ch]) / ch / 32768.0 for i in range(nf)]
    out = []
    for i in range(min(n, int(nf * fs / rate))):
        p = i * rate / fs
        k = int(p)
        a, b = mono[min(k, nf - 1)], mono[min(k + 1, nf - 1)]
        out.append(a + (b - a) * (p - k))
    return out


def read_banks(assets):
    """assets/ear/banks.txt: the banks' names ('bank N NAME') and slots ('N K NAME SH ROOT U|A'), their sounds in
    assets/ear/bankN/KK.wav (already at the slot's rate, trimmed and levelled: tools of their own). [] when none"""
    f = assets / "banks.txt"
    if not f.exists():
        return [], []
    names, rows = {}, []
    for ln in f.read_text().splitlines():
        ln = ln.split("#")[0].split()
        if not ln:
            continue
        if ln[0] == "bank":
            names[int(ln[1])] = ln[2]
            continue
        b, k, nm, sh, root, fmt = int(ln[0]), int(ln[1]), ln[2], int(ln[3]), int(ln[4]), ln[5]
        if fmt.startswith("="):                       # (=B: bank B's slot k again: its data shared, no bytes)
            rows.append((b, k, nm[:6], sh, root, ("=", int(fmt[1:])), assets / f"bank{int(fmt[1:])}" / f"{k:02d}.wav"))
            continue
        rows.append((b, k, nm[:6], sh, root, 1 if fmt == "U" else 0, assets / f"bank{b}" / f"{k:02d}.wav"))
    rows.sort(key=lambda r: r[:2])
    for i, r in enumerate(rows):                      # (a shared slot: the format of the one it shares)
        if isinstance(r[5], tuple):
            src = next((q for q in rows if q[:2] == (r[5][1], r[1]) and not isinstance(q[5], tuple)), None)
            if src is None:
                raise SystemExit(f"banks.txt: bank {r[0]} slot {r[1]} shares bank {r[5][1]}'s, which is not there")
            if (r[3], r[4]) != (src[3], src[4]):       # (beta26: GOLPE kept bank 1's old KEYS rate after it changed:
                raise SystemExit(f"banks.txt: bank {r[0]} slot {r[1]} shares bank {src[0]}'s but its rate/root "
                                 f"{r[3]} {r[4]} are not that slot's {src[3]} {src[4]}")   # the piano twice as fast)
            rows[i] = r[:5] + (src[5], r[6])
    nb = max(r[0] for r in rows)
    if len(rows) != 16 * nb or any(r[:2] != (i // 16 + 1, i % 16 + 1) for i, r in enumerate(rows)):
        raise SystemExit("banks.txt: every bank needs its 16 slots")
    return [names.get(b, f"BANK {b}")[:6] for b in range(1, nb + 1)], rows


SCALE = float(__import__("os").environ.get("EAR_SMP_SCALE", "1"))   # (a lighter image: the lengths scaled)


def main(path):
    import hashlib
    h = hashlib.sha256(Path(__file__).read_bytes() + str(SCALE).encode())
    assets_dir = Path(__file__).resolve().parent.parent / "assets" / "ear"
    for f in sorted(assets_dir.rglob("*")) if assets_dir.exists() else []:
        if f.is_file():
            h.update(str(f.relative_to(assets_dir)).encode() + f.read_bytes())
    stamp = Path(str(path) + ".stamp")
    if Path(path).exists() and stamp.exists() and stamp.read_text() == h.hexdigest():
        print("ear samples: unchanged")
        return
    assets = Path(__file__).resolve().parent.parent / "assets" / "ear"
    data = bytearray()
    rows = []
    bnames, banks = read_banks(assets)
    if banks:                                         # (the banks from the assets: no synthesis)
        todo = [(nm, None, sh, None, root, fmt, wav) for _, _, nm, sh, root, fmt, wav in banks]
    else:
        bnames = ["SYNTH"]
        todo = [(nm, fn, sh, sec, root, 1 if nm in ULAW else 0, assets / f"{i + 1:02d}.wav")
                for i, (nm, fn, sh, sec, root) in enumerate(SLOTS)]
    seen = {}                                         # (a wav already encoded: its slot's data again)
    for nm, fn, sh, sec, root, fmt, wav in todo:
        if wav in seen:
            o = seen[wav]
            rows.append((o[0], o[1], sh, root, nm, o[5], fmt))
            continue
        fs = FS >> sh
        n = MAX_FR if sec is None else min(MAX_FR, max(BLK, int(sec * fs * SCALE)))
        x = read_wav(wav, fs, n) if wav.exists() else fn(fs, n)
        peak = max(1e-9, max(abs(v) for v in x))
        g = 0.89 / peak                               # (-1 dB: every slot at one level)
        if "LOOP" not in nm and "BREAK" not in nm and "BEAT" not in nm and "AMEN" not in nm:   # (beta66) the tail under -48 dB of the peak cut (64 frames of it
            e = len(x)                                # kept, the fade's): ~5.6 KB of flash, nothing heard
            while e > BLK and abs(x[e - 1]) < peak * 0.0056:   # (beta109: -45 dB, room for the fine tune)
                e -= 1
            x = x[:min(len(x), e + 64)]
        n = (len(x) + BLK - 1) // BLK * BLK
        q = [max(-32767, min(32767, int(round(v * g * 32767)))) for v in x] + [0] * (n - len(x))
        fade = min(64, n)                             # (the last frames to 0: no click at the end)
        for k in range(fade):
            q[n - 1 - k] = q[n - 1 - k] * k // fade
        enc = bytes(ulaw_enc(v) for v in q) if fmt else adp_encode(q)
        dec = [ulaw_dec(u) for u in enc] if fmt else adp_decode(enc)
        err = math.sqrt(sum((a - b) ** 2 for a, b in zip(q, dec)) / n) / 32767
        rows.append((len(data), n, sh, root, nm, err, fmt))
        if fn is None:
            seen[wav] = rows[-1]
        data += enc
    L = ["/* generated by tools/gen_ear_samples.py: JIANT EAR's factory samples (smp.c) */", "#pragma once",
         "#include <stdint.h>", f"#define EAR_NFACT {len(rows)}u", f"#define EAR_NBANK {len(bnames)}u",
         f"#define EAR_SMP_BYTES {len(data)}u",
         "static const uint8_t EAR_SMP[EAR_SMP_BYTES] __attribute__((aligned(4), section(\".rodata.zear\"))) = {"]
    for i in range(0, len(data), 24):
        L.append("    " + ",".join(str(b) for b in data[i:i + 24]) + ",")
    L.append("};")
    L.append("static const struct { uint32_t off; uint16_t fr; uint8_t sh, root, fmt; char nm[7]; } EAR_FACT[EAR_NFACT] = {")
    for off, n, sh, root, nm, _, fmt in rows:
        L.append(f'    {{{off}u, {n}u, {sh}u, {root}u, {fmt}u, "{nm}"}},')
    L.append("};")
    L.append("static const char *const EAR_BANK_NM[EAR_NBANK + 1u] = {" + ", ".join(f'"{b}"' for b in bnames) + ", 0};")
    L.append("static const int16_t EAR_ULAW[256] = {")   # (smp.c: the mu-law byte -> the frame)
    for i in range(0, 256, 16):
        L.append("    " + ",".join(str(ulaw_dec(u)) for u in range(i, i + 16)) + ",")
    L.append("};")
    Path(path).write_text("\n".join(L) + "\n")
    worst = max(r[5] for r in rows)
    nu = sum(r[6] for r in rows)
    print(f"ear samples: {len(bnames)} bank(s) {' '.join(bnames)}, {len(rows)} slots ({nu} mu-law, {len(rows) - nu} ADPCM), {len(data)} B of flash, "
          f"worst error {20 * math.log10(worst):.1f} dBFS")
    stamp.write_text(h.hexdigest())


if __name__ == "__main__":
    main(sys.argv[1])
