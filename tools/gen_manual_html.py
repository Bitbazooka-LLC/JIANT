#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
"""docs/MANUAL.md -> docs/guide/manual.html, docs/MANUAL.es.md -> docs/guide/manual.es.html, and every other full
manual in MANUALS (JIANT BYTE's: docs/MANUAL-BYTE.md -> docs/guide/manual-byte.html, .es too).

One self-contained page per language (images inlined, works offline once downloaded): a table of contents from the
headings (beside the text on wide screens, folded on a phone), an "essential commands" card at the top, the EN/ES
switch and a Download link. Needs `pip install markdown`.

    python3 tools/gen_manual_html.py
"""
import base64
import html
import mimetypes
import os
import re
from pathlib import Path

import markdown

ROOT = Path(__file__).resolve().parent.parent
DOCS = ROOT / "docs"
OUT = DOCS / "guide"

# The commands everyone needs, taken from the manual and docs/cheatsheet/controls.html (V10.8.21).
ESSENTIAL = {
    "en": ("Essential commands", [
        ("Navigate", [
            ("<kbd>HOME</kbd> <kbd>EDIT</kbd> <kbd>SEQ</kbd> <kbd>FX</kbd> <kbd>GLO</kbd> <kbd>ENV</kbd> <kbd>LFO</kbd> <kbd>SCL</kbd> <kbd>ARP</kbd> <kbd>SAVE</kbd>",
             "From elsewhere: the page you were last on in that section. Already inside: the first page of the next group."),
            ("<kbd>SELECT</kbd>", "Walks every page of the section, a page a detent."),
            ("<kbd>ALGORITHM</kbd>", "Picks the track (T1–T4, or T1–T6 with TRACKS 6)."),
            ("<kbd>PRESETS</kbd>", "Always presets: the track's sounds. SEQ: the patterns. On SEQ › STEP FX it picks the step."),
            ("<kbd>KNOB 1–4</kbd>", "The four cards on screen. KNOB 1 picks (step, bar, slot, row)."),
            ("<kbd>HOME</kbd> held", "The MENU."),
        ]),
        ("Play and record", [
            ("<kbd>PLAY</kbd>", "Start / stop. Held about 0.7 s: PANIC, all notes off."),
            ("<kbd>GLO</kbd> + <kbd>PLAY</kbd>", "Restart from the top."),
            ("<kbd>REC</kbd>", "Arms live recording on the selected track. Held alone and let go: UNDO (again: redo)."),
            ("<kbd>OCT−</kbd> <kbd>OCT+</kbd>", "Keyboard octave; both together: back to 0. On action pages and dialogs: back / confirm."),
            ("<kbd>GLO</kbd> + <kbd>SELECT</kbd>", "Tempo, from any page."),
        ]),
        ("Hold a button (layers and combos)", [
            ("<kbd>FX</kbd> held", "Punch-in effects on the keys."),
            ("<kbd>LFO</kbd> held", "MACRO layer: KNOB 1–4 are M1–M4."),
            ("<kbd>SCL</kbd> held", "The keys set the root."),
            ("<kbd>HOME</kbd> + <kbd>SELECT</kbd>", "The GENERATOR."),
            ("<kbd>EDIT</kbd> + <kbd>SELECT</kbd>", "The sound dice (OCT+ keeps, OCT− cancels)."),
            ("<kbd>EDIT</kbd> + <kbd>PRESETS</kbd>", "The first sound of the next / previous engine."),
            ("<kbd>GLO</kbd> + <kbd>G4</kbd>", "UNDO the last big change."),
            ("<kbd>SEQ</kbd> + <kbd>G5</kbd>", "Clear the cursor step."),
            ("<kbd>SAVE</kbd> + <kbd>C5</kbd>", "NAME: rename."),
            ("<kbd>SEQ</kbd> + <kbd>REC</kbd>", "Clear all sequences (asks first)."),
        ]),
        ("New in V10.9.26", [
            ("HOME › ARRANGE", "<kbd>KNOB 1</kbd> bar · <kbd>KNOB 2</kbd> lane · <kbd>KNOB 3</kbd> section · <kbd>KNOB 4</kbd> variation; <kbd>F3–B3</kbd> writes sections. Avoid cells pointing to empty sections (known playback issue)."),
            ("MENU › MIDI › LEARN", "Turn on LEARN, turn a sound knob, then move the controller. Up to ten CCs; LEARN CLEAR erases them."),
            ("SEQ › STEP FX", "Hold a white key: a step component plays; with <kbd>REC</kbd> it is written into the step."),
            ("SEQ › CLAY", "DRONE CLAY: a low drone and four modulators per track."),
        ]),
        ("Power-on", [
            ("<kbd>OCT−</kbd> + <kbd>OCT+</kbd> at power-on", "Hardware calibration."),
            ("<kbd>OCT−</kbd> + <kbd>OCT+</kbd> held 5 s", "Update mode (let go to cancel)."),
        ]),
    ]),
    "es": ("Comandos esenciales", [
        ("Navegar", [
            ("<kbd>HOME</kbd> <kbd>EDIT</kbd> <kbd>SEQ</kbd> <kbd>FX</kbd> <kbd>GLO</kbd> <kbd>ENV</kbd> <kbd>LFO</kbd> <kbd>SCL</kbd> <kbd>ARP</kbd> <kbd>SAVE</kbd>",
             "Desde otra sección: la última página que viste ahí. Ya adentro: la primera página del grupo siguiente."),
            ("<kbd>SELECT</kbd>", "Recorre todas las páginas de la sección, una por paso."),
            ("<kbd>ALGORITHM</kbd>", "Elige la pista (T1–T4, o T1–T6 con TRACKS 6)."),
            ("<kbd>PRESETS</kbd>", "Siempre presets: los sonidos de la pista. En SEQ: los patrones. En SEQ › STEP FX elige el paso."),
            ("<kbd>KNOB 1–4</kbd>", "Las cuatro tarjetas de la pantalla. KNOB 1 elige (paso, compás, slot, fila)."),
            ("<kbd>HOME</kbd> mantenido", "El MENU."),
        ]),
        ("Tocar y grabar", [
            ("<kbd>PLAY</kbd>", "Arranca / para. Mantenido unos 0,7 s: PANIC, corta todas las notas."),
            ("<kbd>GLO</kbd> + <kbd>PLAY</kbd>", "Vuelve al principio."),
            ("<kbd>REC</kbd>", "Arma la grabación en vivo de la pista elegida. Mantenido solo y soltado: UNDO (otra vez: rehace)."),
            ("<kbd>OCT−</kbd> <kbd>OCT+</kbd>", "Octava del teclado; las dos juntas: vuelve a 0. En páginas de acción y diálogos: atrás / confirmar."),
            ("<kbd>GLO</kbd> + <kbd>SELECT</kbd>", "El tempo, desde cualquier página."),
        ]),
        ("Mantener un botón (capas y combinaciones)", [
            ("<kbd>FX</kbd> mantenido", "Efectos punch-in en las teclas."),
            ("<kbd>LFO</kbd> mantenido", "Capa MACRO: KNOB 1–4 son M1–M4."),
            ("<kbd>SCL</kbd> mantenido", "Las teclas eligen la tónica."),
            ("<kbd>HOME</kbd> + <kbd>SELECT</kbd>", "El GENERATOR."),
            ("<kbd>EDIT</kbd> + <kbd>SELECT</kbd>", "El dado de sonido (OCT+ lo deja, OCT− lo cancela)."),
            ("<kbd>EDIT</kbd> + <kbd>PRESETS</kbd>", "El primer sonido del motor siguiente / anterior."),
            ("<kbd>GLO</kbd> + <kbd>G4</kbd>", "UNDO del último cambio grande."),
            ("<kbd>SEQ</kbd> + <kbd>G5</kbd>", "Borra el paso del cursor."),
            ("<kbd>SAVE</kbd> + <kbd>C5</kbd>", "NAME: cambiar el nombre."),
            ("<kbd>SEQ</kbd> + <kbd>REC</kbd>", "Borra todas las secuencias (pregunta antes)."),
        ]),
        ("Nuevo en V10.9.26", [
            ("HOME › ARRANGE", "<kbd>KNOB 1</kbd> compás · <kbd>KNOB 2</kbd> carril · <kbd>KNOB 3</kbd> parte · <kbd>KNOB 4</kbd> variación; <kbd>F3–B3</kbd> escribe partes. Evitá celdas que apunten a partes vacías (problema conocido de reproducción)."),
            ("MENU › MIDI › LEARN", "Activá LEARN, girá una perilla de sonido y mové el controlador. Hasta diez CC; LEARN CLEAR los borra."),
            ("SEQ › STEP FX", "Mantené una tecla blanca: suena un componente de paso; con <kbd>REC</kbd> queda grabado en el paso."),
            ("SEQ › CLAY", "DRONE CLAY: un drone grave y cuatro moduladores por pista."),
        ]),
        ("Al encender", [
            ("<kbd>OCT−</kbd> + <kbd>OCT+</kbd> al encender", "Calibración del hardware."),
            ("<kbd>OCT−</kbd> + <kbd>OCT+</kbd> mantenidos 5 s", "Modo de actualización (soltá para cancelar)."),
        ]),
    ]),
}

UI = {
    "en": {"title": "JIANT FM — User Manual", "toc": "Contents", "dl": "Download", "other": ("Español", "manual.es.html"),
           "new": ("What's new in V10.9.26", "manual.html#new-in-v10926-since-v10925"), "self": "manual.html"},
    "es": {"title": "JIANT FM — Manual de uso", "toc": "Índice", "dl": "Descargar", "other": ("English", "manual.html"),
           "new": ("Lo nuevo en V10.9.26", "manual.es.html#lo-nuevo-en-v10926-desde-v10925"), "self": "manual.es.html"},
}

# JIANT BYTE's essential commands, from docs/MANUAL-BYTE.md (v1.9.1: the panel's tables and combinations)
ESSENTIAL_BYTE = {
    "en": ("Essential commands", [
        ("Navigate", [
            ("<kbd>HOME</kbd> <kbd>EDIT</kbd> <kbd>SEQ</kbd> <kbd>FX</kbd> <kbd>GLO</kbd> <kbd>ENV</kbd> <kbd>LFO</kbd> <kbd>SCL</kbd> <kbd>ARP</kbd> <kbd>SAVE</kbd>",
             "From elsewhere: the page you were last on in that section. Already inside: the first page of the next group."),
            ("<kbd>SELECT</kbd>", "Walks every page of the section, a page a detent."),
            ("<kbd>ALGORITHM</kbd>", "Picks the track (T1–T4, or T1–T6 with TRACKS 6)."),
            ("<kbd>PRESETS</kbd>", "Always sounds, by a list: OCT+ loads, OCT− closes. <kbd>EDIT</kbd> + <kbd>PRESETS</kbd>: the next engine."),
            ("<kbd>HOME</kbd> held", "The MENU."),
        ]),
        ("Play and record", [
            ("<kbd>PLAY</kbd>", "Start / stop. Held about 0.7 s: PANIC."),
            ("<kbd>REC</kbd>", "Arms recording on the selected track. Held alone and let go: UNDO."),
            ("<kbd>GLO</kbd> + <kbd>SELECT</kbd>", "Tempo, from any page."),
            ("<kbd>GLO</kbd> + <kbd>G4</kbd>", "UNDO the last big change (again: redo)."),
        ]),
        ("Make music", [
            ("<kbd>OCT+</kbd> held (HOME)", "IDEAS: a loop at random on every unmuted track; <kbd>OCT−</kbd> held goes back to the one before."),
            ("<kbd>EDIT</kbd> <kbd>SEQ</kbd> <kbd>LFO</kbd> <kbd>FX</kbd> + <kbd>SELECT</kbd>", "The dice: sound, sequence, LFO, effects (OCT+ keeps, OCT− cancels)."),
            ("<kbd>SEQ</kbd> held", "SEQ EDIT: the selection and an action on it."),
            ("<kbd>FX</kbd> held", "Punch-in effects on the keys."),
            ("<kbd>LFO</kbd> held", "MACRO layer: KNOB 1–4 are M1–M4."),
        ]),
        ("Save", [
            ("<kbd>SAVE</kbd> › PART SLOTS", "KNOB 1 the part, KNOB 4 SAVE, <kbd>OCT+</kbd> (stopped)."),
            ("<kbd>SAVE</kbd> + <kbd>C4</kbd>–<kbd>F4</kbd>", "Store the music into part A–D, while playing (to the flash when you stop)."),
            ("<kbd>SAVE</kbd> + <kbd>D5</kbd>", "LOOP / SONG: PLAY plays the arrangement."),
        ]),
        ("Power-on", [
            ("<kbd>OCT−</kbd> + <kbd>OCT+</kbd> at power-on", "Hardware calibration."),
            ("<kbd>OCT−</kbd> + <kbd>OCT+</kbd> held 5 s", "Update mode (let go to cancel)."),
        ]),
    ]),
    "es": ("Comandos esenciales", [
        ("Navegar", [
            ("<kbd>HOME</kbd> <kbd>EDIT</kbd> <kbd>SEQ</kbd> <kbd>FX</kbd> <kbd>GLO</kbd> <kbd>ENV</kbd> <kbd>LFO</kbd> <kbd>SCL</kbd> <kbd>ARP</kbd> <kbd>SAVE</kbd>",
             "Desde otra sección: la última página que viste ahí. Ya adentro: la primera página del grupo siguiente."),
            ("<kbd>SELECT</kbd>", "Recorre todas las páginas de la sección, una por paso."),
            ("<kbd>ALGORITHM</kbd>", "Elige la pista (T1–T4, o T1–T6 con TRACKS 6)."),
            ("<kbd>PRESETS</kbd>", "Siempre sonidos, con una lista: OCT+ carga, OCT− cierra. <kbd>EDIT</kbd> + <kbd>PRESETS</kbd>: el motor siguiente."),
            ("<kbd>HOME</kbd> mantenido", "El MENU."),
        ]),
        ("Tocar y grabar", [
            ("<kbd>PLAY</kbd>", "Arranca / para. Mantenido unos 0,7 s: PANIC."),
            ("<kbd>REC</kbd>", "Arma la grabación en la pista elegida. Mantenido solo y soltado: UNDO."),
            ("<kbd>GLO</kbd> + <kbd>SELECT</kbd>", "El tempo, desde cualquier página."),
            ("<kbd>GLO</kbd> + <kbd>G4</kbd>", "UNDO del último cambio grande (otra vez: rehace)."),
        ]),
        ("Hacer música", [
            ("<kbd>OCT+</kbd> mantenido (HOME)", "IDEAS: un loop al azar en cada pista sin mutear; <kbd>OCT−</kbd> mantenido vuelve a la anterior."),
            ("<kbd>EDIT</kbd> <kbd>SEQ</kbd> <kbd>LFO</kbd> <kbd>FX</kbd> + <kbd>SELECT</kbd>", "Los dados: sonido, secuencia, LFO, efectos (OCT+ lo deja, OCT− lo cancela)."),
            ("<kbd>SEQ</kbd> mantenido", "SEQ EDIT: la selección y una acción sobre ella."),
            ("<kbd>FX</kbd> mantenido", "Efectos punch-in en las teclas."),
            ("<kbd>LFO</kbd> mantenido", "Capa MACRO: KNOB 1–4 son M1–M4."),
        ]),
        ("Guardar", [
            ("<kbd>SAVE</kbd> › PART SLOTS", "KNOB 1 la parte, KNOB 4 SAVE, <kbd>OCT+</kbd> (parado)."),
            ("<kbd>SAVE</kbd> + <kbd>C4</kbd>–<kbd>F4</kbd>", "Guarda la música en la parte A–D, sonando (a la flash cuando parás)."),
            ("<kbd>SAVE</kbd> + <kbd>D5</kbd>", "LOOP / SONG: PLAY toca el arreglo."),
        ]),
        ("Al encender", [
            ("<kbd>OCT−</kbd> + <kbd>OCT+</kbd> al encender", "Calibración del hardware."),
            ("<kbd>OCT−</kbd> + <kbd>OCT+</kbd> mantenidos 5 s", "Modo de actualización (soltá para cancelar)."),
        ]),
    ]),
}

BYTE_SITE = "https://juanjiant-bit.github.io/JIANT-BYTE/"
# each firmware's full manual: its texts per language (the hero, the buttons); "ess" (the essentials), "new" and "inter"
# (buttons) are optional
FW = {
    "fm": dict(brand="FM", ess=ESSENTIAL, ui=UI, title='JIANT <span class="fm">FM</span>', inter="https://juanjiant-bit.github.io/JIANT/manual/",
               eyebrow={"en": "User manual · M-VAVE FM-1", "es": "Manual de uso · M-VAVE FM-1"},
               lead={"en": "All of JIANT FM on one page: every button, knob and message named as the device shows it. If you read one chapter, read <a href=\"#12-saving-and-loading\">Saving and loading</a>.",
                     "es": "Todo JIANT FM en una página: cada botón, perilla y mensaje con el nombre que muestra el aparato. Si leés un solo capítulo, que sea <a href=\"#12-guardar-y-cargar\">Guardar y cargar</a>."}),
    "byte": dict(brand="BYTE", ess=ESSENTIAL_BYTE, title='JIANT <span class="fm">BYTE</span>', inter=None,
                 ui={"en": {"title": "JIANT BYTE — User Manual", "toc": "Contents", "dl": "Download", "other": ("Español", "manual-byte.es.html"),
                            "new": ("Try it in the browser", BYTE_SITE + "emu/"), "self": "manual-byte.html"},
                     "es": {"title": "JIANT BYTE — Manual de uso", "toc": "Índice", "dl": "Descargar", "other": ("English", "manual-byte.html"),
                            "new": ("Probalo en el navegador", BYTE_SITE + "emu/"), "self": "manual-byte.es.html"}},
                 eyebrow={"en": "User manual · v1.9.1 · M-VAVE FM-1", "es": "Manual de uso · v1.9.1 · M-VAVE FM-1"},
                 lead={"en": "All of JIANT BYTE on one page: formulas as voices, RADIO (the radio of formulas), DRONE CLAY, every button, knob and message named as the device shows it. If you read one chapter, read <a href=\"#14-saving-and-loading\">Saving and loading</a>.",
                       "es": "Todo JIANT BYTE en una página: fórmulas como voces, RADIO (la radio de fórmulas), DRONE CLAY, cada botón, perilla y mensaje con el nombre que muestra el aparato. Si leés un solo capítulo, que sea <a href=\"#14-guardar-y-cargar\">Guardar y cargar</a>."}),
    # JIANT EAR (the sample firmware, a beta): its own manual, in the same look
    "ear": dict(brand="EAR", ess=None, title='JIANT <span class="fm">EAR</span>', inter=None,
                ui={"en": {"title": "JIANT EAR — User Manual", "toc": "Contents", "dl": "Download", "other": ("Español", "manual-ear.es.html"),
                           "new": ("JIANT FM manual", "manual.html"), "self": "manual-ear.html"},
                    "es": {"title": "JIANT EAR — Manual de uso", "toc": "Índice", "dl": "Descargar", "other": ("English", "manual-ear.html"),
                           "new": ("Manual de JIANT FM", "manual.es.html"), "self": "manual-ear.es.html"}},
                eyebrow={"en": "User manual · M-VAVE FM-1 · beta", "es": "Manual de uso · M-VAVE FM-1 · beta"},
                lead={"en": "The FM-1 as a sample box: four engines that play recorded sounds (DRUM-S, SAMPLER, GRAIN, EXT), 16 slots, "
                            "REC and CHOP on the device. Every page, knob and message named as the device shows it.",
                      "es": "El FM-1 como caja de samples: cuatro motores que tocan sonidos grabados (DRUM-S, SAMPLER, GRAIN, EXT), 16 slots, "
                            "REC y CHOP en el aparato. Cada página, perilla y mensaje con el nombre que muestra el aparato."}),
}
# the full manuals the generator makes: (firmware, language, source, page in docs/guide)
MANUALS = [
    ("fm", "en", "docs/MANUAL.md", "manual.html"),
    ("fm", "es", "docs/MANUAL.es.md", "manual.es.html"),
    ("ear", "en", "docs/MANUAL-EAR.md", "manual-ear.html"),
    ("ear", "es", "docs/MANUAL-EAR.es.md", "manual-ear.es.html"),
    ("byte", "en", "docs/MANUAL-BYTE.md", "manual-byte.html"),
    ("byte", "es", "docs/MANUAL-BYTE.es.md", "manual-byte.es.html"),
]

CSS = """
:root{--bg:#08080a;--surf:#111114;--raise:#18181c;--line:rgba(242,236,220,.22);--line2:rgba(242,236,220,.12);--fg:#f2ecdc;--mid:#d6cfbd;--dim:#a8a293;
--cob:#1f3cff;--red:#ff3d2e;--yel:#ffd21a;--pink:#ff8fd8;--grn:#17b26a;--sky:#5cc8ff;--lil:#b9a2ff;
--display:"Inter EAR","Arial Black",system-ui,sans-serif;--body:"Instrument Sans",system-ui,-apple-system,"Segoe UI",sans-serif;--mono:"IBM Plex Mono",ui-monospace,Menlo,monospace;color-scheme:dark}
*{box-sizing:border-box}
html{scroll-behavior:smooth;background:var(--bg)}
body{margin:0;background:var(--bg);color:var(--fg);font-family:var(--body);font-size:16.5px;line-height:1.65}
.balls{display:inline-flex;gap:6px;vertical-align:middle}
.balls i{display:block;width:12px;height:12px;border-radius:50%}
.balls i:nth-child(1){background:var(--yel)}.balls i:nth-child(2){background:var(--red)}.balls i:nth-child(3){background:var(--pink)}
.balls i:nth-child(4){background:var(--grn)}.balls i:nth-child(5){background:var(--sky)}.balls i:nth-child(6){background:var(--lil)}
.top{position:sticky;top:0;z-index:5;background:var(--bg);border-bottom:1px solid var(--line)}
.top .in{max-width:1240px;margin:0 auto;padding:12px max(16px,env(safe-area-inset-left,0px));display:flex;align-items:center;gap:12px 22px;flex-wrap:wrap}
.brand{display:inline-flex;align-items:center;gap:10px;font:900 19px/1 var(--display);text-transform:uppercase;letter-spacing:.01em;color:var(--fg);text-decoration:none;white-space:nowrap}
.brand b{font-weight:900;color:var(--yel)}
.brand small{font:600 10px/1 var(--mono);letter-spacing:.18em;color:var(--dim);text-transform:uppercase}
.brand .balls i{width:9px;height:9px}.brand .balls{gap:4px}
.docs{display:flex;gap:4px;flex-wrap:wrap}
.docs a{font:800 12px/1 var(--display);text-transform:uppercase;letter-spacing:.02em;color:var(--mid);text-decoration:none;padding:8px 13px;border:1.5px solid transparent;border-radius:999px}
.docs a:hover{color:var(--fg);border-color:var(--line)}
.docs a[aria-current="page"]{color:#111;background:var(--fg);border-color:var(--fg)}
.layout{max-width:1240px;margin:0 auto;padding-block:28px 72px;padding-left:max(16px,env(safe-area-inset-left,0px));padding-right:max(16px,env(safe-area-inset-right,0px));display:grid;grid-template-columns:270px minmax(0,1fr);gap:44px}
@media (max-width:900px){.layout{grid-template-columns:minmax(0,1fr);gap:16px}}
nav.toc{position:sticky;top:76px;align-self:start;max-height:calc(100vh - 96px);overflow:auto;font-size:14px;padding-right:12px}
@media (max-width:900px){nav.toc{position:static;max-height:none;padding-right:0}}
nav.toc details{border:1.5px solid var(--line);border-radius:22px;padding:12px 16px;background:var(--surf)}
nav.toc summary{cursor:pointer;font:800 13px/1.2 var(--display);letter-spacing:.04em;text-transform:uppercase;color:var(--fg)}
nav.toc summary::marker{color:var(--yel)}
nav.toc ul{list-style:none;margin:8px 0 0;padding-left:0}
nav.toc ul ul{padding-left:12px;border-left:1px solid var(--line2);margin:2px 0 6px 4px}
nav.toc a{color:var(--dim);text-decoration:none;display:block;padding:3px 0;line-height:1.35}
nav.toc a:hover,nav.toc a:focus-visible,nav.toc a.here{color:var(--fg)}
nav.toc a.here{position:relative;padding-left:14px}
nav.toc a.here::before{content:"";position:absolute;left:0;top:.62em;width:8px;height:8px;border-radius:50%;background:var(--red)}
main{min-width:0;max-width:840px}
.hero{position:relative;padding:28px 26px 24px;margin:0 0 26px;border-radius:28px;background:var(--surf);overflow:hidden}
.hero .balls{margin:0 0 16px}
.eyebrow{font:600 11px/1.4 var(--mono);letter-spacing:.2em;text-transform:uppercase;color:var(--yel);margin:0 0 10px}
.hero h1{margin:0}
.wave{display:block;width:min(320px,80%);height:22px;margin:8px 0 16px}
.hero .lead{color:var(--mid);margin:0 0 18px;max-width:64ch}
.hero img.shot{display:block;width:100%;margin:6px 0 16px;border-radius:16px}
.bar{display:flex;flex-wrap:wrap;gap:8px}
.btn{font:800 13px/1 var(--display);text-transform:uppercase;letter-spacing:.02em;text-decoration:none;color:var(--fg);border:1.5px solid var(--line);background:transparent;border-radius:999px;padding:11px 16px}
.btn.go{background:var(--red);color:#111;border-color:var(--red)}
.btn:hover,.btn:focus-visible{border-color:var(--fg);outline:none}
.btn.go:hover,.btn.go:focus-visible{background:var(--yel);border-color:var(--yel)}
h1,h2,h3,h4{font-family:var(--display);line-height:1.1;text-wrap:balance;scroll-margin-top:84px}
h1{font-size:clamp(40px,8vw,76px);font-weight:900;text-transform:uppercase;letter-spacing:-.01em}
h1 .fm{color:var(--yel)}
main>h1:first-of-type{display:none}
h2{font-size:clamp(24px,3.4vw,32px);font-weight:900;margin:64px 0 16px;padding-bottom:20px;position:relative;letter-spacing:-.005em}
h2::after{content:"";position:absolute;left:0;bottom:0;width:120px;height:12px;background:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 120 12'%3E%3Cpath d='M2 6 Q9.5 0 17 6 T32 6 T47 6 T62 6 T77 6 T92 6 T107 6 T118 6' fill='none' stroke='%23ffd21a' stroke-width='3' stroke-linecap='round'/%3E%3C/svg%3E") 0 0/120px 12px no-repeat}
h3{font-size:19px;font-weight:800;margin:36px 0 8px;color:var(--fg)}
h4{font:600 12.5px/1.3 var(--mono);margin:24px 0 6px;color:var(--sky);letter-spacing:.1em;text-transform:uppercase}
p,li{max-width:74ch}
li{margin:3px 0}
li::marker{color:var(--dim)}
strong{color:#fff;font-weight:600}
a{color:var(--sky);text-underline-offset:3px}
a:hover{color:var(--yel)}
code,kbd{font-family:var(--mono);font-size:.86em}
code{background:var(--raise);border:1px solid var(--line2);border-radius:6px;padding:1px 6px;color:var(--fg)}
kbd{display:inline-block;background:var(--fg);color:#111;border-radius:999px;padding:1px 9px;white-space:nowrap;font-weight:600;line-height:1.5}
.tw{overflow-x:auto;margin:14px 0;border:1.5px solid var(--line);border-radius:18px;background:var(--surf)}
table{border-collapse:collapse;width:100%;font-size:14.5px}
th,td{text-align:left;padding:9px 12px;border-bottom:1px solid var(--line2);vertical-align:top}
tr:last-child td{border-bottom:0}
th{font:600 11px/1.4 var(--mono);letter-spacing:.12em;text-transform:uppercase;color:var(--yel);border-bottom:1.5px solid var(--line)}
tbody tr:hover td{background:var(--raise)}
img{max-width:100%;height:auto;border-radius:12px}
pre{overflow-x:auto;background:var(--surf);border:1.5px solid var(--line);border-radius:18px;padding:14px 16px}
pre code{background:none;border:0;padding:0;color:var(--mid)}
blockquote{margin:16px 0;padding:12px 18px 12px 40px;background:var(--surf);border-radius:18px;color:var(--mid);position:relative}
blockquote::before{content:"";position:absolute;left:16px;top:20px;width:10px;height:10px;border-radius:50%;background:var(--pink)}
blockquote p{margin:4px 0}
hr{border:0;border-top:1.5px solid var(--line);margin:36px 0}
.ess{position:relative;background:var(--surf);border-radius:28px;padding:22px 24px;margin:8px 0 26px}
.ess h2{margin:0 0 6px}
.ess h3{display:flex;align-items:center;gap:10px;font:600 12px/1.3 var(--mono);margin:22px 0 10px;color:var(--fg);letter-spacing:.14em;text-transform:uppercase}
.ess h3::before{content:"";flex:none;width:12px;height:12px;border-radius:50%;background:var(--c,var(--yel))}
.ess h3:nth-of-type(6n+1){--c:var(--yel)}.ess h3:nth-of-type(6n+2){--c:var(--red)}.ess h3:nth-of-type(6n+3){--c:var(--pink)}
.ess h3:nth-of-type(6n+4){--c:var(--grn)}.ess h3:nth-of-type(6n+5){--c:var(--sky)}.ess h3:nth-of-type(6n){--c:var(--lil)}
.ess dl{display:grid;grid-template-columns:minmax(0,270px) minmax(0,1fr);gap:9px 18px;margin:0}
.ess dt{min-width:0;line-height:1.9}
.ess dd{margin:0;min-width:0;color:var(--mid)}
@media (max-width:600px){.ess{padding:18px 16px}.hero{padding:22px 18px 20px}.ess dl{grid-template-columns:minmax(0,1fr)}.ess dd{margin-bottom:8px}}
@media (max-width:640px){.top{position:static}nav.toc{top:12px}h1,h2,h3,h4{scroll-margin-top:12px}}
footer{max-width:1240px;margin:0 auto;padding:24px 16px 40px;color:var(--dim);font-size:13px;border-top:1.5px solid var(--line)}
footer .balls{display:flex;margin:0 0 12px}
footer a{color:var(--mid)}
@media print{.top,nav.toc,.bar{display:none}.layout{display:block}body{background:#fff;color:#000}}
"""

# JIANT Studio's EAR look: the fat round type (web/studio/fonts, Inter, OFL) inlined so the page stays self-contained
FONT_DIR = ROOT / "web" / "studio" / "fonts"
FONTFACE = "".join(
    f'@font-face{{font-family:"Inter EAR";font-weight:{w};font-display:swap;src:url(data:font/woff;base64,'
    f'{base64.b64encode((FONT_DIR / f).read_bytes()).decode()}) format("woff")}}\n'
    for w, f in ((900, "Inter-Black-ear.woff"), (800, "Inter-ExtraBold-ear.woff")))
BALLS = '<span class="balls" aria-hidden="true"><i></i><i></i><i></i><i></i><i></i><i></i></span>'
WAVE = ('<svg class="wave" viewBox="0 0 320 22" preserveAspectRatio="none" aria-hidden="true">'
        '<path d="M3 11 Q13 1 23 11 T43 11 T63 11 T83 11 T103 11 T123 11 T143 11 T163 11 T183 11 T203 11 T223 11 T243 11 T263 11 T283 11 T303 11 T317 11" '
        'fill="none" stroke="#ff3d2e" stroke-width="4" stroke-linecap="round"/></svg>')

# every manual (the docs nav): key, page, label, the source; the ports' docs are in English
STUDIO = "https://juanjiant-bit.github.io/JIANT/studio/"
GH = "https://github.com/juanjiant-bit/JIANT/blob/main/"
PAGES = [
    ("fm", "manual.html", "JIANT FM · FM-1"),
    ("ear", "manual-ear.html", "JIANT EAR (beta)"),
    ("byte", "manual-byte.html", "JIANT BYTE · FM-1"),
    ("smk37", "smk37.html", "SMK-37"),
    ("mpc", "mpc-sample.html", "MPC Sample"),
    ("mpclive", "mpc-live.html", "MPC Live · Force"),
    ("ports", "ports.html", "MPC plugin · ports"),
    ("plugin", "plugin.html", "VST3 · AU · LV2"),
]
# a source's .md the other pages are made from (links between them stay inside the manuals)
MD_PAGE = {"docs/MANUAL.md": "manual.html", "docs/MANUAL.es.md": "manual.es.html",
           "docs/MANUAL-EAR.md": "manual-ear.html", "docs/MANUAL-EAR.es.md": "manual-ear.es.html",
           "docs/MANUAL-BYTE.md": "manual-byte.html", "docs/MANUAL-BYTE.es.md": "manual-byte.es.html", "docs/SMK37.md": "smk37.html",
           "ports/mpc-sample/README.md": "mpc-sample.html", "ports/mpc-live/README.md": "mpc-live.html", "ports/README.md": "ports.html",
           "ports/juce-plugin/README.md": "plugin.html"}
PORT_DOCS = {
    "smk37": dict(src="docs/SMK37.md", eyebrow="Manual · M-VAVE SMK-37 Pro / Elite", shot="smk37.webp",
                  title='JIANT <span class="fm">FM</span> on the SMK-37',
                  lead="JIANT bare metal on the SMK-37's own chip (the FM-1's AC791N): 37 keys, 16 RGB pads, 8 encoders and 4 faders as its panel, the same web editor and the same sounds. In development.",
                  links=[("Installer", STUDIO + "smk37/"), ("Controls", "#the-control-mapping-rhythmers-layout"), ("Try it in the browser", "https://juanjiant-bit.github.io/JIANT/emu/devices.html#smk37"), ("JIANT Studio", STUDIO + "#ports")]),
    "mpc": dict(src="ports/mpc-sample/README.md", eyebrow="Manual · Akai MPC Sample", shot="mpc.webp",
                title='JIANT <span class="fm">FM</span> on the MPC Sample',
                lead="JIANT as the MPC Sample's whole instrument, started from the microSD card: its screen, pads, buttons and knobs as the FM-1's panel, with the SAMPLE and GRAIN engines, DRUM-X with samples and 16 sample slots. Preview: testers wanted.",
                links=[("Download", "https://github.com/juanjiant-bit/JIANT/releases/tag/ports-V10.8.92-mpc1"), ("Controls", "#the-controls-on-v10892"), ("Try it in the browser", "https://juanjiant-bit.github.io/JIANT/emu/devices.html#mpc"), ("JIANT Studio", STUDIO + "#ports")]),
    "mpclive": dict(src="ports/mpc-live/README.md", eyebrow="Manual · Akai MPC Live / One / Key / X / Force", shot="mpc-live.webp",
                    title='JIANT <span class="fm">FM</span> on the MPC Live',
                    lead="JIANT as a full-screen app on the standalone MPCs and the Force, launched from a USB stick in developer mode (MPC OS 3.10.1 or later): its screen at 2x on the touch screen, the pads, Q-Links and buttons as the FM-1's panel; EXIT gives the MPC app back. Not yet tried on hardware: testers wanted.",
                    links=[("Download", "https://github.com/juanjiant-bit/JIANT/releases/tag/ports-live-V10.8.92-live1"), ("Install", "#install"), ("Controls", "#the-controls"), ("JIANT Studio", STUDIO + "#ports")]),
    "ports": dict(src="ports/README.md", eyebrow="Manual · the ports and the MPC plugin (coming soon)", shot="mpc-plugin.webp",
                  title='JIANT <span class="fm">FM</span> beyond the FM-1',
                  lead="The same firmware from the same sources on other machines: the MPC plugin for the MPC standalones (MPC OS 3.10.1+) and desktop VST2 hosts, the MPC Sample app, the desktop plugins. A song sounds the same on every one.",
                  links=[("JIANT Studio", STUDIO + "#ports")]),
    "plugin": dict(src="ports/juce-plugin/README.md", eyebrow="Coming soon · VST3 · AU · AUv3 · LV2 · app", shot="plugin.webp",
                   title='JIANT <span class="fm">FM</span> in your DAW',
                   lead="For your DAW or the iPad (AUM, GarageBand, Logic, Cubasis…), with an editor made for a DAW: the live screen, the six tracks, each sound's presets and parameters, and a sample browser with drag and drop.",
                   links=[("JIANT Studio", STUDIO + "#ports")]),
}



def gh_slug(value, separator="-"):
    """GitHub's heading ids (the manual's links are written for GitHub): lowercase, accents and other letters kept,
    punctuation (› · , . : ( ) …) dropped, each space a hyphen."""
    value = re.sub(r"[^\w\- ]", "", value.strip().lower(), flags=re.UNICODE)
    return value.replace(" ", separator)

def topbar(current, lang="en", brand="FM"):
    cur = ' aria-current="page"'
    docs = "".join(f'<a href="{href}"{cur if k == current else ""}>{html.escape(t)}</a>' for k, href, t in PAGES)
    word = "Manuales" if lang == "es" else "Manuals"
    return (f'<header class="top"><div class="in"><a class="brand" href="{STUDIO}">{BALLS}<span>JIANT <b>{brand}</b></span><small>{word}</small></a>'
            f'<nav class="docs" aria-label="{word}">{docs}</nav></div></header>')


def fix_links(body, src_rel):
    """links to the other sources: to their pages; other relative links: to GitHub"""
    base = Path(src_rel).parent

    def rep(m):
        href = m.group(1)
        if re.match(r"^(https?:|mailto:|#|data:)", href):
            return m.group(0)
        path, _, frag = href.partition("#")
        target = os.path.normpath((base / path).as_posix()) if path else src_rel
        tail = "#" + frag if frag else ""
        if target in MD_PAGE:
            return f'href="{MD_PAGE[target]}{tail}"'
        return f'href="{GH}{target}{tail}"'
    return re.sub(r'href="([^"]+)"', rep, body)


SPY = """<script>
(function(){var d=document.querySelector('nav.toc details');if(d&&matchMedia('(max-width:900px)').matches)d.open=false;
var as=[].slice.call(document.querySelectorAll('nav.toc a[href^="#"]')),hs=as.map(function(a){return document.getElementById(decodeURIComponent(a.getAttribute('href').slice(1)))});
function spy(){var y=innerHeight*.25,k=-1;hs.forEach(function(h,i){if(h&&h.getBoundingClientRect().top<y)k=i});as.forEach(function(a,i){a.classList.toggle('here',i===k)})}
addEventListener('scroll',spy,{passive:true});spy();})();
</script>"""
FONTS = '<link rel="preconnect" href="https://fonts.googleapis.com"><link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Instrument+Sans:wght@400;500;600&family=IBM+Plex+Mono:wght@400;500;600&display=swap">'


def inline_images(md_text, base):
    def rep(m):
        alt, src = m.group(1), m.group(2)
        p = (base / src).resolve()
        if p.is_file():
            mime = mimetypes.guess_type(p.name)[0] or "image/png"
            src = f"data:{mime};base64," + base64.b64encode(p.read_bytes()).decode()
        return f"![{alt}]({src})"
    return re.sub(r"!\[([^\]]*)\]\(([^)\s]+)\)", rep, md_text)


def essential(lang, ess=ESSENTIAL):
    title, groups = ess[lang]
    out = [f'<section class="ess" id="essential"><h2>{title}</h2>']
    for g, rows in groups:
        out.append(f"<h3>{g}</h3><dl>")
        for k, v in rows:
            out.append(f"<dt>{k}</dt><dd>{v}</dd>")
        out.append("</dl>")
    out.append("</section>")
    return "\n".join(out)


def page(lang, title, current, toc_title, toc, body, desc="", brand="FM"):
    return f"""<!doctype html>
<html lang="{lang}">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<title>{html.escape(title)}</title>
<meta name="description" content="{html.escape(desc)}">
<meta name="theme-color" content="#08080a">
{FONTS}
<style>{FONTFACE}{CSS}</style>
</head>
<body>
{topbar(current, lang, brand)}
<div class="layout">
<nav class="toc" aria-label="{toc_title}"><details open><summary>{toc_title}</summary>{toc}</details></nav>
<main>
{body}
</main>
</div>
<footer>{BALLS}JIANT {brand}, by Juan Jiant · GPL-3.0 · <a href="{STUDIO}">JIANT Studio</a> · <a href="https://github.com/juanjiant-bit/JIANT">GitHub</a>.
M-VAVE, FM-1, SMK-37, Akai and MPC are trademarks of their owners; JIANT is not affiliated with or endorsed by them.</footer>
{SPY}
</body>
</html>
"""


def convert(text, src_rel):
    md = markdown.Markdown(extensions=["tables", "toc", "fenced_code", "sane_lists"],
                           extension_configs={"toc": {"toc_depth": "2-3", "slugify": gh_slug}})
    body = md.convert(text)
    body = fix_links(body, src_rel)
    body = re.sub(r"<table>", '<div class="tw"><table>', body).replace("</table>", "</table></div>")
    body = body.replace(">MANUAL.es.md<", ">manual en español<").replace(">MANUAL.md<", ">English manual<")
    toc = md.toc.replace('<div class="toc">', "").replace("</div>", "")
    return body, toc


def data_uri(p):
    mime = mimetypes.guess_type(p.name)[0] or "image/png"
    return f"data:{mime};base64," + base64.b64encode(p.read_bytes()).decode()


def build(lang, src, dst, fw="fm"):
    f = FW[fw]
    ui = f["ui"][lang]
    text = inline_images(src.read_text(encoding="utf-8"), src.parent)
    body, toc = convert(text, src.relative_to(ROOT).as_posix())
    if f["ess"]:
        first_h2 = body.find("<h2")
        if first_h2 < 0:
            first_h2 = len(body)
        body = body[:first_h2] + essential(lang, f["ess"]) + body[first_h2:]
        toc = toc.replace("<ul>", f'<ul><li><a href="#essential">{f["ess"][lang][0]}</a></li>', 1)
    other, other_href = ui["other"]
    es = lang == "es"
    new = f'<a class="btn" href="{ui["new"][1]}">{ui["new"][0]}</a>' if ui.get("new") else ""
    inter = f'<a class="btn" href="{f["inter"]}">{"Manual interactivo" if es else "Interactive manual"}</a>' if f.get("inter") else ""
    hero = f"""<section class="hero">{BALLS}<p class="eyebrow">{f["eyebrow"][lang]}</p>
<h1>{f["title"]}</h1>{WAVE}
<p class="lead">{f["lead"][lang]}</p>
<div class="bar"><a class="btn go" href="{STUDIO}">{"Abrir JIANT Studio" if es else "Open JIANT Studio"}</a><a class="btn" href="{other_href}">{other}</a>{new}{inter}<a class="btn" href="{ui['self']}" download>{ui['dl']}</a></div></section>
"""
    dst.write_text(page(lang, ui["title"], fw, ui["toc"], toc, hero + body, ui["title"], f["brand"]), encoding="utf-8")
    print(dst.relative_to(ROOT), dst.stat().st_size)


def build_port(key, dst):
    d = PORT_DOCS[key]
    src = ROOT / d["src"]
    text = inline_images(src.read_text(encoding="utf-8"), src.parent)
    body, toc = convert(text, d["src"])
    shot = ROOT / "web" / "studio" / "img" / d["shot"]
    img = f'<img class="shot" src="{data_uri(shot)}" alt="">' if shot.is_file() else ""
    links = "".join(f'<a class="btn{" go" if n == 0 else ""}" href="{h}">{html.escape(t)}</a>' for n, (t, h) in enumerate(d["links"]))
    hero = f"""<section class="hero">{BALLS}<p class="eyebrow">{html.escape(d["eyebrow"])}</p><h1>{d["title"]}</h1>{WAVE}
<p class="lead">{html.escape(d["lead"])}</p>{img}<div class="bar">{links}<a class="btn" href="{GH}{d["src"]}">GitHub</a></div></section>
"""
    title = re.sub(r"<[^>]+>", "", d["title"])
    dst.write_text(page("en", title + " · Manual", key, "Contents", toc, hero + body, d["lead"]), encoding="utf-8")
    print(dst.relative_to(ROOT), dst.stat().st_size)


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    for fw, lang, src, dst in MANUALS:
        build(lang, ROOT / src, OUT / dst, fw)
    for k, href, _ in PAGES:
        if k in PORT_DOCS:
            build_port(k, OUT / href)
