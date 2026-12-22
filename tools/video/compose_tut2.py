# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
# (V10.9.60) the tutorial film (EN / ES), in the EAR tutorial's way: words on screen, a numbered step at a time (the big
# number, the title, what to press in mono), the FM-1's screen at 3x, the panel under it with what is held lit (the
# buttons, the keys, a knob turned), a coloured band for each chapter; JIANT Studio's own pages where they are the step.
# Reads tools/video/capture_tut2.c's directory (screen.rgb, frames.txt, audio.wav, timeline.txt) and the Studio shots.
#   python3 tools/video/compose_tut2.py build/tut2 es OUT.mp4 [frame,frame,...  -> previews]
import subprocess, sys, wave
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

D = Path(sys.argv[1]); LANG = sys.argv[2]; OUT = sys.argv[3]
PREVIEW = [int(x) for x in sys.argv[4].split(',')] if len(sys.argv) > 4 else None
W, H, FPS = 1920, 1080, 30
SHOTS = Path('/tmp/tut')
IF = '/usr/share/fonts/opentype/inter/Inter-%s.otf'
MONO = str(Path(__file__).resolve().parents[2] / 'assets/fonts/IBMPlexMono-SemiBold.ttf')
def F(w, s): return ImageFont.truetype(IF % w, s)
def M(s): return ImageFont.truetype(MONO, s)
BONE, DIM, LINE = (244, 241, 234), (120, 116, 124), (46, 42, 54)
YEL, CYA, VIO, RED, ORA, GRN, PNK = (255, 214, 10), (0, 210, 255), (150, 110, 255), (240, 50, 60), (255, 128, 0), (40, 220, 120), (255, 90, 200)

# ---- the timeline
st, keys = [0.0], []
for l in (D / 'timeline.txt').read_text().split('\n'):
    if l.strip():
        k, d = l.split(); keys.append(k); st.append(st[-1] + float(d))
S = {k: st[i] for i, k in enumerate(keys)}
END = st[-1]; N = int(END * FPS)
def sc_end(k): return st[keys.index(k) + 1]

# ---- the words: (key, seconds into it, number, title, words); a band: (key, seconds, text, colour, length)
T = {
 'en': dict(
  intro=('HOW TO', 'JIANT FM', 'Your own wavetables, a funk from scratch\nwith ARRANGE, and what is new. Step by step.'),
  steps=[
   ('wt_pick', 0.0, '1', 'PICK A\nSOUND', 'JIANT Studio > SOUNDS > WAVETABLES.\nDrop a WAV: a voice, a held note.'),
   ('wt_frames', 0.0, '2', 'HEAR IT', 'Studio finds the cycle that repeats\nand lays out 8 frames.'),
   ('wt_send', 0.0, '3', 'SEND IT\nTO U1', 'FM-1 on USB. Pick a slot U1-U6,\nname it, Send to U1.'),
   ('wt_fm', 0.0, '4', 'PLAY IT\nON WAVE', 'Engine WAVE > EDIT: A = U1.\nKNOB 2 (POS) sweeps the frames.'),
   ('funk_a', 1.8, '1', 'DRUMS +\nBASS', 'Part A: a swung beat, a slap bass in E.\nHold SAVE, tap F3: SAVED A.'),
   ('funk_b', 0.0, '2', 'ADD THE\nKEYS', 'Unmute the electric piano.\nSAVE + G3: part B.'),
   ('funk_c', 0.0, '3', 'HORNS IN', 'Everything playing.\nSAVE + A3: part C.'),
   ('funk_c', 5.2, '4', 'THE BREAK', 'Drums and horns alone.\nSAVE + B3: part D.'),
   ('funk_song', 0.0, '5', 'WRITE THE\nSONG', 'Hold REC, tap the parts:\nA B C C D C. Each tap, one pass.'),
   ('funk_arr', 0.0, '6', 'PLAY THE\nSONG', 'SAVE + KNOB 3: PLAY = SONG.\nARRANGE shows every bar, the strip\nthe whole song. PRESETS: next section.'),
   ('demo_mutant', 1.8, '+', 'MUTANT\nWITH BODY', 'V10.9.59-60: no metallic aliasing,\nwarm low mids. DRIVE past 64:\nthe lo-fi grit comes in.'),
   ('demo_drumx', 0.0, '+', 'DRUM-X\nREF KICKS', 'V10.9.54: a sub under the kick,\nNOISE is its click. Snares and percs\nsend to a short reverb.'),
   ('demo_acid', 0.0, '+', 'ANALOG\nACID', 'A TB-303 style voice: ENV MOD,\nDECAY, accents (velocity 100+)\nand slides.'),
   ('demo_comb', 0.0, '+', 'COMB ON\nWAVE', 'V10.9.56: the COMB filter on WAVE\ntoo, and RES keeps the level up.'),
  ],
  bands=[('wt_pick', 0.0, 'WAVETABLES', YEL, 1.8), ('funk_a', 0.0, 'FUNK', ORA, 1.8), ('demo_mutant', 0.0, 'NEW', VIO, 1.8)],
  outro=['JIANT FM V10.9.60', 'free and open source for the M-VAVE FM-1', 'juanjiant-bit.github.io/JIANT',
         'installer · emulator · manuals · wavetables', 'JIANT on Spotify · jiantsound.gumroad.com', 'support: cafecito.app/juanjiant'],
  playing='NOW PLAYING'),
 'es': dict(
  intro=('CÓMO USAR', 'JIANT FM', 'Tus wavetables, un funk de cero con ARRANGE,\ny lo nuevo. Paso a paso.'),
  steps=[
   ('wt_pick', 0.0, '1', 'ELEGÍ UN\nSONIDO', 'JIANT Studio > SONIDOS > WAVETABLES.\nSoltá un WAV: una voz, una nota larga.'),
   ('wt_frames', 0.0, '2', 'ESCUCHALA', 'Studio busca el ciclo que se repite\ny arma 8 cuadros.'),
   ('wt_send', 0.0, '3', 'MANDALA\nA U1', 'El FM-1 por USB. Elegí un lugar U1-U6,\nponele nombre, Mandar a U1.'),
   ('wt_fm', 0.0, '4', 'TOCALA\nEN WAVE', 'Motor WAVE > EDIT: A = U1.\nKNOB 2 (POS) recorre los cuadros.'),
   ('funk_a', 1.8, '1', 'BATERÍA +\nBAJO', 'Parte A: un beat con swing, un slap en Mi.\nMantené SAVE, tocá F3: SAVED A.'),
   ('funk_b', 0.0, '2', 'SUMÁ EL\nPIANO', 'Prendé el piano eléctrico.\nSAVE + G3: parte B.'),
   ('funk_c', 0.0, '3', 'ENTRAN\nLOS VIENTOS', 'Todo sonando.\nSAVE + A3: parte C.'),
   ('funk_c', 5.2, '4', 'EL BREAK', 'Batería y vientos solos.\nSAVE + B3: parte D.'),
   ('funk_song', 0.0, '5', 'ESCRIBÍ LA\nCANCIÓN', 'Mantené REC y tocá las partes:\nA B C C D C. Cada toque, una pasada.'),
   ('funk_arr', 0.0, '6', 'TOCÁ LA\nCANCIÓN', 'SAVE + KNOB 3: PLAY = SONG.\nARRANGE muestra cada compás, la tira\nla canción entera. PRESETS: otra sección.'),
   ('demo_mutant', 1.8, '+', 'MUTANT\nCON CUERPO', 'V10.9.59-60: sin aliasing metálico,\nmedios graves con cuerpo. DRIVE\npasando 64: entra la suciedad lo-fi.'),
   ('demo_drumx', 0.0, '+', 'KICKS REF\nDE DRUM-X', 'V10.9.54: un sub debajo del bombo,\nNOISE es el click. Snares y percus\nmandan a una reverb corta.'),
   ('demo_acid', 0.0, '+', 'ANALOG\nACID', 'Una voz estilo TB-303: ENV MOD,\nDECAY, acentos (velocidad 100+)\ny ligados.'),
   ('demo_comb', 0.0, '+', 'COMB EN\nWAVE', 'V10.9.56: el filtro COMB también en\nWAVE, y RES ya no baja el volumen.'),
  ],
  bands=[('wt_pick', 0.0, 'WAVETABLES', YEL, 1.8), ('funk_a', 0.0, 'FUNK', ORA, 1.8), ('demo_mutant', 0.0, 'LO NUEVO', VIO, 1.8)],
  outro=['JIANT FM V10.9.60', 'libre y gratis para el M-VAVE FM-1', 'juanjiant-bit.github.io/JIANT',
         'instalador · emulador · manuales · wavetables', 'JIANT en Spotify · jiantsound.gumroad.com', 'aportes: cafecito.app/juanjiant'],
  playing='SONANDO'),
}[LANG]
GENRE = {'wt_fm': 'WAVE · U1 · TALKER', 'funk_a': 'FUNK · 100 BPM', 'demo_mutant': 'MUTANT · D&B 176 BPM', 'demo_drumx': 'DRUM-X · D&B 176 BPM', 'demo_acid': 'ACID · MINIMAL TECHNO', 'demo_comb': 'WAVE · SAW PAD · COMB'}
GENRE_T = sorted((S[k], v) for k, v in GENRE.items())
STEPS = sorted(((S[k] + u, n, ti, wd) for k, u, n, ti, wd in T['steps']), key=lambda x: x[0])
BANDS = [(S[k] + u, tx, c, ln) for k, u, tx, c, ln in T['bands']]
SECTION = [(S['wt_pick'], YEL), (S['funk_a'], ORA), (S['demo_mutant'], VIO), (S['outro'], GRN)]
def section_col(t):
    c = YEL
    for t0, cc in SECTION:
        if t >= t0: c = cc
    return c
# Studio's pages: (start, end, image)
SH = [(S['wt_pick'], S['wt_pick'] + 4.0, f's0_{LANG}.png'), (S['wt_pick'] + 4.0, sc_end('wt_pick'), f's1_{LANG}.png'),
      (S['wt_frames'], sc_end('wt_frames'), f's2_{LANG}.png'), (S['wt_send'], S['wt_send'] + 3.4, f's3_{LANG}.png'),
      (S['wt_send'] + 3.4, sc_end('wt_send'), f's4_{LANG}.png')]
SHIMG = {}
for a_, b_, f in SH:
    im = Image.open(SHOTS / f).convert('RGB')
    k = min(1040 / im.width, 900 / im.height); SHIMG[f] = im.resize((int(im.width * k), int(im.height * k)), Image.LANCZOS)

def ease(x): x = min(max(x, 0.0), 1.0); return 1 - (1 - x) ** 3

# ---- the panel: knobs, buttons, keys (lit as frames.txt says)
PX, PY, PW, PH = 60, 812, 1800, 236
KN = [('MASTER', None), ('SELECT', 0), ('PRESETS', 2), ('ALGORITHM', 1), ('KNOB 1', 3), ('KNOB 2', 4), ('KNOB 3', 5), ('KNOB 4', 6)]
BT = [[('OCT-', 12), ('FX', 0), ('SCL', 1), ('ENV', 2), ('LFO', 3), ('EDIT', 4), ('GLO', 5)],
      [('OCT+', 13), ('HOME', 6), ('SAVE', 7), ('ARP', 8), ('SEQ', 9), ('PLAY', 10), ('REC', 11)]]
NAMES = ['F', 'F#', 'G', 'G#', 'A', 'A#', 'B', 'C', 'C#', 'D', 'D#', 'E']
KEYS = []                                          # (bit, is_black, box)
wx = 0
for k in range(27):
    nm = NAMES[k % 12]; blk = '#' in nm
    if blk: KEYS.append((k, 1, None))
    else: KEYS.append((k, 0, wx)); wx += 1
def panel_boxes():
    kb = {}
    x0 = PX + 24
    for i, (nm, e) in enumerate(KN):
        cx = x0 + (i % 4) * 92 + 36; cy = PY + 66 + (i // 4) * 104
        kb[('k', i)] = (cx, cy, nm, e)
    bx0 = PX + 430
    for r, row in enumerate(BT):
        for j, (nm, b) in enumerate(row):
            kb[('b', b)] = (bx0 + j * 104, PY + 30 + r * 100, 92, 74, nm)
    kx0, kw = PX + 1180, 36
    whites = [k for k in KEYS if not k[1]]
    for k, blk, w in KEYS:
        if not blk: kb[('n', k)] = (kx0 + w * kw, PY + 118, kw - 6, 100)
    for k, blk, w in KEYS:
        if blk:
            prev = [x for x in KEYS if x[0] < k and not x[1]][-1][2]
            kb[('n', k)] = (kx0 + prev * kw + kw // 2 + 2, PY + 14, kw - 10, 92)
    return kb
PB = panel_boxes()
def draw_panel(img, bm, nm, em_hot):
    d = ImageDraw.Draw(img)
    d.rounded_rectangle((PX, PY, PX + PW, PY + PH), 22, fill=(12, 11, 16), outline=LINE, width=2)
    for key, v in PB.items():
        if key[0] == 'k':
            cx, cy, n, e = v; hot = e is not None and em_hot.get(e, 0) > 0
            d.text((cx, cy - 46), n, font=M(15), fill=YEL if hot else DIM, anchor='mm')
            d.ellipse((cx - 26, cy - 26, cx + 26, cy + 26), fill=(30, 28, 36), outline=YEL if hot else (70, 66, 80), width=5 if hot else 2)
            d.line((cx, cy, cx + 12, cy - 16), fill=BONE, width=3)
        elif key[0] == 'b':
            x, y, w, h, n = v; hot = (bm >> key[1]) & 1
            col = RED if n == 'REC' else YEL
            d.rounded_rectangle((x, y, x + w, y + h), 14, fill=col if hot else (40, 38, 48), outline=col if hot else (70, 66, 80), width=2)
            d.text((x + w / 2, y + h / 2), n, font=F('Bold', 22), fill=(10, 10, 10) if hot else (RED if n == 'REC' else BONE), anchor='mm')
        else:
            x, y, w, h = v; hot = (nm >> key[1]) & 1
            blk = KEYS[key[1]][1]
            d.rounded_rectangle((x, y, x + w, y + h), 10, fill=YEL if hot else ((26, 24, 32) if blk else (52, 50, 62)), outline=(90, 86, 100), width=2)
    # the key names under F3..B3 (the parts) and C4 D4
    for k, lab in ((0, 'F3'), (2, 'G3'), (4, 'A3'), (6, 'B3'), (7, 'C4'), (9, 'D4')):
        x, y, w, h = PB[('n', k)]
        d.text((x + w / 2, y + h - 16), lab, font=M(13), fill=(10, 10, 10) if (nm >> k) & 1 else DIM, anchor='mm')

# ---- the footage
scr = np.memmap(D / 'screen.rgb', dtype=np.uint8, mode='r').reshape(-1, 240, 240, 3)
FR = []
for l in (D / 'frames.txt').read_text().split('\n'):
    if l.strip():
        p = l.split(); FR.append((int(p[1]), int(p[2]), int(p[3])))
def frame_at(f): return scr[min(max(f, 0), len(scr) - 1)]
# a knob turned: lit for 0.5 s; KNOB 2 lit through the WAVE scene (POS turning)
HOT = [dict() for _ in range(len(FR))]
for i, (_, _, em) in enumerate(FR):
    for e in range(7):
        if (em >> e) & 1:
            for j in range(i, min(i + 15, len(FR))): HOT[j][e] = 1
for i in range(int(S['wt_fm'] * FPS), min(int(sc_end('wt_fm') * FPS), len(FR))): HOT[i][4] = 1
def lit(k, u0, u1, es):                             # (a parameter moved by the film, its knob lit)
    for i in range(int((S[k] + u0) * FPS), min(int(min(S[k] + u1, sc_end(k)) * FPS), len(FR))):
        for e in es: HOT[i][e] = 1
lit('demo_mutant', 6.5, 10.0, [5]); lit('demo_acid', 0.3, 11, [5, 6]); lit('demo_comb', 0.3, 11, [4, 5])

def text_block(d, x, y, s, f, fill, gap=1.15):
    for ln in s.split('\n'):
        d.text((x, y), ln, font=f, fill=fill); y += int(f.size * gap)
    return y
BG = Image.new('RGB', (W, H), (0, 0, 0))
bd = ImageDraw.Draw(BG)
for x in range(0, W, 24):
    for y in range(0, H, 24): bd.point((x, y), fill=(28, 26, 34))
def pixel_word(txt, col, h=300):                    # a word in fat pixels on a colour band (the chapter's card)
    f = F('Black', 150); tw = int(f.getlength(txt))
    small = Image.new('L', (tw + 40, 190), 0); ImageDraw.Draw(small).text((20, 10), txt, font=f, fill=255)
    small = small.resize((max(1, small.width // 6), max(1, small.height // 6)), Image.BILINEAR).point(lambda v: 255 if v > 110 else 0)
    big = small.resize((small.width * 6, small.height * 6), Image.NEAREST)
    return big
BANDW = {tx: pixel_word(tx, c) for _, tx, c, _ in BANDS}

ff = None if PREVIEW else subprocess.Popen(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', f'{W}x{H}',
     '-r', str(FPS), '-i', '-', '-i', str(D / 'audio.wav'), '-af', f'afade=t=in:d=0.3,afade=t=out:st={END - 2.0:.2f}:d=2.0',
     '-c:v', 'libx264', '-preset', 'veryfast', '-crf', '20', '-pix_fmt', 'yuv420p', '-c:a', 'aac', '-b:a', '256k',
     '-movflags', '+faststart', '-shortest', OUT], stdin=subprocess.PIPE)
for f in (PREVIEW or range(N)):
    t = f / FPS
    img = BG.copy(); d = ImageDraw.Draw(img)
    col = section_col(t)
    bm, nm, _ = FR[min(f, len(FR) - 1)]
    shot = next((s_ for s_ in SH if s_[0] <= t < s_[1]), None)
    if t < S['wt_pick']:                             # ---- the intro
        a = ease((t - 0.3) / 0.6)
        d.text((80, 120), T['intro'][0], font=F('Black', 70), fill=YEL)
        d.text((76, 200), T['intro'][1], font=F('Black', 190), fill=BONE)
        text_block(d, 84, 440, T['intro'][2], M(36), BONE)
        sc = Image.fromarray(np.ascontiguousarray(frame_at(f))).resize((720, 720), Image.NEAREST)
        img.paste(sc, (1140, 60))
        d.rectangle((0, H - 10, int(W * a), H), fill=YEL)
    elif t >= S['outro']:                            # ---- the outro
        o = T['outro']
        d.text((80, 140), o[0], font=F('Black', 96), fill=BONE)
        d.text((84, 300), o[1], font=M(36), fill=GRN)
        y = 420
        for j, ln in enumerate(o[2:]):
            d.text((84, y), ln, font=F('Bold', 46) if j == 0 else M(34), fill=YEL if j == 0 else BONE); y += 76
        sc = Image.fromarray(np.ascontiguousarray(frame_at(f))).resize((600, 600), Image.NEAREST)
        img.paste(sc, (1260, 240))
    else:
        # ---- the step on now: the number, the title, the words
        cur = None
        for s_ in STEPS:
            if s_[0] <= t: cur = s_
        if cur:
            u = t - cur[0]; a = ease(u / 0.35)
            nf = F('Black', 230)
            d.text((70 - 30 * (1 - a), 30), cur[1], font=nf, fill=col)
            tx = 70 + int(nf.getlength(cur[1])) + 30
            text_block(d, tx, 70, cur[2], F('Black', 92), BONE, 1.02)
            text_block(d, 80, 330, cur[3], M(34), BONE, 1.35)
        # what plays
        g = [x for x in GENRE_T if x[0] <= t]
        if g and not shot:
            d.text((84, 700), T['playing'], font=M(20), fill=DIM)
            d.text((84, 726), g[-1][1], font=F('Bold', 40), fill=col)
        if shot:                                     # ---- Studio's page, large
            im = SHIMG[shot[2]]
            u = t - shot[0]; k = 1.0 + 0.03 * min(u / 6, 1)
            imz = im.resize((int(im.width * k), int(im.height * k)), Image.BILINEAR) if k > 1.001 else im
            x = 840 + (1040 - imz.width) // 2; y = 70 + (930 - imz.height) // 2
            d.rounded_rectangle((x - 8, y - 8, x + imz.width + 8, y + imz.height + 8), 16, outline=col, width=3)
            img.paste(imz, (x, y))
            d.text((84, 980), 'JIANT STUDIO', font=M(24), fill=DIM)
        else:                                        # ---- the FM-1: its screen, its panel
            sc = Image.fromarray(np.ascontiguousarray(frame_at(f))).resize((720, 720), Image.NEAREST)
            d.rectangle((1134, 34, 1134 + 732, 34 + 732), outline=col, width=3)
            img.paste(sc, (1140, 40))
            draw_panel(img, bm, nm, HOT[min(f, len(HOT) - 1)])
        # ---- the chapter's card: a band across, the word in fat pixels
        for t0, tx, c, ln in BANDS:
            u = t - t0
            if 0 <= u < ln:
                k = ease(u / 0.25) * (1 - ease((u - ln + 0.25) / 0.25))
                bh = int(420 * k)
                if bh > 2:
                    y0 = H // 2 - bh // 2
                    d.rectangle((0, y0, W, y0 + bh), fill=c)
                    wd = BANDW[tx]
                    if k > 0.6:
                        x = (W - wd.width) // 2 - int(60 * (1 - min(u / 0.6, 1)))
                        img.paste((10, 10, 10), (x, H // 2 - wd.height // 2), wd)
        d.rectangle((0, H - 8, int(W * t / END), H), fill=col)
    out = np.asarray(img)
    if t > END - 1.0: out = (out * (1 - ease((t - END + 1.0) / 0.95))).astype(np.uint8)
    if PREVIEW: Image.fromarray(out).save(D / f'prev-{LANG}-{f:04d}.png'); continue
    ff.stdin.write(out.tobytes())
    if f % 600 == 0: print(f'{f}/{N}', flush=True)
if ff: ff.stdin.close(); ff.wait(); print(OUT)
