# JIANT BYTE — User Manual

**JIANT BYTE v1.9.1 (2026-12-12)** · bytebeat and floatbeat firmware for the M-VAVE FM-1

> *Versión en español: [MANUAL-BYTE.es.md](MANUAL-BYTE.es.md).* This manual follows v1.9.1, the version the public
> [installer](https://juanjiant-bit.github.io/JIANT-BYTE/webapp/installer/) and the
> [emulator](https://juanjiant-bit.github.io/JIANT-BYTE/emu/) offer: everything in it is published (nothing is marked
> **(beta)**). The first published version was v1.0 (2026-11-27).

This manual is for someone who has just installed JIANT BYTE (or opened it in the emulator) and wants to know how to
play it, how to build songs and how to save their work without losing anything. Controls are named as the device shows
them, in capitals: **SELECT**, **OCT+**, **DRONE CLAY**.

JIANT BYTE is built on JIANT FM (V10.7.37, itself a fork of Felucca 1.1.5.1 with the song system of SLOOP). From JIANT
FM it keeps the foundation: six tracks, the sequencer, songs, effects, MIDI, USB and the updater. Everything else it
replaces with formulas: every sound, hit, drone and punch-in is a formula of time. If you come from JIANT FM, the panel,
the navigation, the sequencer and saving will feel familiar; the engines are different (there is no ANALOG, PHASE, FM6,
VOICE, WHEEL or ANIMAL; EXT, the audio input and SWARM, came back in v1.3b7).

> **Before you install**
>
> - Try it first in the [emulator](https://juanjiant-bit.github.io/JIANT-BYTE/emu/).
> - On a real FM-1, **back up with JIANT FM's editor before installing**. JIANT BYTE keeps its projects apart from
>   JIANT FM's, but a backup is the only safe copy.
> - If something sounds wrong, freezes or resets, report it in
>   [an issue](https://github.com/juanjiant-bit/JIANT-BYTE/issues): what you were doing, on which page, with which
>   engines and how many tracks. MENU › SYSTEM › ABOUT shows the version and the last crash.

If you read only one chapter, read [Saving and loading](#14-saving-and-loading). If you want sound right now, go to
[Quick start](#0-quick-start).

## Contents

- [New since v1.4.6](#new-since-v146) (v1.4.7 to v1.9.1), and what was new in [v1.4.6](#whats-new-in-v146), [v1.4](#whats-new-in-v14) and [v1.0](#whats-new-in-v10)
0. [Quick start](#0-quick-start)
1. [The panel](#1-the-panel)
2. [The screen](#2-the-screen)
3. [Pages and layers](#3-pages-and-layers)
4. [Engines](#4-engines): [MATH](#41-math), [RADIO](#42-radio-the-radio-of-formulas), [WAVE](#43-wave), [DRUM-W](#44-drum-w), [the common pages](#45-the-common-pages), [HIVE](#46-hive), [EXT: AUDIO IN and SWARM](#47-ext-audio-in-and-swarm)
5. [LIFE](#5-life)
6. [The generator](#6-the-generator)
7. [The sequencer](#7-the-sequencer) (with [DRONE CLAY](#drone-clay-the-sound-you-sculpt))
8. [ARRANGE: songs, parts and scenes](#8-arrange-songs-parts-and-scenes)
9. [Dice and UNDO](#9-dice-and-undo)
10. [Effects and master](#10-effects-and-master)
11. [Modulation and macros](#11-modulation-and-macros)
12. [Playing live](#12-playing-live) (with [PUNCH SEQ](#punch-seq-punch-ins-on-the-grid))
13. [System: TRACKS, LOAD and the MENU](#13-system-tracks-load-and-the-menu)
14. [Saving and loading](#14-saving-and-loading)
15. [MIDI and USB](#15-midi-and-usb)
16. [Web tools](#16-web-tools)
17. [CPU and performance](#17-cpu-and-performance)
18. [Troubleshooting and FAQ](#18-troubleshooting-and-faq)

---

## New since v1.4.6

Versions v1.4.7 to v1.9.1 (2026-12-07 to 2026-12-12). All of it is in the public installer and the emulator.

- **RADIO, the radio of formulas** (v1.7.0, then named ALIEN; RADIO since v1.8.0): a synthetic radio made of formulas
  that you **play like a sampler**. The **DIAL** (87.5 to 113.0) and the **BAND** pick a station; it plays songs ported
  from the formula references (18: REF06, REF01, REF02, BOOMBP, LOFI, TRAP, DNB, JUNGLE, DUBSTP, UKG, HOUSE, TECHNO,
  ELECTR, SYNTHW, CITYPP, IDM, BRKCOR, AMBDUB), each play with its own form, and a new run every time you turn the radio
  on. **OCT+ held + a white** captures what is playing; the white plays it as a voice of the part, without touching the
  transport, the song or the other tracks; **CHOP** cuts it into slices; REC records the whites as notes. See
  [RADIO](#42-radio-the-radio-of-formulas).
- **RADIO's CAPTURE and HARM pages** (v1.9.1): **CAPTURE** chooses a loop of the station's song by hand (**START**,
  **STEP**, **LENGTH** from 1/16 to 8 BAR, **SLOT**): a white key stores it in SLOT and plays it, a black key only plays
  it. **HARM**: **FOLLOW** (the radio in the project's ROOT and SCALE, the default) or **FREE** (each song in its own
  key). The songs are in tune (A 440).
- **ALIEN, ALIEN WRITE and the radio that composed are gone** (v1.6.0 to v1.8.0). The v1.4 generative radio (CLIMA,
  RAREZA, VOCES, the singer, ALIEN WRITE) was replaced in v1.6.0 by a radio that wrote the station into the tracks
  (KEEP, RADIO OFF), and that one was removed in v1.8.0, when the radio of formulas took the name RADIO. A project with
  an ALIEN, RADIO, FUNC or DRUM-F part loads it as RADIO: v1.7.0's captures play as they did, older ones are left empty.
- **IDEAS on HOME** (v1.4.8): **OCT+ held** half a second throws an idea on every track (EUCLID patterns, sounds at
  random); **OCT− held** goes back to the one before. See [IDEAS](#ideas-the-mini-generator-on-home).
- **The new ARP** (v1.5.0): harmonic and euclidean, with a timbre arpeggiator (**MOD**), on two pages, **ARP** (MODE,
  HITS, STEPS, OCT) and **MOD** (RATE, GATE, DEST, AMT); **two taps** on ARP toggle HOLD; new modes HARM, INV and STACK
  and JIANT FM's eight (SPIRAL … SHUFFL). With HITS 0 and AMT 0 it is the ARP of before. See
  [The ARP](#the-arp-harmonic-euclidean-with-its-mod).
- **EUCLID modifies your sequence** (v1.9.0, from JIANT FM V10.9.08): on a track with a sequence of your own, STEPS,
  ROTATE and HITS work on a copy of it, and each value set back gives the sequence as it was. See
  [EUCLID and MODES](#euclid-and-modes).
- **The screen** (v1.7.0 to v1.9.0): the value pages have two looks, **VISUAL FIRST** at rest and the **SWISS POSTER**
  for 3 s after you turn a knob (on the sound pages of WAVE, MATH, RADIO, HIVE and DRUM-W a **live poster** keeps the
  picture whole); the header's words as big as they fit; seven pictures (COLLIDER, ORBIT, TERRAIN, PHOSPHOR, GLITCH,
  VOXEL, TUNNEL); a light palette, **WHITE**; DRUM-W's pages in violet. See [The look](#the-look).
- **DRUM-W's REF KIT** (v1.8.1): a 13th kit whose pads are the RADIO's drum voices (the kicks, snares and hats of
  REF06, REF01 and REF02); on any kit, **TABLE A** past the tables picks one of those ten voices. See
  [DRUM-W](#44-drum-w).
- **SWARM: MODE >T1 .. >T6** (v1.5.1, as in JIANT FM): the swarm's notes play another track's engine. See
  [EXT](#47-ext-audio-in-and-swarm).
- **SCL › SCENE is gone** (v1.5.0): a project saved with SCENE opens with its tracks as they were. The song rows'
  **scenes** stay.
- **Fixes**: leaving a radio part (another engine, sound or project) no longer leaves a note held on the next sound
  (v1.5.1, v1.8.0); a crash in RADIO's voices is fixed (v1.8.2, in v1.9.1); the installer finds an FM-1 with the official
  V15 as JIANT FM's does (v1.5.1).

## What's new in v1.4.6

The betas v1.4.3 to v1.4.6 (2026-12-07), published with v1.5.0. ALIEN, ALIEN WRITE and RADIO ON / OFF below were
replaced later: see [New since v1.4.6](#new-since-v146).

- **A new HIVE** (v1.4.6; in its notes, "v1.4.4 HIVE"): a body of twelve modes (BAR, BELL, SKIN, PLATE, GLASS, WOOD,
  BYTES) or the strings of before (STRNG), struck or blown by a MATH formula, by **the other tracks' sound** (TRACK: the
  song plays it) or by a pad of the DRUM-W kit. Up to four voices, twelve new presets. Projects and sounds with the HIVE
  of before open as STRNG, with the nearest sound. See [HIVE](#46-hive).
- **ALIEN is the only song generator** (v1.4.2 / v1.4.3): the GEN screen and its pieces are gone; **ALIEN WRITE**
  (SHIFT + KEEP on an ALIEN part, or HOME + SELECT) writes what the radio plays into the tracks. **RADIO ON / OFF**
  (CAPTURA KNOB 2, or SHIFT + NEXT SONG): with OFF the part is a sampler of its captures. (All three were
  replaced by [RADIO](#42-radio-the-radio-of-formulas) and the [IDEAS](#ideas-the-mini-generator-on-home).)
- **ALIEN WRITE** (v1.4.3 / v1.4.5): **KNOB 4 SOUND** (ALIEN: each style's own sounds; GEN: GEN's), the card says why a
  role is missing (**NO LEAD/ARP ON THIS STATION**, **NO TRACK FOR LEAD/ARP (TRACKS 6)**), and stations of **version
  5**: a key lift in the last chorus, call and response, a CUT before the drop, the chorus coming again, long pads and
  the build's filter. A capture of before sounds the same.
- **SEQ EDIT** (v1.4.2, from JIANT FM): the SEQ layer selects steps and applies an action to them (STRETCH, REPEAT,
  NUDGE, COPY, PASTE, HUMANIZE, ARP…). See [The layers](#the-layers-hold-the-button).
- **The new look** (v1.4.3, v1.4.4): more minimal, on black; JIANT EAR's round type for the values; three new palettes,
  **BLUE** (now the default), **GREEN** and **NAVY**. See [The look](#the-look).
- **Clean-up** (v1.4.5): what was left of the retired engines is out of the firmware (and of the web editor); projects
  that used them load the same as in v1.4.3. ABOUT no longer names their credits.
- **CPU** (v1.4.5): a chord with a high LIFE TIMBRE no longer loads one block all at once (each voice takes its capture
  in its own block), and the split between the two cores weighs the most expensive part better.

## What's new in v1.4

v1.4 gathers everything that came after v1.2.1 (the v1.3 and v1.4 betas) into one version.

- **ALIEN**, the generative radio, a new engine (in FUNC's place): a dial where every position is a station that plays
  generated songs, sung or spoken in earth-like or invented languages. The **captures** keep a moment of a station on a
  white key and play it like a sample. (Replaced in v1.6.0–v1.8.0 by [RADIO](#42-radio-the-radio-of-formulas).)
- **FUNC and DRUM-F are retired.** A project with a FUNC or DRUM-F part loads that part as ALIEN (since v1.8.0, as RADIO; the
  rest of the project stays the same). v1.3 is the last version with FUNC and DRUM-F: the installer keeps offering it.
- **DRUM-W**: the **SNARE** pages (BODY, TUNE, WIRES, LENGTH: the snare's body and wires), **KICK** (CLICK, DRIVE and each
  part's DUCK) and **CURVE** (SWEEP, SNAP, METAL, CUBE: the references' laws, see [DRUM-W](#44-drum-w)). At 0 every pad
  sounds as before.
- **WAVE**: two WARPs that are whole voices, **XOR3** and **OCT3** (see [WAVE](#43-wave)).
- **GLO › GLOBAL ENVELOPE**: stretches or shortens every track's envelope at once (see
  [GLOBAL ENVELOPE](#global-envelope-every-tracks-envelope-at-once)).
- **HOME › EYES**, in VIS's place: three BYTE drawings that take turns every two bars (HOME's orbit, MATH's squares and
  WAVE's phase orbit), in the colour of the tracks' levels.
- The **visual generator** (HOME › VIS) and the **screen saver** (MENU › DISPLAY › SAVER) are not in this version: their
  room in the memory goes to the new ALIEN and HIVE panels and EYES. Projects and settings saved with them load the same
  (their values are ignored).
- **HIVE** has a new panel: the body's modes (see [HIVE](#46-hive)).
- **The sound's tails** are clean down to silence: the master and the output to the DAC keep the low bits that used to
  be lost.
- **User wavetables** (v1.3), JIANT FM's **LIFE**, **EXT** back, a new **REVERB › ROOM**: see further on, in each chapter.
- **Emulator**: records the master or the stems as WAV and exports the song as **MIDI** (a track per part, or a file per
  track) or the project.

## What's new in v1.0

v1.0 (2026-11-27) is the first published version of JIANT BYTE. New since the last beta:

- **FUNC is an engine of its own** (retired in v1.4: see above), with twenty-one recipes (new: **PSY**, **DSTEP**,
  **MELODY**, a 303 **ACID** and **FUSE**, formerly BANK: two from a palette of 65, recipes or bank formulas, with a
  MORPH between them), **RATE** (1/4X to 4X, on the grid), a recipe on top (**EXTRA**, **LAYER**), **MOTION** (the
  formula moves its own stereo and timbre), **GROOVE** (DENSITY, SWING, COMPLEX, RANGE) and the **keys**: sections,
  fills, **momentary** mutations (NOTES, RHYTHM, SWAP, FREEZE: they act while you hold them and on release the formula
  comes back as written) and the **key map** on screen while you hold one. The recipes sound at the same level and do
  not click when the knobs turn.
- **HIVE**, a new engine: a swarm of four strings that are plucked or bowed, a drone that lives (redesigned in v1.1b9).
  See [HIVE](#46-hive).
- **WAVE**: **FRAMES** (POS is read between eight frames, smooth or stepped), **UNISON** of up to seven voices (or in
  octaves, or in fifths) with WIDTH and BLEND, the spectral WARPs **SMEAR, SKEW, SHEPRD, DISPRS**, **WSEQ** (a sequence of
  frames) and 29 presets.
- **MATH**: with TIME on **SYNC**, **LOOP** is a musical division of the song's time (4 BAR to 1/32), aligned with the
  bar.
- **GAIN on every engine** (EDIT › MORE, KNOB 4: 0 to +12 dB, clean) and **KEY TRK NOTE** on the filter (the cutoff on
  the semitone, the resonance's peak on the note).
- **GEN** (its screen and its pieces were retired in v1.4.2: see above): **GEN 4** with **MOOD** (from **CALM** to
  **DANCE**) and **RADIO** (when a piece ends the next one starts); CALM shorter and softer, a more musical **EXPLORE**,
  the bass under the drums, and movement between the sections in every genre.
- **SCL › HARMONY**: a progression every melodic source follows, with **EXTENS** and jazz progressions. See
  [Scale and chords](#scale-and-chords-scl).
- **The sequencer**: the exact clock (no DIV drifts from another) and **RESYNC** (SEQ held + PLAY while playing: every
  track from step 1 on the next bar); **melodic EUCLID** (ROLE MELODY, CHORDS, BASS, ARP); the **ARP on the grid**;
  **PARTS › STATE** LOCK / JAM / OVER. See [The sequencer](#7-the-sequencer) and [PARTS](#parts).
- **DRONE CLAY**: each modulator with its RATE on the bar's grid, the HITs a drum kit on any engine, the keys recorded
  into a two-bar loop.
- **CPU**: the audio work split across both cores and the code each block runs in RAM. If it still goes over, the
  **overload relief** lightens the sound one stage at a time: **the sound is never cut**. See
  [CPU and performance](#17-cpu-and-performance).
- **MENU › DISPLAY › PANEL** (AUTO, A, B) for the FM-1 units of late 2026 with another screen.
- **Web**: JIANT Studio (install, edit, the screen big, RADIO, record), the emulator answering the whole editor, and a
  safer installer (first the warnings, then three steps).
- **Gone**: FM6 and VOICE, left over from JIANT FM. Projects that used them still load.

### From the earlier betas

**FORM is no longer an engine: it is now DRONE CLAY**, a sequencer any track can have. Turn on **CLAY** in
**SEQ › DRONE CLAY** and the track plays a very low drone with its own voice, while four modulators (hits, tables,
gestures, notes and FM, each with its euclidean rhythm) shape it through any knob of its sound. With CLAY on every key
plays its note and strikes the chosen MOD (when recording, on its line), with a card that says what it does. See
[DRONE CLAY](#drone-clay-the-sound-you-sculpt).

**PUNCH SEQ** (GLO): four rows of 16-step punch-ins that play by themselves with the transport, over every track. See
[PUNCH SEQ](#punch-seq-punch-ins-on-the-grid).

**DRUM-W** replaces DRUM-X: eight pads made of wavetables. See [DRUM-W](#44-drum-w).

**The new screen.** The **ORBIT** power-on (HOME's sphere assembled point by point, the six tracks' satellites going
into orbit, JIANT BYTE typed), HOME as an orbit, and every page drawing what it does: **CHORD** names the whole chord,
**SCALE** turns the scale on a sphere, **ENV** stacks the envelopes, the **DELAY** is a tunnel, DRUM-W a radar, MATH a
census of its formula. See [The screen](#2-the-screen).

**More:**

- **WAVE** draws each formula once into a real table and reads it: the same sound with much less CPU.
- **STRETCH** stretches a melodic sequence in proportion: going from 4 to 64 steps keeps each note as long as its step.
  A drum hit stays a hit.
- **CHORD** with JIANT FM's names, and it tells you why a chord does not sound (a DRUM track, a voice that is not POLY).
- **No click at power-on**: the output waits until the audio is running and then fades in.
- **Lighter CPU** in the engines, in the master chain and in DRONE CLAY. **MENU › SYSTEM › ABOUT** shows how long each
  engine takes per audio block.
- **Gone**: the FORM engine (now DRONE CLAY), **SEQ › MUTATE**, **GLO › COMP** (the global components), the FX layer's
  recorded punch-in lane (now there is PUNCH SEQ), **FILTER 2** (the filter's noise modulator), **FX › BALANCE** and the
  unused JIANT FM engines. Projects that used them still load: an old FORM track loads as WAVE with its modulators in
  DRONE CLAY.

---

## 0. Quick start

### Try it without installing anything

Open the **emulator** in the browser: <https://juanjiant-bit.github.io/JIANT-BYTE/emu/>. It is the same code that runs
on the FM-1, with sound. Press **Switch on**. Play it with the mouse, a touch screen or the computer keyboard (see
[Web tools](#16-web-tools)).

### Install it on the FM-1

1. **Back up** with JIANT FM's editor if you have music on the device.
2. Open the **web installer** in Chrome or Edge on a computer:
   <https://juanjiant-bit.github.io/JIANT-BYTE/webapp/installer/>
3. Connect the FM-1 **directly** with a USB data cable (no hub).
4. Press **Install** and do not unplug the cable while it writes.

If your FM-1 has another custom firmware (Felucca, Skiff, baudgirl…), go back to the official one first: see
[Troubleshooting](#18-troubleshooting-and-faq).

### Your first sound (1 minute)

1. Switch the device on. The **ORBIT** power-on appears (the sphere, the satellites, **JIANT BYTE**) and then you reach
   **HOME**, on the **MACROS** page: the orbit of the tracks.
2. A new project starts like this: **T1 WAVE** (INIT WAVE), **T2 DRUM-W** (ACOUSTIC), **T3 WAVE** (SUB BASS), **T4 MATH**
   (MATH KEYS), **T5 WAVE** (SAW PAD) and **T6 MATH** (BYTEBEAT). With **TRACKS 4**, the default, T1–T4 play. The
   sequences start empty.
3. Play the keys: the selected track sounds. To hear something that moves by itself, try
   [DRONE CLAY](#drone-clay-the-sound-you-sculpt) on T1: **SEQ**, SELECT to **DRONE CLAY**, KNOB 1 to **ON** and **PLAY**.
4. Turn **ALGORITHM** to **T3** or **T4** and play the keys.
5. Turn **PRESETS**: the list of sounds opens. Keep turning to choose and press **OCT+** to load. **EDIT held +
   PRESETS** jumps to the first sound of the next engine.
6. Press **EDIT** and turn **KNOB 1–4**: they are the parameters of the track's engine.
7. Don't like it? Hold **EDIT** and turn **SELECT**: the sound is diced. **OCT+** keeps it, **OCT−** brings it back.

### Your first song (5 minutes)

1. On **HOME**, hold **OCT+** for half a second: **IDEAS** throws a loop on every track (bass, drums, chords, melody),
   with its sounds and its tempo, and the card names it (**IDEA 03**, **124 BPM  D DORIAN**). Press **PLAY**.
2. Not convinced? Hold **OCT+** again for another idea; **OCT−** held goes back to the one before. Mute (GLO + a black
   key) the tracks you like and throw again: the muted ones stay. To go back to what you had before the first idea:
   hold **GLO** and press **G4** (UNDO).
3. Like it? **Stop** (PLAY), press **SAVE** and turn **SELECT** to **PART SLOTS**. Turn **KNOB 4** right until its card
   says **OCT+**, press **OCT+**, type a name (or keep the one it offers) and press **OCT+** again. The screen says
   **SAVED**.
4. Make a variation (change steps, mute a track) and save it into part **B**: in PART SLOTS, **KNOB 1** to **B**, then
   KNOB 4 and OCT+ as before.
5. Go to **HOME › ARRANGE** (press HOME until you get there). **OCT+** adds a row; **KNOB 2** its part and **KNOB 3** its
   bars. Add a row for A and another for B and press **PLAY**.

That is the whole cycle: **make music → save it into a part → chain parts in ARRANGE**.

---

## 1. The panel

### Encoders and knobs

| Control | What it does |
| --- | --- |
| **SELECT** | Walks the section's pages, one per detent, in a single chain; it stops at the first and the last. In the MENU it walks its rows. With a button held: **HOME** (on HOME › MACROS) dices the macros, **EDIT / SEQ / LFO / FX** dice that part, **GLO** changes the tempo, **ENV / SCL / ARP / SAVE** walk that section's chain. |
| **ALGORITHM** | Picks the track from any page: T1–T6 (T1–T4 with TRACKS 4). In the MENU, the next tab. With a layer held, its view: MAP, KNOBS, STATE. |
| **PRESETS** | Always sounds, with a list: the first turn opens it on any page (it loads nothing), PRESETS walks it, **OCT+** loads, **OCT−** or a few seconds untouched close it. With a button held: **EDIT** jumps to the first sound of the next or previous engine, **SEQ** moves the step, **HOME** the tempo. It never changes the page or the track. |
| **KNOB 1–4** | The four cards on the screen. If a page picks something (a step, a slot, a kit sound, a row), **KNOB 1** picks it. Fast sweeps the whole range, slow fine-tunes (MENU › CONTROL › KNOB ACCEL turns that off). |
| **MASTER** | The output volume. |

### Buttons

| Button | Tap | Hold |
| --- | --- | --- |
| **HOME** | The HOME section. Inside, the next group, in a ring: **LIFE → MACROS → LIVE MIX → TRACKS → TIMELINE → ARRANGE → PARTS**. At power-on it opens on MACROS. | About 0.7 s: the **MENU**. Held + SELECT on MACROS: the macros' dice. On HOME, **OCT+ / OCT−** held: **IDEAS**. |
| **EDIT** | The EDIT section (the track's sound). Inside, the next group. | **EDIT** layer: INIT, RECALL, mutes of the kit's sounds. Held + SELECT: the **sound dice**. Held + KNOB 1–4: a momentary change that comes back on release. |
| **SEQ** | The SEQ section. Inside, the next group. | **SEQ EDIT** layer: the selection and an action on it; **G5** CLR STEP. Held + SELECT: the **sequence dice**. |
| **FX** | The FX section. Inside, the next module. | The **FX punch-in** layer (see [Playing live](#12-playing-live)). Held + SELECT: the effects dice. |
| **LFO** | The LFO section: LFO → STEP MOD → MATRIX. | **MACRO** layer: KNOB 1–4 are M1–M4. Held + SELECT: the LFO dice. |
| **ENV** | The ENV section (ENV · ENV DEST · ENV 2). | — |
| **SCL** | The SCL section: SCALE → CHORD → HARMONY. | **SCL** layer: the keys set the root. |
| **ARP** | The ARP section: from another section, its page; inside, from ARP to MOD and back. **Two taps**: HOLD on / off (the LED stays lit while it is on). | — |
| **GLO** | The GLO section: MIXER → PUNCH SEQ → SETUP → ENVELOPE. | **GLO** layer: mutes, solos, tap tempo, **UNDO** (G4). Held + SELECT: the tempo. |
| **SAVE** | The SAVE section: TOOLS → PROJECTS → PART SLOTS → USER → PRESETS. | **SAVE** layer: play and store parts live; **C5** NAME. |
| **PLAY** | Starts and stops. | ~0.7 s: **PANIC**, cuts all sound. |
| **REC** | Arms or disarms recording on the selected track. | **REC** layer. Held alone and released without touching anything else: **UNDO**. |
| **OCT− / OCT+** | The keyboard's octave (−3 to +3; both together go back to 0). On action pages and dialogs: **OCT−** = back / NO, **OCT+** = do it / YES. | — |

### The keys

27 keys from **F3 to G5** (16 white, 11 black). They play the selected track. With a layer held they are that layer's
shortcuts; on the drum grid they are steps and lanes; on the NAME screen they type.

Keys F3..C5 read **velocity** (how hard you play) and **aftertouch** (pressing a key that is already down harder, the
matrix's **AT** source). The top row (C#5..G5) has no sensor and plays with the average of your recent hits. The curve
is chosen in MENU › CONTROL › VELOCITY; each key learns your touch as you play (VEL LEARN).

### Useful combinations

| Combination | Result |
| --- | --- |
| **GLO** + **PLAY** | Restarts from the top without stopping. |
| **PLAY** held | **PANIC**: stops the transport and cuts every note, MIDI's stuck ones too. |
| **GLO** + **SELECT** | The tempo, from any page. |
| **GLO** + **G4** | **UNDO** of the last big change (again: redo). |
| **SEQ** + **REC** | **CLEAR ALL SEQUENCES?**: every track's steps and automation. |
| **REC** + **FX / EDIT / ENV / LFO / SCL / ARP / GLO** | Clears that part's automation on the selected track. |
| **SAVE** + **OCT+** / **OCT−** | Stores the music into the part playing / recalls it as it was stored. |
| **HOME** + **SELECT** | On HOME › MACROS: the macros' dice (new routes). |
| On HOME, **OCT+** / **OCT−** held | **IDEAS**: a new idea on every track / the idea before (tapped: the octave). |
| **EDIT / SEQ / LFO / FX** + **SELECT** | The dice: sound, sequence, LFO, effects. |
| **EDIT** + **PRESETS** | The first sound of the next or previous engine. |
| **SEQ** + **G5** | **CLR STEP**: clears the cursor step and its locks. |
| **SAVE** + **C5** | **NAME**: renames the slot, the part or the project. |
| A step held + **KNOB 1–4** | A parameter lock on that step. |
| A note held + **OCT−** / **OCT+** | Expression keys: OCT− brings in a vibrato, OCT+ bends the note up (MENU › AUDIO › OCT BEND); they come back by themselves on release. |
| **OCT− + OCT+** at power-on | HARDWARE CALIBRATION. |
| **OCT− + OCT+** 5 s with the device running | Update mode, with a countdown; let go to cancel. |

---

## 2. The screen

### The look

JIANT BYTE's screen is like a flight recorder: labels on tags, thermal colours and telemetry that moves with the sound.
The colours work like a thermal camera: cold (blue, violet) is little, hot (red, orange, yellow, white) is a lot. What
is sounding, or what you just played, turns **yellow**.

**Every track has its colour**: 1 yellow, 2 orange, 3 red, 4 magenta, 5 violet, 6 blue. On a track's pages a bar in its
colour appears at the top with **TRACK N / ENGINE**.

**MENU › DISPLAY › COLOR** changes the palette, among twelve: **JIANT**, C64, CONTRAST, AMIGA, CGA, GAMEBOY, ATARI, BYTE,
**BLUE** (the default since v1.4.3), **GREEN**, **NAVY** (BLUE on a deep navy) and (v1.7.0) **WHITE**, the light one:
black words on white.

**The minimal look (v1.4.3, v1.4.4).** A black background, the palette's colour and a single accent colour. The cards'
balls say the value (no line under them); a knob that does nothing on that page draws nothing; no ruler ticks and no
corner brackets: the knob you are turning takes the accent colour. The values and the big numbers use JIANT EAR's round
type. (v1.8.1) The header's words are as big as they fit, and a name the header has to cut is said whole on the footer.

**The two looks of a value page (v1.9.0).** The pages with knobs have two layouts:

- **At rest, VISUAL FIRST**: the header line (the track, PLAY / STOP, the BPM, REC, OCT, the load, the battery), the
  engine's name and the sound's large, the page's picture, and below it one value large with its label, going round the
  page's knobs one a second (starting from the last one you turned), with the page's name and place ("SOUND 1/7").
- **A knob turned, the SWISS POSTER**, for 3 seconds: a column in the palette's colour with the track's number giant,
  the engine's name and the sound's, the picture at half size, and the four knobs as rows, the value large on the right.
  On the **sound pages of WAVE, MATH, RADIO, HIVE and DRUM-W** it is a **live poster** instead: the picture stays whole
  at the top (you watch the wavetable bend while you turn), a bar with the track's number on its tab, and under it the
  knob you turned, large, and the other three's values in a row.

The lists and grids (SEQ's roll and grid, the mixer, SAVE, the menu, the layers, dialogs, NAME) keep their own layout,
and so does every page with **MENU › DISPLAY › LARGE** on. The pictures in this manual are from before these changes:
the idea is the same.

**The pictures (v1.7.0).** Seven drawings made from what the screen already reads: **COLLIDER** (HOME › LIVE MIX's
oscilloscope with a drum part: each hit an event in a particle detector), **ORBIT** (the ARP's notes as planets round the root, the
LFO's satellite), **TERRAIN** (MATH, RADIO and HOME › EYES: the sound's bands as a wire landscape), **PHOSPHOR** (the
oscilloscopes and the pages without a picture), **GLITCH** (RADIO's dial turned), **VOXEL** (RADIO's CHOP) and
**TUNNEL** (behind SEQ's roll). With ANIM OFF they hold still. (v1.8.1) DRUM-W's pages are violet whatever the
track and the palette.

![The ORBIT power-on](byte-boot.png)

**The power-on, ORBIT**: HOME's sphere is assembled point by point, the six tracks' satellites go into their orbits, a
yellow reticle closes and **JIANT BYTE** is typed, with the version on a yellow tag. The device powers on without a
click: the output stays off until the audio is running and then fades in.

### The parts of the screen

- **Header** (top): the selected track in its colour, the transport's state, the **BPM**, the REC dot; in the middle what
  the page is (the track and its engine, or the project on the song pages); on the right the **load meter** (little
  bars) and the battery. Messages appear in the middle ("SAVED", "DRONE CLAY ON"…).
- **Tabs**: the section's **groups**; the current one lit.
- **Cards**: the four are KNOB 1–4: the name on a tag at the top, the value below and a row of cells that light up in
  thermal colours. The knob you just turned takes the track's colour. An empty card means "nothing here right now". An
  armed action (SAVE, LOAD, ERASE…) says **OCT+**: press OCT+ to do it.
- **Panel** (middle): the page's drawing (see below).
- **Footer**: the section and the page on a tag, and on the right the page's place in the chain, for example
  **DRONE CLAY 13/19**.

### What each page draws

| Page | What you see |
| --- | --- |
| **HOME** | The **orbit**: a wire sphere that turns and each track a satellite in its orbit, as large as it sounds, with a trail in its colour; its tag (number and engine) in a column. LIFE draws the links between them |
| **MATH** | **TERRAIN** (v1.7.0; was the formula's census): the sound's bands as a wire landscape |
| **RADIO** | The station and the section, the radio's TERRAIN, and the 16 captures as pads (see [RADIO](#42-radio-the-radio-of-formulas)) |
| **WAVE** | The **phase orbit**: the formula's cycle at POS drawn against itself, and the mix of A and B |
| **DRUM-W** | A **radar**: each pad a sector with its table drawn round; a hit lights its sector |
| **DRONE CLAY** | **Telemetry**: OUT (the drone) and the four modulators as traces of what they add now, with their SHAPE and DEST |
| **CHORD** | The chord with its **whole name**, large (D MAJ ADD9, C MIN7…), its notes on two octaves of keys with their intervals and the seven degrees with their chord's quality |
| **SCALE** | The scale on a turning **sphere**, the root in the track's colour, the note playing in yellow; beside it the note, the scale and its degrees |
| **ENV** | The **layers**: the last notes' envelopes stacked in perspective, each one as tall as its velocity, with the A D S R values |
| **LFO** | A **satellite** in its orbit by the phase, writing the wave |
| **FOCUS** | One parameter large, with its thermal bar and how much the matrix moves it |
| **DELAY** | A **tunnel**: each echo a frame in perspective toward the centre |
| **REVERB** | The tail as a thermal matrix |
| **MIXER, SENDS** | Columns of thermal cells per track |
| **PUNCH SEQ** | The four rows with their steps, the playhead and **NOW:** with what is playing |

![CHORD at rest, SCALE as the poster a knob turn brings, ENV and PUNCH SEQ (v1.9.1)](byte-graphs.png)

### Dialogs and messages

Before anything destructive a question appears: **OCT− NO**, **OCT+ YES**. The dice show **BEFORE** and **NOW** side by
side and below **SELECT: DICE AGAIN · OCT− CANCEL · OCT+ OK**.

Messages appear as a small pill near the foot of the panel, without covering the page. With **MENU › DISPLAY › HELP**
the header says what the knob does while you turn it.

---

## 3. Pages and layers

### How navigation works: six rules

Every section works the same way: learn it once and you know them all.

1. **SELECT walks the pages.** It goes through every page of the section in a single chain, one per detent, and stops at
   the first and the last.
2. **The section's button enters or jumps.** From another section it takes you back to the last page you were on there.
   If you are already inside, it jumps to the **first page of the next group** (and wraps around).
3. **PRESETS loads sounds.** Always, in every section, with its list. It never changes the page or the track.
4. **KNOB 1 picks.** If a page picks something, KNOB 1 picks it. The track always belongs to **ALGORITHM**.
5. **Holding opens the layer.** Holding a button opens its layer of shortcuts (past the HOLD time, MENU › CONTROL › HOLD,
   0.4 s by default). A map shows what each key does; let go and you are back.
6. **The screen says where you are.** The tabs are the groups; the footer says **SECTION · GROUP · page** and **n/N**.

Each section remembers the page where you left it. Some pages appear only when they apply (DRUM-W's on a drum track,
SLICER and CHORUS not with LOAD ECO); the chain skips them.

### The sections and their chains

| Section | Groups (the button) · pages (SELECT) |
| --- | --- |
| **HOME** | **LIFE**: LIFE — **MACROS**: MACROS — **LIVE MIX**: LIVE MIX — **TRACKS**: TRACKS — **TIMELINE**: TIMELINE — **ARRANGE**: ARRANGE — **PARTS**: PARTS |
| **EDIT** (MATH, WAVE) | **SOUND**: FORMULA · MOTION · TIME (MATH) or WAVE · OSC B (WAVE) — **TONE**: FILTER · TONE — **FOCUS**: FOCUS — **PLAY**: PLAY · MORE |
| **EDIT** (RADIO) | **SOUND**: RADIO · CHOP · CAPTURE · HARM — **TONE**: FILTER · TONE — **FOCUS**: FOCUS — **PLAY**: PLAY · MORE |
| **EDIT** (DRUM-W) | **PLAY**: PLAY — **PAD**: WAVE · SHAPE · MOVE · BODY · NOISE — **KIT**: COLOR · MIX · SEND · SNARE · KICK · CURVE |
| **SEQ** | **STEP**: STEP — **PATTERN**: LENGTH · RHYTHM · TRACK — **EUCLID**: EUCLID · MODES — **PLAYHEADS**: PLAYHEADS — **STRETCH**: STRETCH — **STEP COND**: STEP COND · COND 2 — **LOCKS**: LOCKS — **TRACK GEN**: TRACK GEN — **CLAY**: DRONE CLAY · CLAY MOD 1–4 · CLAY DECAY · CLAY TIME |
| **FX** | **TRACK**: SENDS · DIST · AUTO PAN — **BUSES**: BUSES — **DELAY**: DELAY · DELAY 2 · DELAY 3 — **REVERB**: REVERB · REVERB 2 · GATE — **CHORUS**: CHORUS — **SLICER**: SLICER · SLICER IN · SLICER IN2 · SL PITCH — **MASTER**: MASTER · TAPE · EQ |
| **GLO** | **MIXER**: MIXER · BUS SENDS — **PUNCH SEQ**: PUNCH SEQ — **SETUP**: GLOBAL · SYSTEM · PORTS — **ENVELOPE**: GLOBAL ENVELOPE |
| **ENV** | **ENV**: ENV · ENV DEST · ENV 2 |
| **LFO** | **LFO**: LFO · LFO 2 · LFO DEST — **STEP MOD**: STEP MOD · STEP MOD 2 — **MATRIX**: MATRIX |
| **SCL** | **SCALE**: SCL — **CHORD**: CHORD — **PROG**: HARMONY |
| **ARP** | **ARP**: ARP — **MOD**: MOD |
| **SAVE** | **TOOLS**: TOOLS — **PROJECTS**: PROJECTS — **PART SLOTS**: PART SLOTS — **USER**: USER — **PRESETS**: PRESETS |

EDIT's first two pages take the name the engine gives them: **FORMULA / MOTION** on MATH, **WAVE / OSC B** on WAVE and
**RADIO / CHOP** on RADIO.

### HOME's pages

- **LIFE**: the tracks move each other (FILTER, TIMBRE, STEREO, FX). See [LIFE](#5-life).
- **MACROS**: **KNOB 1–4** are the project's macros **M1–M4**. The tracks' orbit turns on the panel; when you turn a
  macro, the top shows where it goes ("NO ROUTE" if it goes nowhere: set one up in LFO › MATRIX).
- **LIVE MIX**: the mix's oscilloscope and four global modifiers for playing live: **FILTER** (the DJ FILTER: to the left
  a low-pass, to the right a high-pass, in the middle off), **SPACE** (the whole mix's delay and reverb together),
  **DRIVE** (the master's CLIP) and **DUCK** (how much the mix pumps with the kick). With **EDIT** held they are
  momentary.
- **TRACKS**: each track as a lane with its pattern; **KNOB 1** the track, **KNOB 2** LEVEL, **KNOB 3** PAN, **KNOB 4**
  REV. Mute: **GLO + black key** (F#3 = T1…); solo: **GLO + white key** held (F3 = T1…).
- **EYES** (v1.4, in VIS's place): three BYTE drawings that take turns: HOME's orbit (the tracks as satellites, as large
  as they sound), the squares of a MATH formula (the CENSUS) and WAVE's phase orbit, in the colour of the tracks' level.
  With the song playing it changes every two bars, right on the first step; stopped, every eight seconds or so. The
  knobs are LIVE MIX's.
- **TIMELINE, ARRANGE, PARTS**: the song's pages. See [ARRANGE](#8-arrange-songs-parts-and-scenes).
- **OCT+ held** (half a second): a new idea on every track; **OCT− held**, the one before. See
  [IDEAS](#ideas-the-mini-generator-on-home).

### Every page and its four knobs

"—" is an empty card. The engines' pages are in [Engines](#4-engines).

**ENV** (per track)

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| ENV | ATK | DEC | SUS | REL |
| ENV DEST | FILTER | PITCH | SHAPE | LOOP |
| ENV 2 | ATK | DEC | SUS | REL |

**LFO** (per track)

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| LFO | RATE | WAVE | MODE (TRIG / FREE) | FADE |
| LFO 2 | PHASE | — | — | — |
| LFO DEST | PITCH | FILTER | SHAPE | AMP |
| STEP MOD | STEP (1–16) | LEVEL | LEN | SLEW |
| STEP MOD 2 | DIV | — | — | — |
| MATRIX | SLOT (1–4) | SRC | DEST | AMT |

**EDIT**: the engines' pages and the common ones are in [Engines](#4-engines).

**FX**

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| SENDS | DIST | CHORUS | DLY | REV |
| DIST | TYPE | TONE | NOISE | DIST |
| AUTO PAN | DEPTH | RATE | SYNC | WAVE |
| BUSES | DLY (the delay's MIX) | REV (the reverb's SIZE) | CHO (the chorus's DEPTH) | SLC (the SLICER's DEPTH) |
| DELAY | TIME | FEEDBK | TONE | MIX |
| DELAY 2 | WIDE | PITCH | SPRAY | MOD |
| DELAY 3 | TYPE | PING | DRIVE | R TIME |
| REVERB | TYPE | SIZE | DAMP | PRE |
| REVERB 2 | MOD | RATE | FILT | WIDE |
| GATE (v1.1b7) | REV (the reverb's GATE) | DLY (the delay's GATE) | — | — |
| CHORUS | RATE | DEPTH | STEREO | — |
| SLICER | MODE | PAT | RATE | DEPTH |
| SLICER IN | T1 | T2 | T3 | T4 |
| SLICER IN2 | T5 | T6 | FX | — |
| SL PITCH | STEP | PITCH | LEN | QUANT |
| MASTER | CLIP | PUNCH | DUCK | REL |
| TAPE | TAPE | WOW | — | — |
| EQ | LOW | LO MID | HI MID | HIGH |

**SCL**

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| SCL | ROOT | SCALE | KEY SNAP | TRANSP |
| CHORD | CHORD | VOICING | STRUM | — |
| HARMONY | PROG | LENGTH | EXTENS | SKIP |

**GLO**

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| MIXER | LEVEL | PAN | MUTE | G.SWING |
| BUS SENDS | CHORUS | DLY | REV | — |
| PUNCH SEQ | ROW | EFFECT | LEN | RES |
| GLOBAL | BPM | G.SWING | CLOCK | TUNE |
| SYSTEM | TRACKS | LOAD | ROUTE | CPU |
| GLOBAL ENVELOPE | ATK | DEC | SUS | REL |

**ARP** (per track)

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| ARP | MODE | HITS | STEPS | OCT |
| MOD | RATE | GATE | DEST | AMT |
| *OCT+ held* | ROT | SRC | E2 | SWG |

See [The ARP](#the-arp-harmonic-euclidean-with-its-mod) in the sequencer's chapter.

**SAVE** and **HOME › TIMELINE / ARRANGE / PARTS**: see [Saving and loading](#14-saving-and-loading) and
[ARRANGE](#8-arrange-songs-parts-and-scenes).

### The layers (hold the button)

While you hold a button, the keys and the knobs change function and a map shows what each key does. Turn
**ALGORITHM** with the button held to switch between **MAP · KNOBS · STATE**. The layers:

- **EDIT**: **F3** INIT (the engine's factory sound), **G3** RECALL (the sound as stored in the part), black keys 1–8
  mute the kit's pads on a DRUM-W track. KNOB 1–4 held: the change comes back on release.
- **GLO**: black keys 1–6 mute T1–T6, the whites F3.. solo while you hold them, black keys 7–10 mute the kit's groups
  (KICK, SNARE, HAT, PERC), **F4** TAP tempo, **G4** UNDO.
- **SCL**: the keys set the root.
- **SEQ** (SEQ EDIT, from JIANT FM): the screen shows the roll (on a kit, its lanes) with the selected steps marked.
  **The selection** belongs to each track and stays until you change it: hold two or more step keys on the roll (STEP)
  and it says **SEL 5-8**; a single one clears it. With SEQ held: **KNOB 1** START, **KNOB 2** END (**A3**: MOVE and
  WIDTH), **G3** or **OCT−** ALL STEPS, **B3 … E4** bar 1 … 4. With no selection everything acts on steps 1..LEN.
  **KNOB 3** picks the **ACTION** and **KNOB 4** its amount; **OCT+** (or **D5**) does it: STRETCH (x1–x4), SQUEEZE
  (/2–/4), REPEAT (x2–x8, FILL), NUDGE, ROTATE, SHIFT (the selection moves with the notes), REVERSE, DUP, COPY, PASTE
  (OVER or INSERT), CLEAR, CLR AUTO, CLR STEP, VEL RND, NOTE RND, HUMANIZE, TRANSP, OCTAVE, THIN, INVERT, STUTTER (x2–x4),
  ARP (UP, DOWN, UP+DN, RANDOM over a chord's TIEs), MUTATE, GEN (TRACK GEN inside the selection, the genre on KNOB 4)
  and RANDOM (on a grid of 1/4 to 1/32). The note ones do not work on a kit: NOTES ONLY. **The moves** (STRETCH, NUDGE,
  ROTATE, SHIFT, TRANSP, OCTAVE) are done by KNOB 4 alone, one knob detent at a time: the card shows the turn's total
  and after 1.5 s untouched goes back to 0 (STRETCH to x1); the notes stay where you left them. A turn is one UNDO point
  (GLO + G4). Keys: **F3** CLEAR, **F4** CLR AUTO, **C5** DUP, **E5** COPY, **F5** PASTE, **G5** CLR STEP; **C#5 / D#5**
  NUDGE < / >; **F#5** undoes the last edit saying which one ("UNDO STRETCH x2 5-8") and gives the selection back;
  again, redoes it. On a DRUM-W track **G4** CLR, **A4** REV, **B4** FILL on the lane picked with blacks 1–8. **REC**
  with SEQ held: CLEAR ALL; **PLAY** while playing: RESYNC. LEN, DIV, SWING and GATE are in SEQ › PATTERN. Step keys
  held + **EDIT** clear those steps' locks.
- **REC**: CLEAR, CLICK, UNDO, REC Q, **C4** QUANT.
- **SAVE**: play and store parts live (see [ARRANGE](#playing-parts-live-save-layer)); **C5** NAME.
- **LFO** (MACRO): KNOB 1–4 are M1–M4; **F3** rolls new macro routes, **G3** clears them.
- **FX**: the punch-ins (see [Playing live](#12-playing-live)).

---

## 4. Engines

JIANT BYTE has six engines. In the PRESETS list they come in this order, in one continuous list: **DRUM-W → WAVE →
MATH → RADIO → HIVE → EXT**, and back to DRUM-W. **EDIT held + PRESETS** jumps to the first sound of the next or
previous engine.

| Engine | What it is |
| --- | --- |
| **DRUM-W** | The drum kit: eight pads, each one two wavetables A and B joined by a structure, with its envelope, its LFO, its body and its noise. |
| **WAVE** | A wavetable where each table is a formula: two oscillators A and B, POS sweeps them, WARP bends the phase, three detuned voices and a sub. |
| **MATH** | Formulas as voices: BYTE (48 bytebeats), FLOAT (48 floatbeats) and USER (a formula of your own or one the generator invents). |
| **RADIO** | (v1.7.0; RADIO since v1.8.0) A synthetic radio made of formulas, played like a sampler: you capture what plays on a white key and play it, slice it and sequence it. |
| **HIVE** | A body struck or blown by a formula, the rest of the song or a pad: bars, bells, skins, glass, wood, bytes or the strings of before. |
| **EXT** | (v1.3b7, back) An outside signal as a track: the USB audio input (AUDIO IN) or the Bluetooth devices around (SWARM). It is last in the list. |

Every synth engine has **GAIN** (EDIT › MORE, KNOB 4): from 0 to +12 dB, clean, before the level and the effects.
DRUM-W has its own in COLOR.

A formula reads the time `t` and returns a sample. **Bytebeat** works with whole numbers, 8 bits at a time: rhythm,
melody and grit come from bit shifts and logic (`t*(42&t>>10)`). **Floatbeat** works with fractions: sines, phases and
filters make tones, pads, bells and textures (`sin(w+sin(w*2)*A)`). Everything runs on a small formula machine that is
compiled on the instrument and works in fixed point, on both of the FM-1's cores.

And FORM? It is no longer an engine: its composer is now **DRONE CLAY**, a sequencer any track can turn on (see
[DRONE CLAY](#drone-clay-the-sound-you-sculpt)). An old project or user preset with a FORM track loads it as WAVE, with
its modulators in DRONE CLAY.

The pages MATH, WAVE, RADIO and HIVE share (FILTER, TONE, FOCUS, PLAY, MORE) are explained at the end of the chapter, in
[The common pages](#45-the-common-pages).

### 4.1 MATH

MATH plays formulas as voices. **WAVE** (FORMULA's KNOB 2) picks the type: **BYTE**, **FLOAT** or **USER**. The pages
change with the type.

**BYTE and FLOAT**

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| FORMULA | CHIP | WAVE | ALGO | VAR |
| MOTION | MOTION | GRIT (BYTE) / FEEDBK (FLOAT) | BEND | LOOP |
| TIME | TIME | RTRG | CAOS | SPEED |
| MORPH | ALGO | ALGO B | MORPH | — |

- **CHIP**: the resolution. BYTE: **4BIT, 4B/2** (4 bits held two samples), **8BIT, 1BIT**. FLOAT: **4BIT, 4B/2,
  FULL** (smooth, the default), **1BIT**.
- **ALGO**: the formula. BYTE: **B01–B48**; FLOAT: **F01–F48**.
- **VAR**: the formula's variable (the ones that read it change with it).
- **MOTION**: the formula's slow time (its rhythm, its phrase) as a note value of the tempo: **LIBRE** (at its own pace),
  then **1/32** up to **4** bars, straight, dotted (.) and triplets (T).
- **GRIT** (BYTE): the samples held longer, a rate reducer. **FEEDBK** (FLOAT): the output goes back into the formula's
  time, from a shine to a chaos.
- **MORPH** (v1.2b1): a second formula from the same bank (**ALGO B**) and the mix from A to B (**MORPH**; at 0 A plays
  alone, as before). On BYTE it is a simple crossfade; on FLOAT, B is computed one sample in 8 (with the line between
  them) and FEEDBK acts only on A. It uses USER's SEED B and MUTA places, which BYTE and FLOAT did not use.
- **BEND**: bends the formula's time.
- **LOOP**: locks the time in a short window that repeats with the note: the formula's long evolution becomes a tuned
  tone. With TIME on **SYNC**, the first values are musical divisions (**4 BAR, 2 BAR, 1 BAR, 1/2, 1/4, 1/8, 1/16,
  1/32**): a window of the song's time aligned with the bar; above those, the tone as always.
- **SPEED**: the tape speed, from **1/256X** to **16X**, with **1X** (as always) in the centre: it multiplies how fast `t`
  advances, so pitch and rhythm move together, on top of the note, MOTION and LOCK. To the left 8 steps an octave (8
  octaves down: at 1/256X the formula almost stops and you hear its slow evolution), to the right 16 (4 octaves up). With
  TIME on **SYNC** or **FIJO** the song's clock also goes through SPEED (in octaves, on the bar); LOOP's windows stay the
  song's. At 16X on very high notes `t` advances no more than 8 a sample.
- **RTRG** (on **TIME** and on **MORE**): **ON** (the default) starts the formula from the top on every note, so the voice
  plays in tune; with **OFF** the slow time carries on from one note to the next. It works with any TIME.

MATH's presets, in the list's order: to play, **MATH KEYS, MATH BASS, MATH PAD, MATH LEAD, MATH BELL, FLOAT PAD**;
experiments, **BYTEBEAT, BYTE VAR, BYTE BENT, BYTE TONE, FLOAT ARP**; and **INIT FLOAT**.

**USER: formulas of mixed seeds** (v1.1b12)

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| FORMULA | CHIP (up to FULL) | WAVE | SEED A (0–191) | MEZCLA (0–127) |
| USER | SEED A | SEED B (0–191) | MEZCLA | MUTA (0–127) |
| MOTION | MOTION | GRIT / FEEDBK | BEND | LOOP |

With WAVE on **USER**, each seed brings four roles:
- **RHYTHM**: gates and euclidean patterns.
- **TONE**: the waveform.
- **NOTES**: the note table and the scale.
- **SPACE**: layers of bits.

**MEZCLA** (mix) hands the roles from seed A to seed B one at a time, in an order of each pair's own. While a role
changes hands, its numbers glide and its notes change one at a time; its structure changes only at the end. With MEZCLA
at 0 only A plays; at 127, only B. **MUTA** (mutate) from 1 to 63 pushes the numbers (further the higher); from 64 to
127 it takes a role from Juan's references.

Every formula is judged before it plays, on the interface's core and never on the audio's. The silent ones, the stuck
ones, the ones with too much DC and the ones that cost too much CPU are thrown away, so a sound is never cut for CPU.
If none passes in 12 tries, a ramp plays (`t`). The same knobs always give the same formula, and the project stores the
knobs (SEED B and MUTA travel with the part). SEED A and MEZCLA are matrix destinations: an LFO on them walks through
formulas or mixes, with a short crossfade.

**OCT+** on the USER page **FIXES** (FIJAR) the formula: the one playing becomes the part's own text and plays as is,
without the knobs moving it. Another OCT+ **RELEASES** it: the knobs' formula comes back.

An earlier project loads fine, but its USER parts play with the new generator from the same SEED: it is not the formula
of before.

Not on the instrument yet (there is no room in the flash): SEED C and D and each role's owner. They are made and tested
off the instrument. FLOAT USER and RAREZA's rare shapes used FUNC's library and were retired with it (v1.4.8).

**TIME, RTRG and CAOS** (the **TIME** page, after MOTION; v1.1b11)

The formula's `t` is two clocks: its low 8 bits run at the note's speed (the pitch) and the upper ones are the slow time
(the rhythm, the phrase). **TIME** decides at what pace the slow time runs:

- **LOCK** (the default): at C4's pace, whatever the key. The key changes only the pitch; the rhythm stays the same
  across the keyboard. At C4 it sounds identical to KEY.
- **KEY** (formerly UNSYNC): at the note's pace. The key speeds up the whole formula, rhythm included (MATH as it was).
- **SYNC**: the song's clock owns the rhythm (`t >> 13`, a quarter note), the key only the pitch. With SYNC, LOOP is a
  musical division.
- **FIJO** (fixed): the song owns everything; the key only triggers.

With MOTION on a note value (1/32 .. 4), LOCK and KEY run the slow time at that value of the tempo from the note.
**RTRG** (KNOB 2) restarts the time on every note, with any TIME. **CAOS** (KNOB 3) takes any formula from as written (0)
to broken (127): stretches of time folded, jumped, fed back; live, the **CAOS MAX** punch-in puts every formula at
CAOS 127 while you hold it.

Factory presets and new sounds load LOCK. Projects and sounds saved before v1.1b11 load as they were (KEY, SYNC or FIJO)
and sound the same. A LOCK saved and opened on an earlier firmware reads as KEY: the same at C4. The generator puts SYNC
on its MATH parts. CAOS stays on WAVE parts (FRAMES page).

### 4.2 RADIO: the radio of formulas

(v1.7.0, then named ALIEN; RADIO since v1.8.0.) RADIO is a **synthetic radio**: it does not write into other tracks,
it **sounds inside its own part**, made of formulas on MATH's machine (the formula references ported element by
element: a kick of a swept sine, a snare of noise and a tone, hats of squares and noise, basses, leads, pads, the cubic
sidechain). And you play it **like a sampler**.

**The radio** (page **RADIO**: **DIAL**, **BAND**, **LEN**, **MODE**):

- **DIAL** tunes the station (87.5 to 113.0). Each station is a song and a seed: its character stays (its song, its
  timbre), but what it plays is always new: every time you turn the radio on, a new run of plays starts that does not
  repeat. Turning the dial, the static comes over it and the station comes in in the middle of a song, as on a real
  radio.
- **BAND**: **OFF** (the radio silent; the captures keep playing), **ALL** (every song round the dial) or a band:
  **CHILL**, **DUSTY**, **BREAKS**, **CLUB**, **RETRO**, **GLITCH** (a handful of songs each).
- **The songs** (18, by the name the screen shows): **REF06**, **REF01** and **REF02** (the three references ported
  whole), **BOOMBP**, **LOFI**, **TRAP**, **DNB**, **JUNGLE**, **DUBSTP**, **UKG**, **HOUSE**, **TECHNO**, **ELECTR**,
  **SYNTHW**, **CITYPP**, **IDM**, **BRKCOR** and **AMBDUB**. Each station gives its song a timbre of its own (the snare's
  and the hats' settings, the bass, lead and pad on a band-limited wave), and each play varies only in safe ways: the
  key a few semitones, the tempo a few BPM, a pattern of the song's family, fills, which roles play in each section.
- **Each play has a form**: 3 to 8 sections (INTRO, VERSE, HOOK, BREAK, BUILD, DROP, BRIDGE, OUTRO) of 8 or 16 bars (a
  break or a build 4 or 8), with roles coming in and out. Between plays: a cut, a fade, static or an interlude.
- **The tempo is the project's** (at x1/2, x1 or x2, whichever is nearest the song's), so what you capture fits your
  sequence. **The key** is the project's too, with HARM on FOLLOW (below).
- **LEN**: a capture's length (**BEAT**, **1 BAR**, **2 BAR**, **4 BAR**). **MODE**: **GATE** (the capture stops when you
  let go) or **1SHOT** (it plays to its end).

**Capturing and playing** (the keys of the selected RADIO part):

- **OCT+ held + a white**: captures what is playing into that white (16 places), from the start of its beat or its bar.
  It keeps no audio: it keeps where the radio was (12 bytes: the station, the song, the bar, the step, the length), and
  since the formulas are deterministic the capture sounds **the same, bit for bit, every time**. **OCT− held + a white**
  erases it.
- **A white** plays its capture as a **voice** of the part, from its start: **it does not restart the song, the radio
  or the transport, nor touch the other tracks**. One capture plays at a time: a new one cuts the one before with a fade
  of about a millisecond.
- **CHOP** page (**SLOT**, **SLICES**, **PITCH**, **LEVEL**): SLOT picks the capture you edit; **SLICES 4 / 8** cuts the
  captures into slices on consecutive whites (SLOT's first), like a breaks sampler; **SLICES PITCH** plays SLOT's
  capture on every key, transposed from C3 (higher is faster, like tape); **PITCH** transposes it ±24 semitones;
  **LEVEL** its volume.
- **Sequencing**: with **REC** (live or step by step) the whites are recorded as notes: which capture or slice, on which
  step, with its length and velocity. **Never a TIE.** Then they are edited, moved, ratcheted, given chance and micro
  timing like any note.

**CAPTURE** (v1.9.1; **START**, **STEP**, **LENGTH**, **SLOT**): a loop of the station's song chosen by hand. Opening
the page puts START on the bar the radio is playing and STEP on 1; **START** is the song's bar, **STEP** the sixteenth
(1–16), **LENGTH** from **1/16** to **8 BAR** (1/16, 1/8, 1/4, 1/2, 1 BAR, 2 BAR, 4 BAR, 8 BAR). The panel shows the
station and where it plays (**LIVE 5.1**), the song as a strip with its sections, the loop lit and the playhead, the
loop's bounds large, and what a key does: **WHITE: STORE IN 3** (a white stores the loop in SLOT and plays it) and
**BLACK: LISTEN** (a black plays it without storing it). While a capture plays on this page the radio fades out, so you
hear it alone. With BAND on OFF it says **BAND ON TO CAPTURE**. OCT+ held + a white still captures as always.

**HARM** (v1.9.1): **FOLLOW** (the default) plays the station in the project's key (SCL's ROOT and SCALE); **FREE**
lets each song keep its own key. The panel says FOLLOW or FREE large, the key it follows (**PROJECT D MIN**) or **EACH
SONG ITS OWN KEY**, and the key the station plays in now (**TECHNO IN A**). It is saved with the project. With SLICES
PITCH and FOLLOW, the capture as it was sits on the project's root nearest C3.

**The panel**: the station (its song and its number on the dial, **TECHNO 12**, or **RADIO OFF**), the section and the
bar playing (**TUNING** while it tunes), the radio's **TERRAIN**, and the 16 captures as pads (filled if they hold
something, lit while they play, SLOT framed). Turning the dial: **GLITCH**; on CHOP, the capture as a cloud of dots
(**VOXEL**).

Good to know: only one RADIO part plays at a time (the first one); a RADIO track has no ARP (the button says **RADIO:
NO ARP**); MUTE silences the radio and its captures; the captures are saved with the project (an earlier firmware
ignores them). Leaving the part (another engine, a sound, a project) lets every note go.

### 4.3 WAVE

WAVE is a wavetable like the software wavetable synths, but each table is drawn by an equation. **POS** sweeps the
"frames" the formula draws. WAVE draws each formula once into a table of 128 points (and redraws it bit by bit when you
move POS), and every voice of the track reads it: it sounds the same as the written formula and costs much less. BITS,
STEP and NOISE, CAOS and a single-voice track still compute the exact formula.

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| WAVE | A | POS | WARP | AMT |
| OSC B | B | MIX | DETUNE | SUB |
| UNISON | VOICES (AUTO, 1–7, n OCT, n 5TH) | WIDTH | BLEND | DETUNE (how far apart) |
| FRAMES | FRAMES (SMOOTH, STEP, SEQ, SEQ ST) | RATE (of WSEQ) | CAOS | — |
| WSEQ | — | FRAME (the step's) | LEN | GLIDE |

- **A** and **B**: each oscillator's table, one of sixteen formulas:

  | Name | What POS does |
  | --- | --- |
  | **SINE** | a pure sine |
  | **FM2** | a 2:1 modulator, POS its index |
  | **FMR** | the ratio and the index rise with POS |
  | **TRISY** | a triangle synced upward |
  | **SAWSQ** | from saw to square |
  | **DRIVE** | a saturated sine |
  | **RING** | ring-modulated with a partial |
  | **FOLD** | folded |
  | **ODD** | the odd partials grow |
  | **PULSE** | POS the pulse width |
  | **STEP** | a stepped sine, fewer steps downward |
  | **BITS** | the phase's byte XOR POS's |
  | **FORMT** | a sine synced in a window |
  | **NOISE** | a cycle of noise, finer upward |
  | **SINTR** | from sine to a triangle an octave up |
  | **SATUR** | two partials in phase, saturated |

- **POS**: the position (the formula's variable A). It is also the matrix's **SHP** destination.
- **WARP**: how the phase is bent before the formula: **OFF, SYNC, BEND, MIRROR, QUANT, FM** (B inside A's phase), or
  the spectrum: **SMEAR** (each harmonic spills into the ones above), **SKEW** (the harmonics stretched upward),
  **SHEPRD** (six octaves under a bell: raising POS never ends), **DISPRS** (each harmonic rotated). **AMT** is its
  amount. Two WARPs are whole voices, from the references: **XOR3** (three phases, two of them jumping an octave every
  two sixteenths, through an XOR shaper and a low-pass that falls on every sixteenth) and **OCT3** (three squares an
  octave apart with vibrato, each falling with its own time); A, B, MIX, DETUNE and SUB do not touch them.
- **MIX**: from A to B.
- **DETUNE**: at 0 one voice; going up, three voices spread around the note.
- **SUB**: a sine an octave down.
- **FRAMES**: the formula is drawn into up to eight frames along POS and read between them sample by sample: the LFO,
  the envelope, the matrix or WSEQ move POS without redrawing anything. **STEP** jumps to the nearest frame; **SEQ**
  plays **WSEQ**'s sequence (the STEP MOD's steps as frames, with its LEN and GLIDE).
- **UNISON**: up to seven voices spread (**AUTO**: one with DETUNE at 0, otherwise three), in octaves (**n OCT**, like a
  SHIMMER) or in fifths (**n 5TH**); **WIDTH** opens them in the stereo, **BLEND** takes out the centre one. The level
  stays the same with any number.

WAVE's presets: **INIT WAVE, FM KEYS, SAW PAD, SYNC LEAD, SUB BASS, BIT TABLE, FM BELL, FORMANT, REESE, ACID BASS, FM
GROWL, 808 BOOM, WOBBLE, SWEEP PAD, MORPH PAD, GLASS PAD, PWM STRNG, SUPERSAW, SHIMMER, DARK DRONE, FM PLUCK, METAL PLK,
YAH LEAD, CHIME, NOISE RISE, SHEPARD, PPG STEP, WAVE SEQ, HYPER SAW**.

### 4.4 DRUM-W

DRUM-W is BYTE's drum kit: eight pads, **BD SD CP CH OH TM RS CB** (kick, snare, clap, closed hat, open hat, tom, rim,
cowbell). Each pad is two **wavetables** (WAVE's same sixteen formulas), **A** and **B**, joined by a structure, with an
envelope and an LFO that move the position, a body (tuning and sweep) and a filtered noise.

**The kits**: DRUM-W (the default), 909 CLUB, 808 BOOM, LOFI DUST, INDUSTRIAL, ACOUSTIC, DUB ROOTS, TECHNO RAW, BREAKS,
HIP HOP, LATIN PERC, FLOAT KIT and (v1.8.1) **REF KIT** (below). Loading one loads the whole kit into the part. There is **one kit per part**, shared
by every DRUM-W track: if another track plays DRUM-W, walking kits on a different track leaves it as it is ("KIT OF T4
KEPT").

The pages come in three groups: **PLAY** (the whole kit), **PAD** (one pad: KNOB 1 picks it) and **KIT**.

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| PLAY | WT POS | MORPH | DECAY | STRIKE |
| WAVE | PAD | TABLE A | POS | TABLE B |
| SHAPE | PAD | STRUCT | AMOUNT | RATIO |
| MOVE | PAD | ENV | DECAY | LFO |
| BODY | PAD (with its side A / B) | PITCH | SWEEP | DECAY |
| NOISE | PAD | NOISE | CUTOFF | TYPE |
| COLOR | ATTACK | FOLD | GAIN | CUTOFF |
| MIX | PAD | LEVEL | STEREO | METAL |
| SEND | PAD | BUS (OFF, CHO, DLY, REV) | AMOUNT | TONE (the kit's tone) |
| SNARE | BODY | TUNE | WIRES | LENGTH |
| KICK | CLICK | DRIVE | PART | DUCK |
| CURVE | SWEEP | SNAP | METAL | CUBE |

- **PLAY**: knobs for the whole kit while it plays. **WT POS** (v1.2b1, formerly FEEDBK) moves every pad's place in its
  tables at once (and its side B's), folding at the table's end; at 0 the kit sounds as designed. It is a matrix
  destination. **MORPH** takes each pad from its side A to its side B.
- **WAVE**: the pad's two tables and where its position is (**POS**). Each factory kit also brings its own **tone** (how
  far it moves the positions and brightens the noise of every pad), fixed and saved with the kit in the project: before,
  PLAY's WAVE knob moved it, and it sounded like a slow FM over the tuning (see below).
- **SHAPE**: how A and B are joined: **STRUCT** **MIX, FM, RING, SYNC** or **FOLD**; **AMOUNT** how much; **RATIO** B's
  ratio (1/2 to 8).
- **MOVE**: the envelope that moves the position on the hit (**ENV**, its **DECAY**) and an **LFO**.
- **BODY**: the tuning, the sweep (**SWEEP**) and the decay of the side you are editing.
- **NOISE**: the noise, its cutoff and its **TYPE** (white, pink, brown, violet or resonant, with an HP, BP or LP filter).
- **COLOR**: the whole kit: **ATTACK** (an ADSR's rise), **FOLD**, **GAIN** (from clean to +12 dB) and **CUTOFF**.
- **MIX**: the pad's level, the kit's stereo and **METAL**, a band-pass on the metals.
- **SNARE**: the snare's body (**BODY**, its tuning **TUNE**) and its wires (**WIRES**, **LENGTH**). At 0 the snare sounds
  as before.
- **KICK**: **CLICK** (a burst of noise at the start) and **DRIVE**; **PART** and **DUCK** choose how much each part pumps
  with the kick (**MASTER**: the master's DUCK).
- **CURVE**: the references' laws in place of the pad, each knob how much: **SWEEP** the kick (a sine falling
  hyperbolically; on the kick, PMOD is the sweep's rate), **SNAP** the snare, **METAL** the hats (six squares), **CUBE**
  the master's ducking. At 0 (OFF) the kit sounds as before.

**REF KIT and the RADIO's voices** (v1.8.1). On **WAVE**, **TABLE A** goes past the tables (WAVE's sixteen formulas and
the user tables) to ten more: the RADIO's drum voices, **KICK06**, **SNR06**, **HATC06**, **HATO06** (REF06's),
**KICK01**, **SNR01**, **HAT01** (REF01's), **KICK02**, **SNR02**, **HAT02** (REF02's). A pad on one of them plays that
voice as the radio plays it, bit for bit with TUNE, DECAY and COLOR at 0; its knobs become **VOICE**, **TUNE** and
**COLOR** on WAVE, **TUNE** and **DECAY** on BODY, **COLOR** on NOISE (SHAPE and MOVE have none). Level, velocity,
sends, choke and rolls work as on any pad. The **REF KIT** preset puts these voices on the eight pads; it is not among
the kits PROGRAM CHANGE and the generators pick. Old projects sound as they did.

The PLAY page draws the kit as a radar: each pad a sector with its table, and the one playing lights up. (v1.8.1)
DRUM-W's pages are drawn in violet, at rest each piece of the kit in its colour on the heat ramp.

**Mutes**: GLO held + black keys 7–10 mute the groups KICK, SNARE, HAT, PERC; EDIT held + black keys 1–8 mute each pad.
**EDIT + SELECT** dices the kit. **EDIT + F3** (INIT) brings back the factory kit.

The formulas' white punch-ins (HALF, WOBBLE, REPEAT, STEP, BITS, MIRROR, SCRAMBLE) act on DRUM-W too: they change how
the steps are walked and on release they come back in time.

The kit is saved with each part of the project, not with the user presets.

**FEEDBK in place of WAVE.** Up to 1.0, PLAY's first knob was **WAVE**: it moved every pad's place in its tables and the
noise's cutoff at once. Since several tables are phase or sync ones (FM2, FMR, TRISY, FORMT, RING), moving in them
changes the modulation index and which partial dominates (on the kick, from ~40 to ~130 Hz; on the tom, from ~140 to
~690 Hz), and on the pads with band-pass or resonant noise (snare, rim) moving the cutoff is moving a tuned peak: all of
that was heard as a slow FM over the pitch on every pad. Now that knob is **FEEDBK** and the place stays where the kit
put it. An earlier project opens sounding the same: the WAVE its DRUM-W track had becomes the kit's tone and FEEDBK
starts at 0. An earlier DRUM-W user preset loads with FEEDBK at 0. Since v1.2b1 that knob is **WT POS**: a project's
FEEDBK value is read as WT POS. The **SEND** page is back: each pad's send (BUS and AMOUNT) and, on KNOB 4, the kit's
**TONE**.

### 4.5 The common pages

They apply to MATH, WAVE, RADIO and HIVE. EDIT's groups are **SOUND** (the engine's pages), **TONE** (FILTER, TONE), **FOCUS**
and **PLAY** (PLAY, MORE).

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| FILTER | TYPE | CUT | RES | IMAGE |
| TONE | KEY TRK | CRUSH | LIFE | — |
| FOCUS | the parameter (E1–E8) | its value | SRC (the matrix slot aimed at it) | AMT |
| PLAY | POLY | GLIDE | UNISON | VEL |
| MORE (MATH) | RTRG | GL MODE | UNISON | GAIN |
| MORE (WAVE, HIVE) | VOICES | — | — | GAIN |

**FILTER**: **TYPE** LP, HP, BP, **COMB**, **COMB-** (comb filters tuned to the note: CUT moves them, RES is how much
they ring; COMB metallic, COMB- hollow, of odd harmonics) or **LP24** (a 24 dB/oct low-pass); **CUT**; **RES**; **IMAGE**
(the voices spread across the stereo).

**TONE**: **KEY TRK** (the cutoff follows the note, 0–100 %; one step past 100 %, **NOTE**: the cutoff falls on the
note's semitone and the resonance's peak on it), **CRUSH** (the track's bit reducer) and **LIFE** (this track's LIFE,
see [LIFE](#5-life)).

**FOCUS**: one engine parameter large, with its thermal bar and how much the matrix moves it; below, all eight with
their bars. **KNOB 1** picks it, **KNOB 2** sets it, **KNOB 3** the source of the matrix slot aimed at it (raising it
from OFF takes a free slot), **KNOB 4** the AMT.

**PLAY**: **POLY** (POLY, MONO, LEG, UNI, DRONE), **GLIDE**, **UNISON** (how far UNI's voices spread) and **VEL** (how
much velocity reaches the sound: 0 % plays everything even). **DRONE** lets the note ring when you release it; the next
one glides there. To turn it off, play alone again the key of a note that is ringing, or MUTE.

**MORE**: on MATH **RTRG** and **GL MODE** (RATE or TIME: how the glide is measured); on WAVE and HIVE **VOICES** (how
many voices the track may use, 1–8: fewer voices, less CPU). On all of them, **GAIN** (KNOB 4): from 0 to +12 dB, clean,
into the soft knee; it does not distort.

### 4.6 HIVE

HIVE is **a body that something BYTE makes strikes or blows** (v1.4.6: the new engine, the research's CUERPO,
"body"; the strings of before are one of its materials). The **source** is a MATH formula (B01..B48), **the other
tracks' sound** (the song plays it) or a **pad of the DRUM-W kit**; the **body** is twelve resonant modes (DRUM-W's
two-mode snare body taken to twelve), each at its ratio of the note, or HIVE's **strings**. Each voice has its body (up
to 4 voices); the strings belong to the part: the keys you hold tune them.

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| BODY | MATERIAL | DECAY | BRIGHT | STIFF |
| STRIKE | SOURCE | FORMULA / LISTEN / PAD | GRAIN / LEVEL / PITCH | LENGTH |
| TOUCH | PLACE | SPREAD | BITE | VAR / TUNE |
| MOTION | RATE (the LFO's) | SHAPE (LFO DEST) | FILTER (LFO DEST) | FILTER (ENV DEST) |

On HOME the four HIVE knobs are **MATERIAL, DECAY, BRIGHT, PLACE**.

- **MATERIAL**: what the body is made of. **BAR** (a free bar: 1, 2.76, 5.40...: gamelan, glockenspiel), **BELL** (a
  bell: the hum an octave down, the minor third), **SKIN** (a membrane: tom, timpani, tuned kick), **PLATE** (a plate),
  **GLASS** (a glass bowl: long, even), **WOOD** (wood: marimba, the highs die fast), **BYTES** (the modes' ratios are
  **the formula's bytes**: every formula and every VAR is another instrument) and **STRNG** (HIVE's four strings: see
  below).
- **DECAY**: how long the body rings (60 dB), from 30 ms to about 30 s, by the material (the bell and the glass twice as
  long, the skin and the wood half). On STRNG it is the one of before: the same across the keyboard and past 100
  **SELF**, they sustain themselves.
- **BRIGHT**: the strike's hardness (from felt to steel) and how much faster the upper modes die. On STRNG, TONE.
- **STIFF**: stretches the upper modes (from tuned to metallic, inharmonic). On STRNG, the one of before.
- **SOURCE**: **MATH** (a formula), **TRACK** (the other tracks, the block before: what a formula reads as O1..O6) or
  **PAD** (a pad of the kit, as DRUM-W plays it).
- **FORMULA** (MATH): B01..B48, MATH BYTE's, compiled as MATH compiles them (when you change it, the strike waits a
  block, 1.5 ms, for it to be ready). **LISTEN** (TRACK): **ALL**, **DRUMS** (the DRUM-W parts) or **T1..T6**. It never
  listens to itself, nor to another HIVE that listens (no feedback). **PAD** (PAD): KICK, SNARE, CLAP, HAT C, HAT O, TOM,
  RIM, BELL.
- **GRAIN** (MATH): the formula's speed, from 500 Hz to 122 kHz (8 kHz in the middle). **LEVEL** (TRACK): how much comes
  in. **PITCH** (PAD): the pad's pitch.
- **LENGTH**: the strike, from half a millisecond to 120 ms (the same energy at any length). Past **96, BLOW**: the source
  blows (or bows) while the key is down, harder going up, and the strike fades out: at 127, the blow alone. With TRACK,
  at 127 the body resonates with the song while you hold.
- **PLACE**: where it is struck: the modes with a node there sound less (at the edge bright, in the middle hollow). On
  STRNG, the one of before.
- **SPREAD**: detunes the modes (beating, from a bell to a choir of metals). On STRNG, SWARM: up to half it detunes the
  strings, past half each one moves its pair's length (from a beat to a howl).
- **BITE**: the body saturated (x1 to x8): denser and louder, from a tom to a gabber hit. On STRNG, inside the loop.
- **VAR**: the formula's variable (B17..B31, B43..B48 use it) and, on BYTES, another instrument. **TUNE** (STRNG): the
  pairs' tuning: **5+9**, **UNI**, **4+8**, **OCT**, **MIN7**, **MAJ7**, **TRI**, **SUB**.
- **MOTION**: the track's LFO (RATE, and LFO DEST's depth on SHAPE and on FILTER) and ENV DEST on FILTER. SHAPE moves
  SPREAD; FILTER (CUT) moves BRIGHT (on the bodies, the strike's hardness).

Velocity is the strike's force. All eight knobs are matrix destinations, with no jumps when they move. The panel shows
the modes as bars, each one in its place over the note (the whole material from one edge to the other), as tall as they
sound, with a line as long as DECAY; at the top the source (the formula, the tracks it listens to or the pad) and the
material with its modes. With STRNG it is the four strings at TUNE's intervals.

Presets: **GAMELAN, MARIMBA, CAMPANA** (bell), **VIDRIO** (a blown glass bowl), **SIMPATIA** (the strings the song
plays: hold a chord and the kick and the hats come out tuned in it), **ARCO** (bowed strings, a drone on DRONE),
**KOTO**, **PIEL 808** (a skin struck by the kit's KICK: a tuned kick), **BAJO CUERPO** (a blown skin that undulates with
the LFO), **METAL ROTO**, **CHAPA** (a bar struck by the kit's SNARE, all BITE) and **BYTES**. GEN uses HIVE in about one
song in four, for a pad or a texture (VIDRIO, ARCO or SIMPATIA by the genre), with SPREAD by COMPLEX and the delay send
by the genre's space.

**Projects and sounds from before v1.4.6** (the strings, v1.1b9 to v1.4.5) open as **STRNG** with the nearest sound:
DECAY, SWARM (SPREAD), STIFF, TONE (BRIGHT), PLACE and BITE stay the same; TUNE the same; **STRIKE** becomes a formula, a
GRAIN and a LENGTH (PLUCK: B02, GRIT: B10, KNOCK and NOISE: B06 short, FELT: B08 slow, PULSE: B02 and a little blown,
RAIN: B07 blown, NONE: B06 blown); **BOW** becomes BLOW (LENGTH 96 and up); **HOLD ON** becomes the track's **DRONE**
voice (STOP, MUTE or PANIC release it, as before); **BLOOM** becomes the track's delay send (TIME stays in the delay). A
project or a sound saved with v1.4.6 carries a mark and opens as is.

The name it shows (the sound plays with its own converted values):

| Before | Now | Before | Now | Before | Now |
|---|---|---|---|---|---|
| DRONE QUINTA | ARCO | CHELO | ARCO | ABISMO | ARCO |
| VIDRIO | VIDRIO | COLMENA | SIMPATIA | PLACA | METAL ROTO |
| KOTO | KOTO | AULLIDO | ARCO | SITAR | KOTO |
| CAMPANA | CAMPANA | TANPURA | KOTO | LLUVIA | SIMPATIA |

### 4.7 EXT: AUDIO IN and SWARM

EXT came back in v1.3b7 (from 0.16 to v1.3b3 it was not there: an EXT track played as MATH). It is the usual engine 15:
**an old project with EXT tracks opens and sounds as EXT**, with its values. It is last in PRESETS (after HIVE) and in
PROGRAM CHANGE's order (the other engines' numbers do not change).

**AUDIO IN.** The FM-1 has no analog line input: its input is the USB audio one. Two ways:

- **From a computer**: MENU › SYSTEM › USB on **IN+OUT** (or **STEMS+IN**). What the computer plays to the FM-1 comes
  in there (44.1 kHz stereo).
- **A class-compliant audio interface** on the USB port: MENU › SYSTEM › USB on **HOST** (the same one used for a USB-MIDI
  keyboard). A line source, a microphone or a synth come in through the interface.

Without an EXT track, what comes in over USB IN+OUT is mixed into the last live track, as before. With an EXT track the
input goes only to it and passes through its whole chain: FILTER, DIST, LEVEL, PAN, the sends, the mutes and the matrix.

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| EDIT 1 (INPUT) | SOURCE: IN 1, IN 2, 1+2, STEREO, SWARM | GAIN (64 = 0 dB, 127 = +12 dB) | GATE (a noise gate) | MODE: THRU / KEYS |
| EDIT 2 (COLOR) | WIDTH (STEREO's width) | RING (with KEYS: multiplies by a sine at the note's pitch) | BITS | RATE (held samples: 1 .. 32) |

- **THRU**: plays all the time. **KEYS**: only while a note plays, with its envelope (ATK DEC SUS REL); the sequencer's
  steps open and close it: a trance gate. Two EXT tracks can take IN 1 and IN 2 each.
- The matrix's **FOLLOW** source (LFO › MATRIX) is the input's envelope: the input can open another track's filter, move
  a send, etc.
- In EDIT, the screen shows the input's two meters (lit the ones SOURCE takes), the GATE's line and FOLLOW in the
  middle.
- Presets: IN 1, IN 2, IN 1+2, STEREO IN, MIC GATE, SPACE IN, TRANCE GATE, RING IN, CRUSH IN.

**SWARM** (SOURCE on SWARM). A drone made of the surroundings: with MENU › SYSTEM › BLUETOOTH on **AIR** (the scanner),
every device heard around (phones, watches, headphones, computers) is a voice, eight at most. Its note comes from its
address (in the track's ROOT / SCALE), its volume from its signal, each advertisement is a hit on the tempo's grid, and
each family (Apple, Microsoft, Google / Samsung / watches) has its timbre. On top plays a **lead voice** whose melody
follows the closeness: with a phone connected on ON, PROX; otherwise, the nearest device. With nobody around the FM-1's
own clocks play: SWARM is never silent.

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| EDIT 1 | SOURCE | PLUCK (0 drone .. a hit on every advertisement) | FM (the device's bytes as a modulator) | MODE: THRU / KEYS (the keys transpose it and open it) / >T1 .. >T6 |
| EDIT 2 | IMAGE (each hit in the pan) | DRIFT (each hit bends the pitch) | OCTAVE (octaves; past half, scale degrees) | CHAOS (the ceiling of the cross modulation, the fold and the ring) |
| SWARM | SIDE: FAR / NEAR | RATE (1/1 .. 1/32) | MOVE (pedal, neighbours, arpeggio, leaps) | TONE |
| SWARM 2 | SIDE | NOISE | MOD | NOW (where the mix is FAR .. NEAR, and who gives it: PROX, AIR or SELF) |

(v1.5.1, as in JIANT FM) **MODE >T1 .. >T6**: the swarm plays that track's engine (a MATH track, for example) and its
own voices go quiet. Each device's hit on the grid is a note on that track (its address's, with OCTAVE's walk; on a
DRUM track, a pad), with its level as the velocity and PLUCK's length (2.5 steps .. half a step); the lead voice too. One
note per voice (nine at most, fewer if the track has fewer voices). Picking SWARM's own track is like THRU. Back to THRU
/ KEYS, or if the track leaves SWARM, the notes are let go.

FAR and NEAR are two states, like a sound's A / B: the closeness mixes them. The more devices, the deeper the modulation
(CHAOS is the ceiling). Presets: SWARM, SWARM PLUCK, SWARM CHOIR. SWARM and a USB input can play at the same time on two
tracks.

**CPU.** An EXT track with the input on THRU costs ~1 % of a core; SWARM with six devices ~13 % (nine FM voices a
sample). Without an EXT track, none of this runs.

**In the emulator**: under the panel, **EXT: AUDIO IN and SWARM**: the computer's microphone or line input (the browser
asks for permission), or a test signal (a sawtooth on the left, a square on the right, a quarter of a second on and one
off), and a simulated Bluetooth swarm (three devices that come near and go away; the slider sets the first one's
closeness).

---

## 5. LIFE

LIFE makes **the tracks move each other** with their sound: each track changes with what the others play. It is
**JIANT FM**'s LIFE (since BYTE v1.3b6): four knobs with clear names, all at 0 by default, and each one can be heard on
its own. It is not an effect on top of the mix: it moves each track's filter, timbre, pan and sends, block by block, and
then gives them back as they were. The sounds, the presets and the projects are never rewritten.

### HOME › LIFE

It is HOME's first page (press HOME from MACROS until it wraps around, or SELECT to the left).

| Knob | Control | What it does |
| --- | --- | --- |
| **KNOB 1** | **FILTER** | Each track's filter moves with the others: the others' notes move it one way, a kit's (DRUM-W) hits the other. With the filter open (as on almost every BYTE sound) the other notes close it and the hits open it; with the filter closed, the other way round. On MATH, FUNC, DRUM-F and HIVE it is the voices' filter; on WAVE and DRUM-W, the track's CUTOFF. |
| **KNOB 2** | **TIMBRE** | Each track's timbre moves with the others. On the formulas (MATH, WAVE) it is BYTE's **formula exchange**: a voice takes numbers, waveform fragments and phase (LINK) from the other notes sounding at the same time. On DRUM-W it moves the kit's COLOR; on HIVE, its shape. |
| **KNOB 3** | **STEREO** | Each track moves across the stereo pushed by its neighbours' sound (the louder they play, the further), one each way, swaying to the rhythm the one before sets. In silence it goes back to its PAN. |
| **KNOB 4** | **FX** | Each track's sends to the **REVERB** and the **DELAY** breathe with the others. |

**All at 0 is off, bit for bit**, and costs no CPU. Up to 60 each knob grows evenly; from 60 to 100 it curves and at 100
it reaches about 2.5 times more: **at 100 it is extreme**. When you turn a knob the footer says it whole, for example
**LIFE STEREO 40 %**.

### Who moves whom

- The tracks form a **ring** (the ones not muted, in order; the last one goes back to the first). Each track is moved
  mostly by **the one before** in the ring (four times more than the others); with two tracks, each one by the other.
- A **kit's hits** (DRUM-W) push one way and the other tracks' **notes** the other.
- With **a single track playing** there is nobody to move it: FILTER, STEREO and FX do nothing. TIMBRE can still exchange
  between notes of the same track (a chord).
- Mute and solo take the track out of the ring.

The screen says **LIFE** large with **ON** or **OFF** below, and draws a line from each track to the one it moves,
brighter and thicker the louder the mover plays (TIMBRE's, between the notes being exchanged). At the top right, how many
lines there are.

### Each track's LIFE

**EDIT › TONE, KNOB 3** is the track's own LIFE, 0–100 % (100 by default): how much LIFE moves it (all four knobs). At 0
the track is out: it is not moved (and on TIMBRE it does not give either). In the matrix, **LIFE** is a source (the
track's breath), **BEING** another (its height on the LIFE page) and **LIFE** a destination (the track's LIFE, added);
DRONE CLAY has it as a destination too.

### To hear it

1. Play two or three tracks at once: a kit, a MATH bass and a WAVE pad, for example.
2. HOME › LIFE: raise **FILTER** to 30–50. The kit's hits open the bass's filter and the pad closes it.
3. Raise **STEREO**: each track moves to one side when the others play.
4. **TIMBRE** changes the formulas that play together; **FX** makes the reverb and the delay breathe.
5. Mute a track to hear what it was bringing.

### Good to know

- **The generator always starts with LIFE at 0**, in all its forms (LOOP, PARTS, SONG, MY LOOP).
- LIFE is saved with the project (the four knobs and each track's LIFE).
- **Old projects** (up to v1.3b3, the LIFE of before: LIFE NUM FRAG LINK): their LIFE opens as **TIMBRE** (it was the
  formula exchange), FILTER, STEREO and FX at 0, and each track's LIFE as it was. NUM, FRAG and LINK stay at their
  factory balance (65, 60, 40); a project with all three at 0 (LIFE did nothing) opens off. An earlier firmware opens a
  new project with LIFE off.
- **LIFE MAX** (FX held + **A#4**) puts all four at 100 % while you hold it (and TIMBRE's exchange with NUM, FRAG and
  LINK at 100 %), without saving it.
- Under heavy load, the protection takes TIMBRE's exchange away from every track but the selected one (with a glide) and
  gives it back about 2 s after things calm down. See [CPU and performance](#17-cpu-and-performance).

---

## 6. The generator

There are two generators: the **IDEAS** of HOME (v1.4.8), a loop at random on every track, and **TRACK GEN**, which
writes only the selected track. (v1.4.2: the GEN screen, its pieces, FORM, MY LOOP and RESOUND are gone; v1.6.0: ALIEN
WRITE is gone too. GEN's parts remain in SEQ + SELECT and TRACK GEN.) For songs that play by themselves, put a track on
[RADIO](#42-radio-the-radio-of-formulas) and capture what you like.

### IDEAS: the mini generator on HOME

(v1.4.8) On HOME, **hold OCT+** for half a second: BYTE throws an idea on every track that is not muted. A card names
it, for example **IDEA 03** and below **124 BPM  D DORIAN**. OCT+ held again: another idea. **OCT− held** goes back to
the one before exactly as it was (the last eight); before the first, to the music you had before you started (it is
**UNDO**'s point: GLO + G4 brings it back too). OCT+ and OCT− **tapped** still move the octave (on release).

- **T1** the bass, **T2** the drums, **T3–T5** the chords, the melody and the arpeggio (in an order that changes with
  each idea), **T6** the percussion (with MENU › TRACKS 6).
- **The drums**: a **DRUM-W** factory kit; each lane a **SEQ › EUCLID** rhythm (its own HITS, STEPS and ROTATE: the
  kick, the backbeat, the hats, and sometimes clap, tom, rim and bell over 6, 8, 12 or 16 steps), with ACCENT, GHOST,
  RATCHET and VARY at random.
- **The melodic tracks**: EUCLID's **ROLE** (BASS, CHORDS, MELODY, ARP) in one shared key and harmony: the progression of
  **SCL › HARMONY** (the genre's, if the mode takes it) moves them all together.
- **The sounds**: for each role, an engine and a preset that suit it (**WAVE**, **MATH** or **HIVE**; never EXT or
  RADIO), with GEN's mix and OTT so it does not clip. The tempo, within the genre's range (with MENU › CONTROL › BPM LOCK
  on, it keeps yours).
- **Muted tracks are left alone**: their part, their sound, their OTT and, if it is a drum track, the kit. If a muted
  melodic track has a scale (SCL), the new idea is in its key: mute what you like and throw the rest again.
- Everything comes from one seed: the same idea, with the same tracks muted, comes out the same byte for byte. The
  settings stay in each track's **SEQ › EUCLID**, to keep turning from there.
- If it is playing, the transport stops, the idea is written and it plays again from the top. With a song running (SONG
  rows) it does not throw: stop first.

### TRACK GEN: one track (SEQ › TRACK GEN)

SEQ's last page writes the selected track's pattern with the generator's rules, without touching the others.

| KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- |
| **GENRE** | **SEED** | **ROLE** (BASS, CHORDS, LEAD, ARP) or, on a DRUM-W track, **COMPLEX** | **ENERGY** |

**OCT+** writes the track. It respects the song's key and the drum track's kick. It does not work with a song playing
(**STOP SONG TO EDIT**).

---

## 7. The sequencer

Each track has its own **64-step** pattern with its length (LEN), division (DIV), swing and gate, so patterns of
different lengths turn against each other. Besides the steps, each track can have
[DRONE CLAY](#drone-clay-the-sound-you-sculpt), a drone that sculpts itself.

**The clock is exact.** The tempo lands right and every division sits on one grid: tracks with different DIVs, the click
and the MIDI clock out never drift apart (zero samples after ten minutes). Each track's place comes from the transport,
so if you change LEN, DIV, EUCLID's STEPS or the swing while it plays, the track is back in phase at the next step.
**RESYNC**: **SEQ held + PLAY** while playing takes every track to step 1 on the next bar.

**The ARP on the grid.** While playing (or in the count-in), an arpeggio's first step waits for its RATE's grid, and a
recorded arp note lands on its step.

### The ARP: harmonic, euclidean, with its MOD

(v1.5.0) Every track has an arpeggiator that plays the notes you hold (and, with SCL › HARMONY on, the bar chord's 7th
and 9th) in a **euclidean pattern**, and that can move the sound's **timbre** hit by hit. The **ARP** button opens its
**ARP** page; another tap, **MOD**; **two quick taps** turn **HOLD** on or off (the notes keep sounding when you let go
of the keys; the button's LED stays lit). On a RADIO track the button says **RADIO: NO ARP**.

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **ARP**, what and when | **MODE** | **HITS** (0 = every step) | **STEPS** 1–32 | **OCT** 1–4 × UP / DN / CTR |
| **MOD**, how it sounds | **RATE** | **GATE** | **DEST** | **AMT** −100…100 % |
| *OCT+ held* (on either) | **ROT** | **SRC** | **E2** | **SWG** |

- **The rhythm, E(HITS, STEPS)**: HITS hits spread as evenly as possible over STEPS steps of RATE (E(5,8): X.X.XX.X);
  **ROT** rotates the pattern. **HITS 0** (or equal to STEPS) is every step: the ARP of before. **Rests do not use up
  notes**: each hit plays the next note in the order, so an E(5,8) over a Cm7 in two octaves walks the eight notes in
  eight hits (a 5 against 8 polyrhythm). Half the hits, spread euclidean too, are **accents** (+16 velocity).
- **MODE** (the order): UP, DN, UPDN, RND, **ORD** (as you played them: it takes the old ORDER's place), REPEAT, DNUP,
  UP+8, CONV, DIVG, PINKY, THUMB, WALK, CHORD and the new **HARM** (walks the chord tones; each pass starts one tone
  higher: the inversions climb through OCT), **INV** (the inversions go up and come back) and **STACK** (two notes a
  hit, a third apart); then JIANT FM's eight (the same core in both firmwares): **SPIRAL** (from the middle note
  outwards, up and down in turn), **SKIP** (jumps through the list with a prime step: each note once a cycle),
  **MIRROR** (up to the first note an octave above the top one and down, without repeating the ends), **BOUNCE** (up and
  down, turning at the ends and on each accent; with HITS 0 it is UPDN), **STAIR** (UP, each cycle starting one note
  later), **CHAOS** (a logistic map over the list: no short loops, the same for the same seed), **TRIAD** (each note's
  broken triad) and **SHUFFL** (each note once a cycle, in another order every cycle); then TRNS and the formula modes
  **E:3X … E:HASH** (the note from an equation of the step). RND and WALK have their own repeatable chance: **OCT−** on
  ARP or MOD (with RND, WALK or SRC RND) gives another seed.
- **OCT**: 1 to 4 octaves, **UP** (from the bottom up, as always), **DN** (from the top down) or **CTR** (0, +1, −1, +2).
- **MOD, the timbre arpeggiator**: each hit computes a value from **SRC** times **AMT** and holds it until the next hit.
  **SRC**: **STEP** (a ramp over the pattern, the default), NOTE (which chord tone), OCT (which octave), ACC (the
  accent), **E2** (a second euclidean of E2 hits over 2 × STEPS) and RND. **DEST**: **TIMB** (WAVE: POS; MATH: VAR;
  HIVE: its shape; DRUM-W: WT POS), **DEC** (the ENV's DECAY; HIVE and DRUM-W their own), **PAN**, **CUT** (the filter's
  cutoff), their mixes **T+D, T+P, D+P, T+D+P**, and on the note itself **VEL**, **GATE**, **RATCH** (x2 / x3 hits in
  the step) and **OCT** (an octave up or down). **AMT 0** turns MOD off: the sound bit for bit as before. With **REC**
  armed the ARP records its notes (a ratchet as the step's RATCH) and, if the track **already has a lock** on that
  destination, MOD's locks too; otherwise it creates no new locks. MOD sends no MIDI CC (the notes do go out on MIDI OUT).
- **PROB** and **ORDER** are still saved and active (they left the panel: thin it out with HITS, or with SRC RND on
  VEL / GATE). The pages show the euclidean's ring (the accents bigger, the step playing in yellow, E(h,n) and ROT in
  the middle; v1.7.0: its notes as planets round the root, **ORBIT**), the notes of two cycles over what you hold (with
  no keys, a Cm7) and, on MOD, each hit's value in TIMBRE, DECAY and PAN (or the chosen destination).
- **Compatibility**: modes 1–14 are the ones of always; with HITS 0 and AMT 0 they play the same notes and the render
  is the same bit for bit. The only differences: **ORD** always plays in the order played (before, with ORDER NOTE, it
  played like UP), and RND / WALK use their own chance. The new settings are saved with the project (an earlier firmware
  loads the project and ignores them); an earlier project loads with the defaults.

### SEQ's chain

| Group | Pages | What for |
| --- | --- | --- |
| **STEP** | STEP | Writing steps: the piano roll (melodic) or the grid (drums). |
| **PATTERN** | LENGTH · RHYTHM · TRACK | The length, the division, the swing and the gate; SPAN and FIT; the track's pitch, CHANCE, HUMAN and REC Q. |
| **EUCLID** | EUCLID · MODES | Euclidean patterns and their modes. |
| **PLAYHEADS** | PLAYHEADS | Three more playheads on the same pattern. |
| **STRETCH** | STRETCH | Stretch, repeat, nudge and rotate the pattern. |
| **STEP COND** | STEP COND · COND 2 | Up to two components per step. |
| **LOCKS** | LOCKS | The automation and the locks, as a list. |
| **TRACK GEN** | TRACK GEN | The track's generator. |
| **CLAY** | DRONE CLAY · CLAY MOD · CLAY RHYTHM · CLAY TIME | The drone you sculpt (see [DRONE CLAY](#drone-clay-the-sound-you-sculpt)). |

Every page shows the same piano roll of the bar, with the scale's rows tinted, the cursor and the playhead; each page
draws its own on top. **SEQ held + PRESETS** moves the step; PRESETS alone loads sounds.

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| STEP (melodic) | STEP (all 64) | NOTE | TIME | VEL |
| STEP (drums) | STEP | LANE | HIT | ACC |
| LENGTH | LEN | DIV | SWING | GATE |
| RHYTHM | SPAN | FIT | — | — |
| TRACK | PITCH | CHANCE | HUMAN | REC Q |
| EUCLID | HITS (drums: DENSITY) | STEPS | ROTATE | ROLE (drums: LANE) |
| MODES | CONTOUR (drums: ACCENT) | RANGE (drums: GHOST) | MOTIF (drums: RATCHET) | VARY |
| PLAYHEADS | HEAD | RATE | DIR | INTERVAL |
| STRETCH | STRETCH | REPEAT | NUDGE | ROTATE |
| STEP COND | ACTION | LENGTH | CONDITION | VALUE |
| COND 2 | ACTION | LENGTH | CONDITION | VALUE |
| LOCKS | ROW | STEP | PARAM | VALUE |
| TRACK GEN | GENRE | SEED | ROLE / COMPLEX | ENERGY |
| DRONE CLAY | CLAY (OFF / ON) | DRONE (C0–C3 on the root) | PITCH (−24…+36) | RATE |
| CLAY MOD | MOD (1–4) | DEST | SHAPE | AMOUNT |
| CLAY RHYTHM | MOD (1–4) | RATE | EUCLID | DECAY |
| CLAY TIME | RUN (SONG / FREE) | SEED | KEYS (ON / OFF) | — |

### Writing steps

- **SEQ › STEP** on a melodic track is a **piano roll**: KNOB 1 the step, KNOB 2 the note, KNOB 3 **TIME**, KNOB 4
  **VEL**. A step holds up to four notes.
- **TIME** is a single sweep: REST ← TIE ← NOTE → 2 ST → … → 16 ST. To the right it lengthens the note (the next steps
  become TIEs), to the left it shortens it into a TIE and then a REST (REST clears the step). The next note stops the
  lengthening (**NEXT NOTE**).
- **VEL**: 1–127 the step's velocity; past 127, **ACC** (accent), **SLD** (slide) and **A+S**.
- **Step recording**: on STEP, with the transport **stopped**, press **REC** (**KEYS WRITE STEPS**). Play a note or a
  chord: it goes into the cursor step and on release the cursor moves on. With the keys down, **KNOB 1** (or SELECT) sets
  how many steps it lasts. With the keys down, **ARP** writes the chord arpeggiated (KNOB 1 the resolution, KNOB 2 the
  order, KNOB 3 the octaves).
- **SEQ + G5** (CLR STEP) clears the cursor step and its locks.
- On a **DRUM-W** track, STEP is a **grid**: the white keys are the page's 16 steps, blacks 1–8 pick the lane (and play
  it), black 9 held is ACC, blacks 10 and 11 change the page when LEN is over 16. **KNOB 3 HIT** walks --, ON, x2, x4, x8,
  SHORT, GHOST, FLAM.

### Live recording

Press **REC** (not on STEP with the transport stopped): the track is armed and the transport starts. What you play is
recorded in overdub, quantized to the steps. Knob moves on the selected track are recorded as **automation**. Each note's
length, the legato (as SLIDE on a LEG or UNI track) and the velocity are recorded. **REC Q** (TRACK, KNOB 4; 100 % by
default) quantizes where the notes start and their length (toward the whole step, or half a step for short ones): at 0 %
it keeps your timing. **REC + C4** (**QUANT**) applies REC Q afterwards to what is already recorded on the track (undone
with UNDO). MENU › AUDIO has **CLICK**, **CLICK LEVEL** and **COUNT-IN**.

### Parameter locks and LOCKS

Hold a step (on STEP) and turn a knob: that value is **locked** on that step. **SEQ › LOCKS** shows at the top a row with
**PLAY** (the automation ON / OFF), how many LOCKs and RECs there are and **OCT+** CLEAR ALL; below, the records as a list
(LOCK, REC or RAMP, its step, its parameter and its value), edited with the four knobs.

### EUCLID and MODES

**EUCLID** spreads **HITS** hits over **STEPS** steps, **ROTATE** shifts them; on drums **LANE** picks the lane (ALL: the
whole kit, the first knob is the density). On melodic tracks, **ROLE** says what each hit plays, on the scale and the
harmony: **MELODY**, **CHORDS** (the bar's triad), **BASS** (the roots on the beats) or **ARP** (the chord's notes in
turn). **MODES** on melodic tracks: **CONTOUR** (WALK, UP, DOWN, ARCH, WAVE, LEAP, RANDOM), **RANGE** (2–15 notes),
**MOTIF** (OFF, 2, 3, 4, 8: the repeated figure transposed) and **VARY**; on drums ACCENT, GHOST, RATCHET and VARY.

On EUCLID, **OCT+** mutates the pattern from its anchor (as much as VARY) and **OCT−** goes back to the anchor; **OCT+
held + KNOB 4** is **EVERY** (OFF, 1, 2, 4, 8 bars): it mutates by itself, on the bar, while playing.

**EUCLID modifies your sequence** (v1.9.0, as JIANT FM V10.9.08). On a track that already has a sequence of yours
(recorded, written, from a song), EUCLID takes a copy of it, whole (every step's notes, chords, velocities, components and
micro timing), and works on that copy each time: **STEPS** is its length (shorter cuts it, longer repeats it),
**ROTATE** moves its steps later, and **HITS** takes hits out evenly (the first one kept) or adds one in the middle of
the widest gap, a copy of the hit that opens it (on a kit, ALL's HITS is a share of every lane's, 100 % its own).
**Every value set back gives the sequence as it was.** MODES, VARY and ROLE then work on what that made. One track at a
time keeps its copy; on an empty track EUCLID generates as before.

### STRETCH

**STRETCH** stretches the pattern, **REPEAT** repeats it, **NUDGE** pushes it and **ROTATE** rotates it. On a melodic
track the stretch is proportional: each note gets longer by the same measure (its steps tied), so going from 4 to 64
steps keeps each note as long as its step. On a drum track a hit stays a hit.

### Step components (STEP COND · COND 2)

Up to two per step, each one with **ACTION** (what it does: arpeggio, ratchet, jump, sound…), **LENGTH** (1–32 steps it
covers), **CONDITION** (on which passes of the pattern it acts) and **VALUE**. On the roll, a step with components carries
a mark on top.

### Copy and paste

On the roll or the grid, hold the steps' keys and turn **SELECT**: they are copied. A step key + **REC** pastes them from
that step.

### DRONE CLAY: the sound you sculpt

DRONE CLAY was the old FORM engine's composer; now it is one more sequencer of the track, and any track can have it. The
idea: **a single sound that never stops and that four modulators knead like clay**.

![DRONE CLAY: the telemetry of the drone and the four modulators, a modulator's page, and a key's
card](byte-drone-clay.png)

**How to start**

1. Pick a WAVE or MATH track (a pad or a long bass work very well).
2. **SEQ** and **SELECT** to **DRONE CLAY** (or press SEQ until the **CLAY** group).
3. Turn **KNOB 1** to **ON**: the track starts clean (v1.2), a drone on C1 held and the four modulators ready (a KICK on
   the cutoff, an arpeggio of notes, a slow triangle and a hat on the shape) but with no EUCLID or line: they do not
   strike until you play them with the keys or give them an EUCLID. The screen says **DRONE CLAY ON**.
4. Press **PLAY**. On **RUN SONG** it plays with the transport; on **RUN FREE** it plays always.

**DRONE CLAY** (the page): **CLAY** turns it on; **DRONE** the drone's note, from **C0** to **C3** over the song's root;
**PITCH** raises or lowers it (from **−24** to **+36** semitones, the drone and the gestures' notes, like the old FORM's
FREQ); **RATE** whether the drone is held (**HOLD**) or played again on every step of a resolution (see below).

**The resolutions** (the drone's RATE and each modulator's), always on the bar's grid, with the first step on the first
beat of every bar: first the straight ones **1/64, 1/32, 1/16, 1/8, 1/4, 1/2, 1BAR, 2BAR, 4BAR**; then the dotted
**1/32D … 1/2D**, the triplets **1/32T … 1/2T** and last the polyrhythmic ones **1/5, 1/10, 1/20, 1/7, 1/14, 1/28** (five
or seven a bar).

**CLAY MOD** and **CLAY RHYTHM**: **KNOB 1** is **MOD**, the modulator the other knobs edit (1 to 4, walked like the
sequences; it is also the one the keys strike). **CLAY MOD**: DEST, SHAPE, AMOUNT. **CLAY RHYTHM**: RATE (its own
resolution: each modulator goes at its own, not the drone's), EUCLID, DECAY. **CLAY TIME**: **RUN** **SONG** or
**FREE**, and **SEED**, the FUSEs' seed.

Each modulator has

- **DEST**: where it goes. The knobs of the track's sound by their own name (on WAVE: A, POS, WARP…), plus PITCH,
  CUTOFF, SHAPE, VOLUME, PAN, DIST, CHORUS, DELAY, REVERB, LFO RATE, VIBRATO, VOICE CUT, LEVEL and LIFE.
- **SHAPE**: what shape it takes. Five families:

  | Family | Shapes | What they do |
  | --- | --- | --- |
  | **HITS** | KICK, SNARE, HAT, OPEN HAT, CLAP, RIM, TOM, ZAP, BITHAT, NOISE DN, SWELL, CRASH | a drum hit with the track's voice, on any engine: its pitch (the KICK falls from G3 to G1), its noise, the CUTOFF, and the drone dropping between hits by the AMOUNT; it also moves its DEST. On a DRUM-W track it plays the kit's pad |
  | **TABLES** | SINE, S&H, DRIFT, SPRING, STAIRS, BOUNCE, EXP UP, LOG DN, CHAOS, SWEEP, RND GATE, TRIPLET | curves that repeat |
  | **GESTURES** | RAMP UP, RAMP DN, TRI, GATE, ENV UP, ENV DN, RISER, STUTTER, STUT UP, DOWN, UP, REST | gestures that rise, fall or stutter |
  | **NOTES** | ARP UP, ARP DN, ARP UPDN, ARP RND, CHORD m, CHORD M, SUS4, m7, CLUSTER, +OCT, +5TH, GLIDE DN | real notes in the voice, on the scale, two octaves above the drone |
  | **FM** | FM x1/2, x1, x1.5, x2, x3, x5, x7 | a wave on the DEST at that ratio of the step (x7: seven times a step) |

- **EUCLID**: when it strikes, in steps of its RATE: **--** (only the keys and its line), **FUSE** (two euclideans fused
  that change by themselves), **1/1** (every step) or a fixed euclidean: first the straight ones (**1/4**, **3/8**,
  **5/16**…), then **5/12, 7/12** and last the polyrhythmic ones (**2/5**, **3/7**…). It strikes on the first step of its
  cycle, in phase with the other tracks.
- **AMOUNT**: how much. **DECAY**: how long the gesture lasts (on a HIT, the hit's length).
- **RATE**: its resolution.

**The keys** (v1.2, as JIANT FM V10.8.79). With CLAY on and **KEYS ON** (CLAY TIME), **every key plays its note as
always** (REC records it on the steps, OCT is the octave) **and also strikes the MOD chosen** on CLAY's pages: its SHAPE,
at the key's velocity. Nothing to memorise: no gesture banks on OCT, no MOD, LATCH, x2, /2, INV or drone-degree keys.
With **KEYS OFF** the keys are only notes. On **SCL › QUANT WHITE** the blacks get through while CLAY's KEYS are on (they
reach CLAY: the strike).

**Recording: each MOD's line.** With **REC** armed and the transport running, the key's strike is also written into that
MOD's **line**: 32 steps of its RATE, one strike a step, on the step it is on now. A MOD with a line plays its line
**instead of its EUCLID**; turning its **EUCLID** erases the line and the euclidean comes back. **REC + F3**, **SEQ +
REC** and CLEAR erase all of DRONE CLAY (settings and lines); it is saved with the project (an old project loads its
recorded loop as strikes on the lines).

**On RADIO** the keys are always RADIO's (its captures): DRONE CLAY does not strike with them, though its EUCLIDs and its
lines keep playing. On a drum track the keys are its pads.

Each key shows a **card** for a moment: on CLAY's pages the panel shows the shape large, its modulator and its DEST and
what it does in words ("DEST UP, FALLS IN HALF A STEP"), and below **REC** (the strike went on the line), **LINE** (the
MOD plays its line) or **EUCLID**; on the other pages, a message.

**With any engine.** WAVE, MATH (BYTE, FLOAT, USER) and DRUM-W. With **RATE HOLD** the drone is held even if the track's
sound is a pluck (its envelope does not decay while CLAY holds it); with a RATE it is played again on every step, with
its own envelope. A destination knob (CUTOFF, the sound's, the sends…) above half moves down, and below half up: a ramp
or a hit always has room to move it. On **DRUM-W** the drone is the kit's kick, played on every step of the RATE (HOLD:
every bar) and tuned by DRONE, PITCH and the degree; the HITS play the matching pad (KICK the kick, SNARE the snare, HAT
the hat…).

**DRONE CLAY and the rest.** On a **MONO** or **LEGATO** track, a step's or a key's note takes the voice and then the
drone and the gestures' notes come back: the sequencer and DRONE CLAY live together. A punch-in on time or pitch (HALF,
REPEAT, OCT…) restarts the composition on its first hit; on release it goes back to the transport's grid. Muted or
stopped (on RUN SONG), the track stops sounding. DRONE CLAY is saved with the project.

### Scale and chords (SCL)

- **SCL**: **ROOT**, **SCALE** (CHR, MAJ, MIN, DOR, MIX, PEN, MPEN, HARM, PHRY, LYD, LOC, MEL, BLUES, WHOLE, DIMHW, DIMWH),
  **KEY SNAP** (OFF, SNAP, WHITE, SEQ: the keys, and with SEQ the steps too, to the scale) and **TRANSP** (every sequence
  so many degrees up or down).
- **The key belongs to the song**: ROOT, SCALE and KEY SNAP are the same on every melodic track; changing them on one
  changes them on all. DRONE CLAY and GEN follow it. A drum track has no scale.
- **CHORD**: a key plays a chord (**CHORD**, **VOICING**, **STRUM**). The page names it whole (D MAJ ADD9, C MIN7…), shows
  its notes on the keys with their intervals and the seven degrees' chords, and tells you why it does not sound if it
  cannot (a DRUM track, or a voice that is not POLY).
- **HARMONY** (after CHORD): a **progression** that every melodic source follows while playing: the sequencer's notes
  (and its ARP), PLAYHEADS, the live ARP, melodic EUCLID and DRONE CLAY's drone. Drums never. **KNOB 1 PROG** (OFF or one
  of 46, GEN's included, with jazz progressions of chromatic roots), **KNOB 2 LENGTH** (from 1/4 to 4 bars a chord),
  **KNOB 3 EXTENS** (sevenths, then ninths, add9 / sus2 / sus4, elevenths and thirteenths, diatonic, chord by chord) and
  **KNOB 4 SKIP** (the track that does not follow it). The page shows a card per chord ("D-9", "CM9", "C#13") with the one
  playing in yellow. It is saved with the project; a GEN song turns it off (its notes already carry the progression).

### Clearing

- **SEQ + G5**: the cursor step.
- **REC + F3** (REC layer): the track's sequence.
- **SEQ + REC**: **CLEAR ALL SEQUENCES?**, every track.
- **SAVE › TOOLS**: CLEAR SEQ, CLEAR PROJECT.

---

## 8. ARRANGE: songs, parts and scenes

### The pieces

- A **project** is a song. There are **6 projects**.
- Each project has **4 parts, A–D**. A part is a complete snapshot of the music: each track's sound, steps and
  automation, the DRUM-W kit, the SLICER, the macros, the tempo and the global effects.
- Each project has an **arrangement**: up to **16 rows**, each one a part that plays **1–64 bars**, with an optional
  **scene**, and an **END** rule.
- On a row, each track can play its track from another part (**FROM**) and a **variation** (**VAR**).

### Your first song, step by step

1. **Make a loop** (record it, write steps, use EUCLID or TRACK GEN).
2. **Store it as A**: hold **SAVE** and press **C4** (**STORED A**). It works while playing; it reaches the flash when
   you stop.
3. **Make B, C, D**: change the music and store with SAVE + **D4**, **E4**, **F4**. SAVE + **F3–B3** plays a part again.
4. **Open the song**: stop and go to **HOME › TIMELINE**. With no rows it says **NO ROWS: OCT+ ADDS ONE**.
5. **Add rows**: **OCT+** adds one (a copy of the selected one, after it). **KNOB 1** the row, **KNOB 2** its part,
   **KNOB 3** its bars.
6. **Per track (optional)**: pick the track with **ALGORITHM**; **F4–B4** make it play part A–D on this row (FROM),
   **KNOB 4** its VAR; **F3–D4** mute T1–T6 on the row.
7. **END and scenes** on **ARRANGE**: KNOB 1 past the last row is **+ ADD** and then **END** (KNOB 2: **STOP**, **x2–x8**
   or **LOOP**). A scene: set the mutes and the macros as you want them, KNOB 1 on the row, **KNOB 4** to the right
   (**SCENE STORED**).
8. **Play it**: stopped, **PLAY** on ARRANGE. From any other page: SAVE + **D5** (**PLAY: THE SONG**) and PLAY plays the
   song; SAVE + D5 again goes back to the loop.
9. **Delete a row**: stopped, KNOB 1 on the row, **OCT−**: **DELETE SONG ROW?**, OCT+ deletes it. It cannot be undone.
10. **Or record it live**: SAVE + **E5** (**SONG REC**) and play the parts with SAVE + F3–B3: each one becomes a row with
    its bars and a scene.

### ARRANGE

At the top the project's four parts (the one playing says **NOW**), the rows as chips (**A16**: the part and its bars)
and below the whole song as a strip with its length and its END.

| Knob | On a row | On END |
| --- | --- | --- |
| KNOB 1 | the row | |
| KNOB 2 | its part A–D | STOP, x2 … x8, LOOP |
| KNOB 3 | its bars (1–64) | |
| KNOB 4 | to the right stores a scene, to the left clears it | |
| OCT+ | adds a row | |
| OCT− | **DELETE SONG ROW?** | |

- When the song ends (or you stop it) the music you had before PLAY comes back.
- A sound you change while the song plays stays in the parts that follow; on stop the music of before comes back with
  your sounds on top.
- A row on an empty part does not start: **PATTERN A EMPTY**.
- With a song playing steps are not edited (**SONG PLAYS: STOP IT TO EDIT**).
- The arrangement saves itself, about 2 s after a change with the transport stopped.

### TIMELINE

The song as blocks and, below, **the selected row opened track by track**: the part each one plays, its VAR, whether it
is muted.

| Control | On TIMELINE |
| --- | --- |
| KNOB 1 | the row |
| KNOB 2 | the row's part |
| KNOB 3 | its bars |
| KNOB 4 | the **VAR** of ALGORITHM's track on this row |
| F3 … D4 | mute T1 … T6 on this row |
| F4 … B4 | the **FROM** of ALGORITHM's track: part A … D |
| OCT+ / OCT− | copy the row / delete it |
| PLAY | stopped: the selected row in a loop; again: the song goes on from there |

| VAR | What the track plays, on this row only |
| --- | --- |
| -- | its steps as they are |
| MUTE | nothing |
| THIN | without the off-beat sixteenths |
| FILL | the last beat filled, a roll into the next row |
| HALF | its first half twice |
| REV | backwards |
| SHIFT | an eighth late |
| OCT+ / OCT− | an octave up / down |
| VAR 1–4 | mutations, each one stronger; the same row always sounds the same |

### PARTS

The tracks × the four parts as a grid, to launch parts and patterns.

| Control | On PARTS |
| --- | --- |
| KNOB 1 | **ALL** (the parts' heads) or **T1 … T6** (a track's cells) |
| KNOB 2 | the part A–D |
| KNOB 3 | one of the part's rows in the song |
| KNOB 4 | **STATE**: what a part's start does to what you changed (below) |
| OCT+ | a head: the part in a loop from the next bar; a cell: that pattern on that track |
| OCT− | a head: back to the song from KNOB 3's row; a cell: that track stops |
| F3 … B3 | a whole part |
| REC | SONG REC: each launch is written as a row |

**STATE** (saved with the song; old songs load LOCK) decides what happens to the tracks' values when a part starts (a
song row, a live jump, CLIPS): **LOCK** brings the part as stored (as always); **JAM** brings nothing, so you edit the
parts on the fly; **OVER** stores what you changed into the part, on the bar, and the same part keeps playing that way
(KNOB 4 shows "OVER" with a mark while it stores). LEN, DIV and MUTE are always the part's.

### Scenes

A scene is stored per row and, when the row starts, recalls the track mutes, the kit's group mutes, the macros M1–M4 and
the held punch-ins. PUNCH SEQ and DRONE CLAY belong to the project. It stays in force on the following rows that have no
scene.

### Playing parts live (SAVE layer)

Hold **SAVE**:

- **F3–B3**: play part A–D (while playing: on the next bar). Two or more in the same hold: a **quick chain**, in turn.
- **C4–F4**: store the music into A–D, while playing.
- **OCT+**: store into the part playing. **OCT−**: recall it as it was stored.
- **D5**: **LOOP / SONG**: on SONG, PLAY plays the arrangement from any page.
- **E5**: **SONG REC**.
- **G5**: jump to ARRANGE.
- **KNOB 1**: another project; it changes when you let go of SAVE (only stopped) and loads its part A.

---

## 9. Dice and UNDO

The dice change one part of the selected track and let you hear it at once under **KEEP DICED …?**: **SELECT** again
rolls again, **OCT+ OK** keeps it, **OCT− CANCEL** brings back what there was. Everything else keeps playing.

| Gesture | What it rolls |
| --- | --- |
| **HOME + SELECT** | On HOME › MACROS, the macros' routes. (For a whole new loop on every track: **OCT+ held** on HOME, the [IDEAS](#ideas-the-mini-generator-on-home).) |
| **EDIT + SELECT** | **The sound.** MATH and WAVE: a factory preset of the engine and then every parameter moved up to a quarter of its range. DRUM-W: the kit around the factory one (**KIT DICED**). |
| **SEQ + SELECT** | **The sequence**: the part the generator would write for that track (drums, bass, pad, lead or arp, by what it plays), over the song's harmony if GEN made it. Never the same twice in a row. |
| **LFO + SELECT** | The track's LFO, aimed mostly at the filter. |
| **FX + SELECT** | The track's drive and sends, sometimes an AUTO PAN, and the shared reverb and delay. |

If the part's kit is played by another track, the sound dice on a DRUM-W track leave it as it is (**KIT OF T? KEPT**).

### UNDO (GLO + G4)

One step back over the **last big change**; again, redo. The transport keeps going. Also: **REC held alone** longer than
HOLD and released without touching anything else.

**UNDO covers**: the IDEAS (back to the music before the first one), a EUCLID gesture, a diced sound, a cleared track, CLEAR ALL SEQUENCES, CLEAR PROJECT, INIT and RECALL,
clearing automation and a part loaded with SAVE › PART SLOTS › LOAD.

**UNDO does not cover**: part jumps and quick chains, changing project with the SAVE layer, CLEAR SONG, deleting a row,
SONG REC, what is stored in the flash, the presets picked with PRESETS, ordinary knob turns. It does not work with a
song playing. It keeps a single step, in RAM: it is lost at power-off.

---

## 10. Effects and master

FX is a chain of pages in seven groups: **TRACK · BUSES · DELAY · REVERB · CHORUS · SLICER · MASTER**. SELECT walks them;
a tap of FX jumps to the next module. The TRACK pages belong to the selected track; the rest, to the whole mix.

### Per track

- **SENDS**: **DIST** (the amount of distortion) and the sends **CHORUS**, **DLY** and **REV**.
- **DIST**: **TYPE**, **TONE** (darker / brighter), **NOISE** (noise riding on the distorted signal) and **DIST**. DIST has
  to be above 0 for TONE and NOISE to act. The TYPEs:

  | TYPE | What it is |
  | --- | --- |
  | **SOFT** | soft saturation |
  | **HARD** | hard clipping |
  | **FOLD** | a soft folder: round at the bottom, folds at the top |
  | **RECT** | rectifier |
  | **AMP** | a guitar amp: clean, crunch, lead |
  | **STEPS** | the signal in steps: a formula |
  | **XOR** | the signal's bits, XOR: a formula |
  | **SFOLD** | a fold by formula |
  | **SAT** | a saturation by formula |

- **CRUSH** (EDIT › TONE): fewer bits and a lower sample rate, which moves so it does not whistle. It works with DIST
  off or on.
- **AUTO PAN**: the pan swinging around PAN: **DEPTH** (0 off), **RATE**, **SYNC** (BEAT: divisions in tempo; FREE: Hz),
  **WAVE**.

### Delay

- **DELAY**: **TIME** (tempo divisions 4BAR … 1/32, with dotted and triplet, or free times from 5 ms to ~3 s), **FEEDBK**
  (past 100 % the echoes sustain and saturate softly), **TONE** (below the centre a low-pass, above it a low cut, both
  resonant: the echoes narrow on every pass, dub style), **MIX**. Long times darken the tail, like a tape.
- **DELAY 2**: **WIDE** (the right echo later), **PITCH** and **SPRAY** (the grain delay: each repeat higher or lower,
  from random places), **MOD** (wow and flutter).
- **DELAY 3**: **TYPE** (ANALOG, DIGITAL, REVERS), **PING** (ping-pong), **DRIVE** (saturation inside the loop), **R TIME**
  (the right echo's time as a ratio of TIME).

### Reverb

**REVERB › TYPE** picks the model; **SIZE** is the decay; KNOB 3 and KNOB 4 change with the type.

| TYPE | What it is | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- |
| **ROOM** | classic room | DAMP | PRE |
| **SPRING** | amp springs | DAMP | PRE |
| **SHIMR** | shimmer: up an octave on every pass | DAMP | AIR |
| **RESO** | four strings tuned to the scale | FOLLOW (a track) | PITCH |
| **CLOUD** | granular cloud; SIZE at maximum freezes it | DAMP | AIR |

**REVERB 2**: **MOD**, **RATE**, **FILT** (the input's tone), **WIDE**. On BYTE the ROOM reverb (with MOD and WIDE) and
CLOUD's network work at half the rate: they cost half. With **LOAD LITE**, SHIMMER and CLOUD sound as ROOM and RESO as
SPRING; with **LOAD ECO** all of them as SPRING.

**GATE** (v1.1b7, as JIANT FM V10.8.44 / V10.8.74), REVERB's third page, after REVERB 2: **KNOB 1 REV** the reverb's
gate, **KNOB 2 DLY** the delay's, 0..127 each (KNOB 3 and 4 empty). Each return goes through a gate its own input opens:
open while what is sent to it plays (above ~-36 dB), it holds GATE / 64 of a beat after it falls (16: a 1/16, 64: a beat,
127: two) and closes: the reverb's tail is cut in ~6 ms (the 80s' snare), the delay's MIX and FEEDBK go to 0 (its repeats
die with it). At 0 (as it comes and as every earlier project opens) nothing runs: the sound is the one of before, bit
for bit. The page draws it with its name large (OFF below with both at 0) and two columns of cells in the thermal
palette, as tall as each GATE. Shortcut: on REVERB or on DELAY, **OCT+** held and **KNOB 4** move the same GATE (its card
says GATE while you hold it; OCT+ alone is still the octave). It is saved with the project (block 'G' 'T'); the editor /
Studio reads and writes it as special ids 0x54, 0x55.

### Chorus

**RATE**, **DEPTH**, **STEREO** (from mono to almost twice as wide). With LOAD ECO there is no chorus.

### SLICER

A single one, on a bus. **SLICER**: **MODE** (OFF, GATE, STUT), **PAT** (1–16), **RATE** (1/8 … 32T), **DEPTH**. **SLICER
IN / IN2**: what goes in (T1–T6 and FX, the returns). **SL PITCH**: the repeats follow a 16-step tuning sequence. Each
part keeps its SLICER. With LOAD ECO there is no SLICER.

### MASTER

- **MASTER**: **CLIP** (saturation that adds character, not volume), **PUNCH** (fattens the drum tracks), **DUCK** (the
  kick lowers everything else) and **REL** (its release).
- **TAPE**: **TAPE** (tape saturation) and **WOW**.
- **EQ**: four bands, **LOW**, **LO MID**, **HI MID**, **HIGH**, ±12 dB.
- **The DJ FILTER** is on HOME › LIVE MIX (KNOB 1 FILTER): in the middle off, to the left a low-pass, to the right a
  high-pass. It is recorded as automation.

---

## 11. Modulation and macros

### Envelopes and LFO

- **ENV**: ATK, DEC, SUS, REL. **ENV DEST**: the envelope to FILTER, PITCH and SHAPE; **LOOP ON** goes back to the attack
  on reaching the sustain (an envelope that repeats while you hold the note).
- **ENV 2**: a second ADSR that goes nowhere by itself: pick it as the **ENV2** source in the matrix.
- **LFO**: **RATE** (in Hz; turned to the left past the slowest it is in tempo: 16BAR … 1/32), **WAVE** (SIN, TRI, SAW,
  SQR, S&H, DRIFT), **MODE** (**TRIG**: a new phrase restarts it at PHASE; **FREE**: runs free), **FADE**. **LFO 2**:
  PHASE. **LFO DEST**: PITCH, FILTER, SHAPE, AMP.
- **STEP MOD**: a 16-step modulation sequencer per track. KNOB 1 the step, KNOB 2 its level, LEN and SLEW; DIV on STEP MOD
  2. Use it with the **STEP** source.

### The matrix (LFO › MATRIX)

Four slots per track: **KNOB 1** the slot, then **SRC**, **DEST** and **AMT**. AMT 64 with the source at full sweeps the
parameter's whole range.

**Sources**: OFF, LFO, ENV, VEL, KEY, RAND, MODW (CC1), AT (aftertouch), EXPR (CC11), **M1–M4** (the macros), **STEP**,
**NOISE** (a smooth wander), PROX, **ENV2**, IN ENV, **T1 ENV … T6 ENV** (each track's envelope follower: one track moving
another), **OCT+ / OCT-** (the expression keys), **LIFE** (the track's breath) and **BEING** (its being's height).

**Destinations**:

| Group | Destinations |
| --- | --- |
| The sound | PITCH, CUT, SHP, AMP, PAN, DIST, LEVEL, F.CUT |
| The sends | CHO, DLY, REV |
| The LFO | L.RATE, L.PIT |
| The engine | **E1–E8**, with each parameter's name (on MATH: CHIP, WAVE, ALGO, VAR…; on WAVE: A, POS, WARP…) |
| The master | CLIP, PNCH |
| The buses | D.TIM, D.FB, D.TON, D.MIX (delay), R.SIZ, R.DMP (reverb), C.RAT, C.DEP (chorus) |
| LIFE | LIFE (the track's LIFE) |

Ideas: on MATH USER, an S&H LFO on **ALGO** (SEED) walks through new formulas in tempo; **T2 ENV** (the kick) on a
WAVE's **POS** makes it bite with every hit. To modulate with hits, gestures and notes, use
[DRONE CLAY](#drone-clay-the-sound-you-sculpt).

### Macros M1–M4

- **Hold LFO**: KNOB 1–4 are M1–M4 and the map shows where each goes ("NO ROUTE: MOD SRC" if it goes nowhere).
- Let go: they stay **latched** (the header says LATCH) and KNOB 1–4 keep moving them on any page, until you press LFO
  again.
- On **HOME › MACROS** KNOB 1–4 are M1–M4 too.
- With the MACRO layer, **F3** rolls new routes on the tracks that play and **G3** clears them. Random routes never go to
  PITCH. The routes are ordinary matrix slots (SRC M1–M4).
- **A macro can be an equation.** Turned to the left past 0, the macro stops being the knob and becomes a formula in
  tempo: **TRI, SIN, RAMP, DECAY, RISE, SQR, STEP, S&H, S&HBR, DRIFT, BITS, FAST, SEQ, GATE**. For example DECAY falls on
  every beat, S&H gives a new value every eighth, BITS crosses the sixteenths with the beats. It is saved with the
  project.
- The macros' values are saved with each part.

---

## 12. Playing live

### FX punch-in (hold FX)

Hold **FX**: the keys are momentary effects on the whole mix while you hold them. The buffer ones (REPEAT, REVERSE,
TAPESTOP, GLITCH) come in on the next sixteenth (at once if stopped); the others at once. On release, they leave.

**White keys**

| Key | Effect |
| --- | --- |
| **F3 · G3 · A3** | **RPT 1/8 · RPT 1/16 · RPT 1/32**: the latest in a loop |
| **B3** | **REVERSE**: every sixteenth, the previous one backwards |
| **C4** | **TAPESTOP**: the mix slows down until it stops |
| **D4 … F5** | the **formula** punch-ins (below) |
| **G5** | **COMB**: a low comb filter (A1 on the root C, up to ~104 Hz on B) that sways by itself |

**The formula punch-ins (D4 … F5).** They transform the time `t` of the MATH and WAVE formulas while you hold them (or
while [PUNCH SEQ](#punch-seq-punch-ins-on-the-grid) plays them). On DRUM-W they change how the steps are walked and on
DRONE CLAY its composition's time. OCT − and OCT + move the pitch of every engine. They can be combined.

| Key | Name | What it does |
| --- | --- | --- |
| D4 | **OCT −** | everything an octave down (any engine) |
| E4 | **OCT +** | everything an octave up (any engine) |
| F4 | **HALF** | the formula's rhythm at half, the pitch the same |
| G4 | **WOBBLE** | time sways, about twice a second |
| A4 | **REPEAT** | the first eighth of each bar, again and again |
| B4 | **STEP 8** | the rhythm frozen in eighths, the tone goes on |
| C5 | **STEP 16** | the same, in sixteenths |
| D5 | **BITS** | the time mixed with itself (xor): another pattern |
| E5 | **MIRROR** | forward and backward, half a second each time |
| F5 | **SCRAMBLE** | the bar's beats shuffled |

Try it: play a MATH bytebeat, hold FX and press B4 or E5.

**Black keys**

| Key | Effect |
| --- | --- |
| **F#3 · G#3** | **PITCH UP · PITCH DN**: the mix goes up or down gradually, in tempo |
| **A#3** | **FREEZE**: the mix frozen into a drone |
| **C#4 · D#4** | **REV ALL · DLY ALL**: everything to the reverb or the delay, the dry muted |
| **F#4** | **CAOS MAX**: every MATH and WAVE formula at CAOS 127 |
| **G#4 · C#5 · D#5** | **LOOP 3 · LOOP 5 · LOOP 7**: each track repeats its last 3, 5 or 7 steps |
| **A#4** | **LIFE MAX**: HOME › LIFE at 100 % (FILTER, TIMBRE, STEREO, FX) |
| **F#5** | **GLITCH**: cuts, ratchets and steps on the sixteenths |

**The knobs with FX held**: **KNOB 1** FILTER (low-pass to the left, high-pass to the right), **KNOB 2** CRUSH, **KNOB 3**
THROW (the dry mix to the sends), **KNOB 4** DEPTH (the buffer effects' level).

**To sequence them**: [PUNCH SEQ](#punch-seq-punch-ins-on-the-grid) (GLO) plays them by themselves on the grid.

**MENU › CONTROL › FX LATCH ON**: one tap turns the effect on, another turns it off (for when you cannot hold FX, a key and
a knob at once); **FX + OCT−** turns everything off.

### PUNCH SEQ: punch-ins on the grid

**GLO › PUNCH SEQ** (its own tab, between MIXER and SETUP) sequences the punch-ins: **four rows**, each one an effect, of
**16 steps** each. The rows can overlap.

| Knob | What it does |
| --- | --- |
| **KNOB 1** ROW | the row (1–4) |
| **KNOB 2** EFFECT | the row's effect: OCT−, OCT+, HALF, WOB, REP, S8, S16, BITS, MIR, SCR, LOOP 3, LOOP 5, LOOP 7, CAOS MAX or LIFE MAX |
| **KNOB 3** LEN | how many steps, 4–16 |
| **KNOB 4** RES | how long each step lasts: 1/32, 1/16, 1/8 or 1/4 |

- The **16 white keys** turn the selected row's steps on and off; **black keys 1–4** pick the row.
- With the transport running, the steps that are on act on **every track**, exactly as if you held the key in the FX
  layer. A key you hold live keeps adding its effect on top.
- The page shows each row with its effect, its steps, the playhead and below **NOW:** what is playing.
- It is saved with the project. **CLEAR ALL** and **CLEAR PROJECT** empty it.

### GLOBAL ENVELOPE: every track's envelope at once

**GLO › GLOBAL ENVELOPE** (its own tab, after SETUP) stretches or shortens each envelope stage of **every track** at once,
in proportion: each track keeps its shape, all change by the same factor.

| Knob | What it does |
| --- | --- |
| **KNOB 1** ATK | every track's attack |
| **KNOB 2** DEC | every track's decay, and the DECAY of a DRUM-W kit's hits |
| **KNOB 3** SUS | every track's sustain level (multiplied, up to the maximum) |
| **KNOB 4** REL | every track's release |

- In the middle, **OFF**: each track sounds exactly as it is. To the right it stretches up to **X3.97**, to the left it
  shortens down to **X0.25**; each step is one step of the track's ENV knob, so the factor is the same on all.
- It acts on each track's **ENV** page (WAVE, MATH, HIVE, EXT; ENV DEST follows it; a kit's ENV) and on DRUM-W's
  hits' **DECAY**. It does not touch **ENV 2** nor the DRUM-W pads' own envelopes (MOD ENV).
- It moves no knob: it is applied block by block, like the modulation matrix.
- It is saved with the project; an earlier project and **CLEAR PROJECT** leave it OFF.

### Mutes and solos

- **GLO + black key 1–6**: mutes or brings back T1–T6. **GLO + white key** held: solo of that track.
- **GLO + black keys 7–10**: mute the kit's groups (KICK, SNARE, HAT, PERC).
- **EDIT + black keys 1–8** on a DRUM-W track: mute each pad.
- On **HOME › TRACKS** you see it all at a glance.

### For playing live

- **HOME › LIVE MIX**: FILTER, SPACE, DRIVE and DUCK on the whole mix.
- **The parts** from the SAVE layer: F3–B3 on the next bar, quick chains (see
  [ARRANGE](#playing-parts-live-save-layer)).
- **DRONE CLAY**: with CLAY on every key plays its note and strikes the chosen MOD (see
  [DRONE CLAY](#drone-clay-the-sound-you-sculpt)).
- **PUNCH SEQ** plays the punch-ins by itself while you play others on top.
- **EDIT + KNOB** moves a knob momentarily: it comes back when you let go of EDIT.
- **The macros** latched (LFO) to move several things with one knob.

---

## 13. System: TRACKS, LOAD and the MENU

### TRACKS (GLO › SYSTEM, KNOB 1)

- **4** (the default): T1–T4 play; **T5 and T6 sleep**: they keep everything and use nothing. If a note reaches them, the
  screen says **T5-T6 ASLEEP** and **GLO>SYSTEM>TRACKS 6**.
- **6**: all six play. Watch the load meter.

### LOAD (GLO › SYSTEM, KNOB 2)

| LOAD | What changes while playing |
| --- | --- |
| **FULL** (the default) | everything as configured |
| **LITE** | SHIMMER and CLOUD sound as ROOM, RESO as SPRING, the grain delay as a plain one; the screen draws lighter |
| **ECO** | LITE, plus: every reverb as SPRING, no SLICER or CHORUS (their pages are hidden), at most 4 voices per track and 6 in total; the load protection acts earlier |

LOAD only changes how it is computed: the projects keep their settings. TRACKS and LOAD belong to the device, not the
project. **CPU** (SYSTEM's KNOB 4) shows the audio load.

### SETUP's other pages

- **GLOBAL**: **BPM** (40–240), **G.SWING**, **CLOCK** (INT, USB+BT, TRS: follows that input's clock and start / stop),
  **TUNE** (±50).
- **ROUTE** (SYSTEM, KNOB 3): **CH1-6** (channels 1–6 play tracks 1–6) or **SEL** (all play the selected one).
- **PORTS**: the state of USB, TRS IN and Bluetooth. Nothing is edited.

### The MENU (hold HOME)

**SELECT** walks the rows (DISPLAY → CONTROL → AUDIO → SYSTEM), **ALGORITHM** jumps tab, a knob or **OCT+ / OCT−** change
the value. **HOME** closes it and saves the settings.

| Tab | Row | Values |
| --- | --- | --- |
| DISPLAY | COLOR | **BLUE** (the default since v1.4.3), JIANT, the retro palettes, GREEN, NAVY and WHITE (light) |
| DISPLAY | SCOPE | OFF, ON: the EDIT pages with the oscilloscope card |
| DISPLAY | LARGE | OFF, ON: large cards (the pages keep their own layout, without the v1.9.0 posters) |
| DISPLAY | ANIM | ON, OFF |
| DISPLAY | LEDS | OFF, DIM LO, **DIM HI**, INV |
| DISPLAY | SCREEN OFF | **NEVER**, 5, 15, 30, 60 MIN |
| DISPLAY | HELP | ON, OFF: the header says what the knob does while you turn it |
| DISPLAY | PRESETS | SCROLL, MENU: how the PRESETS list opens |
| DISPLAY | PANEL | **AUTO**, A, B: the device's screen (below) |
| CONTROL | HOLD | 0.3 s, **0.4 s**, 0.5 s, 0.6 s: how long until a layer opens |
| CONTROL | KNOB ACCEL | **ON**, OFF |
| CONTROL | FX LATCH | **OFF**, ON |
| CONTROL | BPM LOCK | OFF, ON: the IDEAS keep the tempo |
| CONTROL | SCALE LEDS | OFF, ON: the scale's keys lit |
| CONTROL | MIDI OUT | **KEYS**, CLOCK, ALL, OFF |
| CONTROL | MIDI MAP | FACTORY, CUSTOM ADD, CUSTOM |
| CONTROL | LEARN | OFF, SEL TRACK, FIXED TRK, CLEAR ALL: arms MIDI LEARN on closing |
| CONTROL | VELOCITY | OFF, SOFT, **NORMAL**, HARD |
| CONTROL | VEL MIN | the velocity of the softest touch |
| CONTROL | AFTERTOUCH | OFF, 1 … 10: how much pressure it takes |
| CONTROL | VEL LEARN | **ON**, OFF, RESET |
| AUDIO | SPEAKER EQ | FLAT, LOWCUT, BASS+ |
| AUDIO | USB LEVEL | MASTER, FIXED, −6 … −24 dB |
| AUDIO | CLICK | OFF, REC, ON |
| AUDIO | CLICK LEVEL | LOW, MID, HIGH |
| AUDIO | COUNT-IN | OFF, 1 BAR, 2 BARS |
| AUDIO | TRACKS | **4**, 6 |
| AUDIO | CPU LOAD | ECO, LITE, **FULL** |
| AUDIO | OCT BEND | OFF, 1 … 12 ST (**2 ST**) |
| SYSTEM | USB | AUDIO, STEREO, STEMS, IN+OUT, STEMS+IN |
| SYSTEM | RESTORE LAST | **OFF**, ON: the last session comes back at power-on |
| SYSTEM | CPU CORES | 1 CORE, **2 CORES** (from the next power-on) |
| SYSTEM | CPU CLOCK | **360 MHZ**, 320 MHZ (from the next power-on) |
| SYSTEM | BLUETOOTH | OFF, ON (MIDI over Bluetooth) |
| SYSTEM | CALIBRATION | OCT+ opens HARDWARE CALIBRATION |
| SYSTEM | ABOUT | OCT+ opens: version, AUDIO LOAD (NOW, PEAK, LATE, SHED), how long each engine takes per audio block and its peak (PK), the overload relief's stage (GUARD), LAST CRASH, credits |

**PANEL**: some FM-1 units of late 2026 come with another screen, on which the colours look washed out. **AUTO** (the
default) uses **B** on those units and **A** on the others; A and B force it. The change is immediate. B is new and has
not been tried on every unit yet: if the colours look wrong, pick A. Hold **OCT− + SAVE** at power-on to start with A.

---

## 14. Saving and loading

This is the chapter to read carefully. JIANT BYTE keeps different things in different places.

### The overview

- **The music** is what plays now, in RAM: sounds, steps, automation, effects, tempo, LIFE, RADIO's captures and the kit,
  DRONE CLAY and PUNCH SEQ.
- The **parts** (A–D of each of the 6 projects) are where you **store** the music, in the flash.
- The **arrangement** belongs to the project and saves itself.
- The **user presets** (32) keep single sounds.
- The **settings** (the MENU, TRACKS, LOAD) save themselves.
- The **autosave** is a backup copy of the music; it is **not** a save into a part and it does **not** happen at
  power-off.

| What | Where | How it is saved | Survives power-off? |
| --- | --- | --- | --- |
| The current music | RAM | store it into a part; the autosave keeps a copy | only through the autosave |
| A **part** | flash | **SAVE › PART SLOTS › SAVE** (stopped) or the SAVE layer (C4–F4, OCT+) | yes (from the layer: when you stop) |
| The **arrangement** | flash | by itself, ~2 s after a change, stopped | yes |
| **User presets** U01–U32 | flash | **SAVE › USER › SAVE** (stopped) | yes |
| **Settings** | flash | by themselves (the MENU on closing) | yes |
| The **autosave** | flash | 10 s without changes, stopped, at most once a minute | yes, if RESTORE LAST is ON |
| **UNDO** | RAM | — | no |

JIANT BYTE's projects are **apart** from JIANT FM's: installing BYTE does not mix them.

### The autosave

It writes a copy **10 seconds after the last change**, only with the transport stopped and nothing held, and at most once
a minute. **It does not save at power-off**: if you change something and switch off right away, that change is lost. At
power-on, the device starts as a new project; with **MENU › SYSTEM › RESTORE LAST ON** the last session comes back
(**RESTORED**). It comes OFF. After a crash, the autosave is not restored.

### SAVE's chain

| Page | What it shows | Knobs |
| --- | --- | --- |
| **TOOLS** | the tools by scope: PROJECT (**CLEAR PROJECT**), TRACK (CLEAR SEQ), SOUND (INIT SOUND), SONG (DELETE ROW, CLEAR SONG), SYSTEM (**CPU TEST**) | TARGET, ACTION, —, DO (**OCT+ held one second**) |
| **PROJECTS** | the six projects with their four parts | PROJECT, LOAD, ERASE, SAVE |
| **PART SLOTS** | the open project's four parts | PART, LOAD, ERASE, SAVE |
| **USER** | the 32 user places | SLOT, LOAD, ERASE, SAVE |
| **PRESETS** | the list of sounds | TRACK, ENG, SOURCE (FACTORY / USER / FAVORITE), TYPE |

To do an action: turn its knob to the right (the card is tinted and says **OCT+**) and press **OCT+**. At power-on, SAVE
opens on PROJECTS. **USER** and **PART SLOTS** come with their SAVE already chosen: **SAVE, OCT+, OCT+** saves.

### Storing a part

1. **Stop** (saving needs the transport stopped: otherwise, **STOP TO SAVE**).
2. **SAVE** and **SELECT** to **PART SLOTS**.
3. **KNOB 1**: the part A–D.
4. **KNOB 4** to the right (SAVE chosen) and **OCT+**.
5. If the part holds something: **OVERWRITE …?**, OCT+.
6. The **NAME** screen opens: edit the name or not, and **OCT+** writes (**OCT−** cancels without writing).
7. **SAVED**.

To save into **another project**, pick it first on **PROJECTS** with **KNOB 1**: picking does not open it or change the
music. The project's name is its part A's.

### Saving a whole song or a loop (PROJECTS › SAVE)

On **PROJECTS**, **KNOB 4 SAVE** on the chosen project opens NAME, where **KNOB 3** picks what is written:

- **SONG**: the whole song: parts A–D, the tempo, the rows, END, scenes, FROM and VAR.
- **LOOP**: only the music of now, into the destination's A; its B–D and its arrangement are cleared.

### Loading and erasing

- **Load**: PROJECTS (KNOB 1 the project, then **LOAD**) or PART SLOTS (KNOB 1 the part, **KNOB 2 LOAD**), **OCT+**
  (**LOADED**). It stops playback and replaces the music (the tempo and the effects too). **GLO + G4** undoes it.
- **Erase a part**: PART SLOTS, KNOB 1 on the part, **KNOB 3 ERASE**, OCT+ and OCT+.
- **Erase a project**: PROJECTS, **ERASE** on it. To clear the music and keep what is stored: TOOLS › CLEAR PROJECT.

### Quick store while playing

Hold **SAVE** and press **C4–F4** (part A–D) or **OCT+** (the one playing). It stays in RAM at once and goes to the flash
when you **stop**. Stop before switching off.

### Naming (NAME)

It opens on saving, and with **SAVE + C5** on USER, PART SLOTS or PROJECTS. Up to 12 characters.

| Control | Does |
| --- | --- |
| White keys | letters phone style (AB, CD, EF…), then digits; press again for the next |
| **F# / A#** | cursor left / right |
| **G#** | space |
| **C#** | delete |
| **D#** | letters / numbers |
| KNOB 1 / KNOB 2 | the cursor / the character |
| OCT+ / OCT− | write / cancel |

### User presets (SAVE › USER)

32 places for single sounds: the engine, its parameters and a 16-step pattern. It does **not** keep the DRUM-W kit (it
warns you) nor RADIO's captures: those live in the project's parts. Your presets appear when you walk PRESETS, after the
factory ones (or with SOURCE USER).

### Questions about saving

- **I switched off and lost the last changes.** The autosave waits 10 s stopped and never saves at power-off. Store into
  a part.
- **It says STOP TO SAVE.** Writing the flash pauses the audio for a moment: only when stopped.
- **It says SAVED (NO FLASH).** The flash was not detected: it stayed only in RAM. Restart; if it goes on, see
  [Troubleshooting](#18-troubleshooting-and-faq).
- **It says PART FULL.** A part has a fixed size; very busy music may not fit. The stored one stays intact. Shorten
  patterns or clear automation.
- **Is the arrangement saved?** Yes, by itself.
- **Can I make a backup?** Yes, with the web editor or JIANT Studio (see [Web tools](#16-web-tools)).

---

## 15. MIDI and USB

- **USB** is class-compliant MIDI and audio: the output reaches the computer as an audio input. The USB name is **FM-1**.
- **MIDI IN** over USB and over the **TRS** jack. **ROUTE** decides which track each channel plays. Incoming notes on an
  armed track are recorded just like the keys.
- **MIDI OUT** (over USB and Bluetooth; MENU › CONTROL › MIDI OUT), each track on its channel (T1 = channel 1 …):
  - **KEYS**: the keys.
  - **CLOCK**: also the clock (24 per quarter) with START / STOP.
  - **ALL**: also everything the FM-1 plays (sequencer, arpeggiator, punch-ins) and the knob moves as NRPN.
  - **OFF**: nothing.
- **PROGRAM CHANGE**: program *n* loads on that track the list's sound *n* + 1, with the engines in this order: **MATH,
  DRUM-W, WAVE, HIVE, RADIO, EXT** (not the screen's order; DRUM-W's REF KIT is left out, so the numbers stay). It reaches the first 128 sounds.
- **Channel 16, the song's**: programs **0–3** jump to part **A–D** (while playing: on the next bar); **16–21** load
  project **1–6** (stopped).
- **Clock**: GLO › GLOBAL › CLOCK on USB+BT or TRS follows that input's clock.
- **Controllers**: CC5 glide, CC7 level, CC10 pan, CC71 resonance, CC74 cutoff, CC72 release, CC73 attack, CC75 decay,
  CC91 reverb, CC93 chorus, CC94 delay, **CC16–23** the engine's eight parameters (E1–E8). CC1, CC11 and aftertouch are
  matrix sources (MODW, EXPR, AT). Pitch bend, sustain (CC64), CC120 and CC123 work.
- **NRPN**: every parameter that can be automated has one, with up to 14 bits (see
  [NRPN.md](https://github.com/juanjiant-bit/JIANT-BYTE/blob/main/docs/NRPN.md)).
- **MIDI LEARN**: MENU › CONTROL › LEARN arms learning when the MENU closes; move a CC and then the knob.
- **You cannot** send MIDI out of the TRS jack: it is input only.

---

## 16. Web tools

Everything is at <https://juanjiant-bit.github.io/JIANT-BYTE/>.

### Emulator — <https://juanjiant-bit.github.io/JIANT-BYTE/emu/>

The same code that runs on the FM-1, with sound. Press **Switch on**. Play it with the mouse, a touch screen or the
computer keyboard (or, from JIANT Studio, with a MIDI keyboard):

| Keyboard | On the FM-1 |
| --- | --- |
| row **Z … /** (whites) and **S D F H J L ; '** (blacks) | keys F3 … A#4 |
| row **Q … O** | keys B4 … G5 |
| **1 … =** | the twelve buttons, in the panel's order |
| **[ ]** | OCT− / OCT+ |
| **↑ ↓** | SELECT |
| **← →** | ALGORITHM |

The emulator also has a text editor for MATH formulas under the instrument. It is ideal for learning the layers without
the device.

**Record and export** (the bar under the instrument): **● REC** records the master (WAV) or the stems while you play;
**SONG** renders the whole song as **STEMS**, **AUDIO** or **MIDI** (a file per track or the song with a track per part,
with its tempo); **EXPORT PROJECT** saves the project as a file.

### Installer — <https://juanjiant-bit.github.io/JIANT-BYTE/webapp/installer/>

Chrome or Edge on a computer, with the FM-1 connected directly by a USB data cable. **Back up first** with JIANT FM's
editor. If the FM-1 has another custom firmware, go back to the official one first. The installer shows all the warnings
first, to read and accept them once, and then installs in three steps; while it writes, it asks the other MIDI pages
(the editor, JIANT Studio) to let go of the FM-1.

### Editor — <https://juanjiant-bit.github.io/JIANT-BYTE/webapp/editor/>

Backs up the FM-1's projects and sounds and edits them from the computer. For the **JIANT FM** backup before installing
BYTE, use JIANT FM's editor.

### JIANT Studio — <https://juanjiant-bit.github.io/JIANT/studio/>

Everything in one page, for JIANT BYTE and JIANT FM, from a computer or an Android phone: install, edit the FM-1 or the
emulator, see the FM-1's **screen** big (the screen mirror, with a guide to the page it shows), play the emulator from a
MIDI keyboard, record the master or the stems as WAV and what you play as MIDI. It talks to the FM-1 over the editor
protocol ([web/EDITOR_PROTOCOL.md](https://github.com/juanjiant-bit/JIANT-BYTE/blob/main/web/EDITOR_PROTOCOL.md)).

---

## 17. CPU and performance

The FM-1 has little CPU and formulas are expensive. JIANT BYTE protects itself, but it helps to know what happens and what
to do.

### What is expensive

- **Many voices**: long chords, release tails, unison.
- **High LIFE** with many overlapping notes.
- **The CLOUD and SHIMMER reverbs**, the grain delay.
- **Six tracks** instead of four.

JIANT BYTE uses **both** of the FM-1's **cores**: the tracks are split between them, and the code the audio runs on every
block is in RAM, not in the flash, which is much slower. WAVE reads its formulas from tables, MATH and WAVE run at half
the rate where nothing is lost, a formula is compiled before its first note (never inside the audio) and DRONE CLAY only
computes its modulators on the tracks that have it on. **MENU › SYSTEM › ABOUT** shows how long each engine takes (WAVE:
its table, its exact formula and the read; DRUM-W: its modulators and its body) in microseconds per block, with its peak
(**PK**).

### The load protection

The header has a **load meter** (five little bars). When the average audio load goes over **85 %** (65 % with LOAD ECO),
or stays above 92 % for several blocks in a row, the protection kicks in. A single peak never triggers it. Once
triggered, what it does and what you will hear:

**The sound is never cut.** Triggered, the protection first **lightens the sound one stage at a time**, starting with
what is heard least:

| Stage | What it does | What you hear |
| --- | --- | --- |
| 1 TIGHT | CLOUD and SHIMMER with half their grains, shorter tails | thinner grain reverbs |
| 2 DLY | the long delay's filters shorter | almost nothing |
| 3 WAVE3 | WAVE's unison down to three voices (with a fade) | a less wide unison |
| 4 HIVE | HIVE's bodies with six modes (of twelve) | a little less brightness on top |
| 5 WAVE1 | WAVE's unison to the centre voice | no unison |
| 6 QUART | MATH at a quarter rate | less brightness on top |

It takes one more stage while it is still over, and gives one back after half a second of calm (if it needs it again
soon, it waits longer: it does not pump). Only with every stage in does it do what it did before:

| What it does | What you hear |
| --- | --- |
| Limits the voices to the ones already playing: a new note takes a tail's voice | tails cut sooner |
| LIFE's TIMBRE goes away, with a glide, from every track but the selected one | the other tracks go back to their own timbre |

When it calms down, it gives back a voice every half second; LIFE comes back about 2 s later. **ABOUT** shows the stage
(**GUARD**: the current one and the deepest).

### What to do if you hear clicks or dropouts

1. **TRACKS 4** (GLO › SYSTEM).
2. **LOAD LITE** or **ECO**.
3. Lower **VOICES** on the tracks that do not need many (EDIT › MORE on WAVE: 1–8).
4. Lower **TIMBRE** on HOME › LIFE, or set the LIFE of the tracks that do not need it to 0.
5. A lighter reverb (ROOM or SPRING instead of CLOUD or SHIMMER).
6. Look at **MENU › SYSTEM › ABOUT › AUDIO LOAD**: **LATE** are audio blocks that arrived late, **SHED** voices the
   protection let go. A photo of that screen helps when you report a problem.

**SAVE › TOOLS › CPU TEST** plays a heavy test song to measure.

---

## 18. Troubleshooting and FAQ

### Installing

- **The browser has no WebMIDI / nothing happens when I press Install.** Use Chrome or Edge on a computer. On iPhone and
  iPad it cannot be done (Apple does not allow WebMIDI).
- **MIDI access was not allowed.** The icon left of the address › Site settings › MIDI devices › Allow. Reload.
- **It does not find the FM-1.** Switched on, a USB **data** cable, connected directly with no hub. Try another cable.
- **Another program is using the MIDI port.** Close the M-VAVE app, your DAW, MIDI-OX and other tabs with the editor;
  reconnect and reload.
- **It has another custom firmware** (Felucca, Skiff, baudgirl). Do not install on top: go back to the official firmware
  first and then install.
- **It stopped halfway.** Do not switch the FM-1 off. Reconnect the cable and press the same button again.
- **The screen stayed black.** If the computer sees it as **WL80UBOOT**, it is in boot mode: the installer can write it
  again (try another cable). To enter it on purpose: **OCT− + OCT+** 5 s with the device running.

### Playing

- **Every key moves the sound besides playing the note.** It has DRONE CLAY on with KEYS ON: every key strikes the chosen
  MOD. Set it to **KEYS OFF** (SEQ › CLAY TIME) to play notes only.
- **I picked a chord and it does not sound.** The CHORD page tells you why: a DRUM track does not play chords, and the
  voice has to be on POLY (EDIT › PLAY).
- **An old project had a FORM track.** It loads as WAVE with its modulators in DRONE CLAY.
- **I changed the scale on one track and it changed on all.** That is how it is: the key belongs to the song.
- **LIFE does nothing.** It needs two or more tracks playing (or, for TIMBRE, notes at once), a HOME › LIFE knob above 0
  and the track's LIFE above 0. The generator leaves it at 0.
- **T5 or T6 do not play.** TRACKS is on 4: GLO › SYSTEM › TRACKS **6**.
- **The knobs move M1–M4 instead of the page.** The macros are latched: press **LFO**.
- **SELECT does not change the tempo.** The tempo is **GLO + SELECT** (or F4 TAP on the GLO layer, or GLOBAL › BPM).
- **It says SONG PLAYS: STOP IT TO EDIT.** A song is playing: stop it (or SAVE + D5 to go back to the loop).
- **A song does not start: PATTERN A EMPTY / ADD A SONG ROW.** A row points to an empty part, or there are no rows.
- **A note got stuck.** **PLAY** held: PANIC.
- **The keys or a button do something else.** HARDWARE CALIBRATION: OCT− + OCT+ at power-on (or MENU › SYSTEM ›
  CALIBRATION).

### The firmware

- **It says SAFE START.** A hung start was restarted; this one plays on one core and the next normal power-on goes back
  to two.
- **A red "CRASH" screen with numbers.** Take a photo and note the version (MENU › SYSTEM › ABOUT); the device restarts
  by itself. The last crash stays in **ABOUT › LAST CRASH**.
- **It hangs now and then.** Try, a few hours each: **MENU › SYSTEM › CPU CORES 1 CORE**, then **CPU CLOCK 320 MHZ**. If
  it goes on, the photo, the version and LAST CRASH.
- **Clicks and dropouts.** See [CPU and performance](#17-cpu-and-performance).
- **I want to go back to JIANT FM or the official firmware.** Use the matching installer; BYTE's projects stay apart.

---

JIANT BYTE is free software (GPL-3.0-only), by Juan Jiant, on JIANT FM and Felucca (Hügelton Instruments) with SLOOP's
song system. M-VAVE and FM-1 are trademarks of their owners; JIANT BYTE is not affiliated with them.
