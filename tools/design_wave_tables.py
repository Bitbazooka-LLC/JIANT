# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""WAVE's ten factory tables (V10.9.52, the owner: "una curaduría de 10 wavetables que estén buenas y sean diferentes
entre sí", coherent, no random formulas). Each table one idea, POS 0 .. 127 one gesture through it (eight frames at FM's
grid, frame k at POS k x 127 / 7), every frame band-limited (harmonics 1 .. 32 at most: 128 points a frame, the note's
top octaves clean) and at the same loudness (RMS), drawn here from their spectra:

  SINE   the sine (one frame: POS does not move it)
  SAWSQ  saw -> square (two frames, the six between their blend: the classic analog morph)
  PWM    a pulse, 50 % -> 6 % (the hollow square narrowing to a nasal pulse)
  BRITE  a saw through a low-pass opening: two harmonics -> all 32 (a filter sweep in the table)
  ORGAN  eight drawbar registrations, flute -> full (16' 8' 4' 2 2/3' 2' 1 3/5' 1 1/3' 1')
  FM     two-operator FM 1:1, its index 0 -> 5 (sine -> bright growl)
  VOCAL  the vowels U O A E I (formants on a 110 Hz voice), POS between them
  FOLD   a sine folded harder and harder (west coast), drive 1 -> 6
  SYNC   a saw hard-synced, the slave 1 -> 5 x the master (the sync lead's sweep)
  RESO   a saw through a resonant peak sweeping harmonic 2 -> 24 (a resonant low-pass's whistle, PPG-like)

Prints the frames as tools/gen_wave_tables.c did (f k then 128 int16 a line, eight a table); then
  python3 tools/design_wave_tables.py > build/host/wave_frames.txt
  python3 tools/gen_wave_tables.py --frames build/host/wave_frames.txt"""
import math

N = 128
H = 32
NAMES = ['SINE', 'SAWSQ', 'PWM', 'BRITE', 'ORGAN', 'FM', 'VOCAL', 'FOLD', 'SYNC', 'RESO']
KEPT = [1, 8, 8, 8, 8, 8, 8, 8, 8, 8]


def synth(amp, ph=None):                         # harmonics 1..H (amp[h-1]), sine phase unless ph
    x = [0.0] * N
    for h, a in enumerate(amp, 1):
        if h > H or not a:
            continue
        p = ph[h - 1] if ph else 0.0
        for i in range(N):
            x[i] += a * math.sin(2 * math.pi * h * i / N + p)
    return x


def bl(x):                                       # band-limit a drawn frame to H harmonics (a DFT)
    a = []
    ph = []
    for h in range(1, H + 1):
        re = sum(x[i] * math.cos(2 * math.pi * h * i / N) for i in range(N)) * 2 / N
        im = sum(x[i] * math.sin(2 * math.pi * h * i / N) for i in range(N)) * 2 / N
        a.append(math.hypot(re, im))
        ph.append(math.atan2(re, im))
    return synth(a, ph)


def saw(h):
    return 1.0 / h


def square(h):
    return 1.0 / h if h % 2 else 0.0


def table(f):
    if f == 0:
        return [synth([1])]
    if f == 1:                                   # saw at POS 0, square at 127
        return [synth([saw(h) for h in range(1, H + 1)]), synth([square(h) for h in range(1, H + 1)])]
    fr = []
    for k in range(8):
        t = k / 7.0
        if f == 2:                               # pulse width 0.5 -> 0.06
            w = 0.5 - 0.44 * t
            fr.append(synth([math.sin(math.pi * h * w) / h for h in range(1, H + 1)], [math.pi / 2] * H))
        elif f == 3:                             # saw, the cutoff 2 -> 32 harmonics (exponential), a gentle slope
            c = 2.0 * (16.0 ** t)
            fr.append(synth([saw(h) / (1.0 + (h / c) ** 4) ** 0.5 for h in range(1, H + 1)]))
        elif f == 4:                             # drawbars: harmonics 0.5(16') 1 2 3 4 5 6 8 -> 1 2 3 4 6 8 (16' as 1)
            REG = [[8, 0, 0, 0, 0, 0, 0, 0], [8, 8, 0, 0, 0, 0, 0, 0], [8, 6, 8, 0, 0, 0, 0, 0], [8, 8, 8, 6, 0, 0, 0, 0],
                   [8, 8, 8, 8, 5, 0, 0, 0], [8, 8, 8, 8, 8, 6, 4, 0], [8, 8, 8, 8, 8, 8, 8, 6], [8, 8, 8, 8, 8, 8, 8, 8]]
            HB = [1, 2, 3, 4, 6, 8, 10, 12]
            a = [0.0] * H
            for d, h in zip(REG[k], HB):
                a[h - 1] += 10 ** ((d - 8) * 3 / 20.0) if d else 0.0
            fr.append(synth(a))
        elif f == 5:                             # FM 1:1, index 0 .. 5
            I = 5.0 * t * t ** 0.3 if t else 0.0
            fr.append(bl([math.sin(2 * math.pi * i / N + I * math.sin(2 * math.pi * i / N)) for i in range(N)]))
        elif f == 6:                             # vowels at 110 Hz: U O A E I, POS between them
            V = [(300, 870, 2240), (570, 840, 2410), (730, 1090, 2440), (530, 1840, 2480), (270, 2290, 3010)]
            u = t * 4
            j = min(int(u), 3)
            g = u - j
            F = [V[j][n] * (1 - g) + V[j + 1][n] * g for n in range(3)]
            B = [80, 90, 120]
            G = [1.0, 0.5, 0.25]
            a = []
            for h in range(1, H + 1):
                fq = 110.0 * h
                a.append(sum(G[n] / (1.0 + ((fq - F[n]) / B[n]) ** 2) for n in range(3)) / h ** 0.3)
            fr.append(synth(a))
        elif f == 7:                             # a sine folded: drive 1 .. 6
            d = 1.0 + 5.0 * t
            fr.append(bl([math.sin(math.pi / 2 * d * math.sin(2 * math.pi * i / N)) for i in range(N)]))
        elif f == 8:                             # hard sync: a saw slave at 1 .. 5 x
            r = 1.0 + 4.0 * t
            fr.append(bl([2.0 * ((r * i / N) % 1.0) - 1.0 for i in range(N)]))
        elif f == 9:                             # a resonant peak on a saw: harmonic 2 .. 24
            c = 2.0 * (12.0 ** t)
            fr.append(synth([saw(h) * (1.0 / (1.0 + (h / c) ** 6) ** 0.5 + 5.0 / (1.0 + ((h - c) / (0.5 + c * 0.05)) ** 2))
                             for h in range(1, H + 1)]))
    return fr


def norm(x, rms):                                # to the RMS asked, its peak within int8's full scale
    r = math.sqrt(sum(v * v for v in x) / N) or 1.0
    g = rms / r
    pk = max(abs(v) for v in x) * g
    if pk > 32400:
        g *= 32400 / pk
    return [int(round(v * g)) for v in x]


def main():
    for f in range(10):
        fr = table(f)
        out = [norm(x, 22900) for x in fr]       # (the sine at full scale; the others as loud, or at full scale)
        if len(out) == 1:
            out = out * 8
        elif len(out) == 2:
            a, b = out
            out = [[round(a[i] + (b[i] - a[i]) * k / 7) for i in range(N)] for k in range(8)]
        for k in range(8):
            print(f, k, ' '.join(str(v) for v in out[k]))


if __name__ == '__main__':
    main()
