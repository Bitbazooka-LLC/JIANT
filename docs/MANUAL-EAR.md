# JIANT EAR — User Manual

**JIANT EAR beta129 for the M-VAVE FM-1** (a test release; the installer's package and the emulator in JIANT Studio
are both beta129). The device reports itself as **JIANT EAR V10.8.89**: the JIANT FM version it was built from.

> *Versión en español: [MANUAL-EAR.es.md](MANUAL-EAR.es.md).*

> **A beta.** JIANT EAR is a separate firmware, still being tried. Everything here works in the emulator (the same
> code as the firmware) and in the automatic tests; recording over USB, uploading WAVs and saving to flash still need
> more testing on real FM-1 units. Back up the projects you want to keep before you install it.

**EAR, a receiver.** JIANT FM makes its sounds with synthesis; EAR is the one that listens. Think of it as a device from
a broken future that listens to the air for traces of human signal: what it catches comes in pieces (faces, voices,
beats), and you catch them, cut them and send them back out. In practice it turns the FM-1 into a **sample box**: it
takes its sounds from outside (your voice, a record, the street, what another track plays), cuts them into hits and
grains and puts them back on the air. This manual names every page, knob and message as the device shows them.

## Contents

1. [What JIANT EAR is](#1-what-jiant-ear-is)
2. [Install, try and connect](#2-install-try-and-connect)
3. [The panel](#3-the-panel)
4. [The sections and their pages](#4-the-sections-and-their-pages)
5. [The five engines](#5-the-five-engines)
6. [Samples: slots and banks](#6-samples-slots-and-banks)
7. [REC: sampling on the device](#7-rec-sampling-on-the-device)
8. [CHOP: a loop made a kit](#8-chop-a-loop-made-a-kit)
9. [Saving samples, and back to factory](#9-saving-samples-and-back-to-factory)
10. [Samples from the computer: the editor and JIANT Studio](#10-samples-from-the-computer-the-editor-and-jiant-studio)
11. [Sequencer, GEN and songs](#11-sequencer-gen-and-songs)
12. [Effects, modulation and the mix](#12-effects-modulation-and-the-mix)
13. [Capacities](#13-capacities)
14. [The betas](#14-the-betas)
15. [Limits and troubleshooting](#15-limits-and-troubleshooting)

---

## 1. What JIANT EAR is

- **Six tracks**, each with one of **five engines** that play recorded sounds: **DRUM-S** (a sample drum kit),
  **SAMPLER** (a sample on the keys), **GRAIN** (granular), **EXT** (the USB input, processed live) and **RADIO** (the
  receiver: a hundred stations on a dial, playing songs made of the slots).
- **16 sample slots** and **3 factory banks**: OBJETO (the default), DURO and GOLPE.
- **Record on the device** what comes in over USB, what the FM-1 is playing (resample) or one track, in time with the
  bar; **capture** what a RADIO station plays.
- **Upload WAVs** from the web editor or JIANT Studio, over the same cable; an upload goes in tuned to its note.
- **CHOP**: a loop cut into its hits, ready to play as a kit.
- **The sequencer** of JIANT FM (up to 64 steps, a piano roll, EUCLID, FUGUE, automation), **songs**, SCENE, the effects,
  a **stutter sequencer** and the modulation matrix.
- **GEN**: a die that rolls a part for the selected track that fits the others; on HOME, **OCT+** rolls ideas on every
  track.

The front page's words for it: **SIGNAL** (the audio: what comes in and what plays), **STATIONS** (RADIO: songs made
from what the device caught, on a dial), **CAPTURE** (grab what is on the air, at the next bar, into a slot),
**SAMPLES** (human fragments caught: the factory's and your recordings) and **INTERFERENCE** (a hit pushes a band of the
picture sideways, at most three times a second).

**What is not there** (it is JIANT FM's): the synthesis engines (ANALOG, FM6, MATH, WAVE …), DRUM-X, DRONE CLAY, the
song generator of HOME, JAM and TAKE. **JIANT FM projects open**: their sequences, songs, effects and automation stay,
and their tracks become EAR engines.

## 2. Install, try and connect

Everything lives in **JIANT Studio** (pick **EAR** at the top) and on EAR's own page inside it:

- **Emulator**: the same firmware code in the browser. Tap the screen to switch the sound on. Any modern browser; turn
  the phone sideways for a bigger panel. The emulator has no audio input: there REC can only record MAIN (and single
  tracks).
- **Installer**: puts the beta on the FM-1 over USB, from Chrome on Android or on a computer (an OTG cable on the
  phone). It asks for MIDI permission (SysEx): accept it. iPhone has no Web MIDI, so it cannot install. Back up first.
- **Editor**: sounds, steps, mix and the FM-1's library from the computer or the phone, plus the **SAMPLES** tab (see
  [10](#10-samples-from-the-computer-the-editor-and-jiant-studio)).
- **Guide**: the short user guide in Spanish and English, updated with each beta. On the device, **MENU › DISPLAY ›
  HELP** picks the help language: ES, EN or OFF.
- **Studio › Samples**: the 16 samples of the device or of EAR's emulator: hear them, download them as WAV, replace
  them, tune them, chop loops into kits, save to flash.

At power-on the pen draws a cochlea (a spiral) and writes **JIANT EAR**; MENU › ABOUT says JIANT EAR too.

## 3. The panel

The same controls as on JIANT FM:

| Control | Does |
| --- | --- |
| **ALGORITHM** | Picks the track (T1–T6; T5 and T6 only with GLO › SYSTEM › TRACKS 6). |
| **Section buttons** (HOME, EDIT, ENV, LFO, FX, SEQ, SCL, ARP, GLO, SAVE) | Open their section (its "room"). Inside, a press goes to the next group. |
| **SELECT** | Walks the pages of the section. It stops at the ends. |
| **KNOB 1–4** | The four blocks at the bottom of the screen: each shows its name and value in big type, and a small ball on a line marks where the knob is. |
| **PRESETS** | The track's sounds. The list runs through the five engines, so PRESETS also changes the engine. **EDIT held + PRESETS**: the first sound of the next / previous engine. On SEQ › STEP it moves the step cursor. |
| **OCT+ / OCT−** | The keyboard's octave; on pages and messages that ask, **OCT+** does it and **OCT−** cancels or undoes. |
| **PLAY / REC** | Start / stop; arm recording, as on JIANT FM. |
| **The keys** | Play the selected track: DRUM-S's kit, SAMPLER and GRAIN at the note's pitch, EXT tuned to the note, RADIO by its KEYS mode. |

**The top row.** At the top of the screen a row of blocks shows the track, a block per tab (the open one lit, with its
page, e.g. DELAY 1/3) and the tempo. While you turn a knob the row says what it does. Holding a layer shows the tempo
there too. Play 3 or more notes at once on a melodic track and the **chord's name** shows at the top, with root and
extensions (CMAJ7, DMIN7, G7-9, C/E; minor is written MIN and flat as a dash).

The layers of JIANT FM work as there (hold a button): **FX** the punch-in effects on the keys, with **KNOB 1** the
master **DJ FILTER** and **KNOB 2–4** the macros M2–M4; **GLO** mutes, solos and UNDO (GLO + G4); **SAVE** the
song's parts live; **SEQ** held: SEQ EDIT; **HOME** held: the MENU.

**PUNCH KEYS.** On any SEQ page, hold **SEQ** and tap **FX** to switch it on or off (it is also in **MENU › AUDIO ›
PUNCH KEYS**; the screen says PUNCH KEYS ON / OFF). When on, the keys that carry a punch-in effect (D4 to F5: OCT−,
OCT+, HALF, DECAY, STUTTER, ATK, ARP, RND, and LOOP 3 on G#4) stop playing notes and apply their effect to the
**selected track only** while held, without holding FX. Let go and it is gone. The other keys still play notes.

**Out of ideas.**
- **HOME, OCT+** rolls a different Euclidean pattern on every track: drums with their density and rotation, the melodic
  tracks as bass, chords, melody and arpeggio, and their sounds. Keep pressing until you like something; **OCT−**
  undoes. Fine-tune it afterwards in SEQ › EUCLID. With a **DRUM-S** track selected, OCT plays the kit's octaves
  instead: **OCT+** FILLS, OCT+ twice RATCH SETS, **OCT−** FLAM and KICK / TOM.
- **The sound die: EDIT held + SELECT** invents a new sound for the track from its role (bass, pad or lead): the sample,
  mode, region, pitch, envelope and effects (on a kit, each hit too). The tuning moves by octaves only, so it stays in
  key. **OCT+** keeps it, **OCT−** goes back to the one before, **SELECT** rolls again.

**The screen.** The FM-1's screen is drawn as a **panel of LEDs**: every pixel one round light with four levels (off,
dim, half and full), the type a 5 × 7 dot face. On HOME the pictures take the whole screen (faces caught from the air,
the dome of signal rising, the scan reading something unknown), moving with the sound; each engine has its own figure on
its pages (SAMPLER a flat spring, GRAIN spinning discs, DRUM-S balls in a row, EXT stripes breathing with the input); the
FILTER page draws the filter's response, MIX and SENDS draw each track as a thin fader. A hit pushes a band of the
picture sideways for a moment, never more than three times a second, and nothing flashes.
- **MENU › DISPLAY › COLOR**: **DOTS** (the unlit LEDs still seen), **DARK** (only the light) or **GLOW** (brighter
  middle levels, a softer panel). The colour build (JIANT EAR Color) keeps the colour pictures.
- **MENU › DISPLAY › FLASH**: how the background may change colour, at most 3 times a second: **SOFT** (factory) fades,
  **ON** cuts, **OFF** keeps it still.

## 4. The sections and their pages

What each section holds in EAR (seen on beta20's screens, with the changes since noted). The groups are the tabs;
SELECT walks every page.

| Section | Groups · pages | Knobs |
| --- | --- | --- |
| **HOME** | **TRACKS** · LIFE · MACROS — **TRACK** — **SONG** (ARRANGE, ARRANGE 2) | TRACKS: the selected track's LEVEL, PAN, DELAY, SPACE (sends). LIFE: FILTER, TIMBRE, STEREO, FX. MACROS: M1–M4 with their targets (M1 CUT, M2 REV, M3 DLY, M4 DIST by default). TRACK: the engine's four HOME knobs (on a RADIO track KNOB 1 is the DIAL). ARRANGE: ROW, PART, BARS, SCENE. |
| **EDIT** | **SOUND**: the engine's pages and **REC** (RADIO: **CAPTURE**) — **TONE**: LEVEL · FILTER — **FOCUS** (SAMPLER, GRAIN) — **PLAY** (SAMPLER, GRAIN) | See [5](#5-the-five-engines). LEVEL: GAIN, LEVEL, PAN. FILTER: TYPE, CUT, RES, IMAGE (the page draws the response: LP, HP, BP, COMB). FOCUS: PARAM, its value, SRC, AMT (a MOD slot aimed at it). PLAY: POLY, GLIDE, UNISON, VEL. |
| **ENV** | **AMP** | ATTACK, DECAY, SUSTAIN, RELEASE. |
| **LFO** | **LFO** · LFO 2 · LFO DEST — **MOD** — **MOD SEQ** · MOD SEQ 2 | LFO: RATE, WAVE, MODE, FADE; then PHASE; DEST: PITCH, FILTER, SHAPE, AMP. MOD: SLOT, SRC, DEST, AMT. MOD SEQ: STEP, LEVEL, LEN, SLEW; then DIV. |
| **FX** | **SENDS** · CHORUS — **DIST** — **DELAY** (three pages) — **SPACE** (three pages) — **MST** (MASTER, EQ, TAPE) | See [12](#12-effects-modulation-and-the-mix). |
| **SEQ** | **STEP** (four pages) — **EUCLID** (two) — **FUGUE** — **AUTO** (two) — **GEN** | STEP: STEP, LANE (DRUM-S) / NOTE, HIT, ACC; LEN, DIV, SWING, GATE; SPAN, FIT; PITCH, CHANCE, HUMAN, REC GRID. EUCLID: DENS, STEPS, ROTATE, LANE; ACCENT, GHOST, RATCHET, VARY. FUGUE: HEAD, RATE, DIR, INTVL. AUTO: PLAY, EVENT, LOCK, CLEAR; ROW, STEP, PARAM, VALUE. GEN: STYLE, DENS, SWING, SEED. |
| **SCL** | **KEY** — **CHORD** — **PROG** — **SCENE** | KEY: ROOT, SCALE, QUANT, ALL TRK. CHORD: CHORD, VOICING, STRUM, TRANS. PROG: PROG, LENGTH, EVOLVE, SKIP. SCENE: LEADER, TRACK, ROLE, CHORD. |
| **ARP** | **ARP** · ARP 2 | MODE, RATE, OCT, GATE; SWING, PROB, HOLD, ORDER. |
| **GLO** | **MIX** — **SENDS** — **SYSTEM**: GLOBAL · SYSTEM · KEY SPLIT · KEY SPLIT 2 · GLOBAL ENVELOPE | MIX: LEVEL, PAN, MUTE, BPM (a tap of OCT+: DJ FILT). SENDS: CHORUS, DELAY, SPACE. GLOBAL: BPM, SWING, CLOCK, TUNE. SYSTEM: TRACKS, LOAD, ROUTE, CPU. KEY SPLIT: SPLIT, LOW TRK, HIGH TRK, KEY CUT; LOW OCT, HIGH OCT, MIDI CH, MIDI CUT. GLOBAL ENVELOPE: ATTACK, DECAY, SUSTAIN, RELEASE (OFF in the middle). |
| **SAVE** | **PROJECT**: PROJECTS · PART SLOTS — **SOUND**: USER · PRESETS — **TOOLS** | PROJECTS: PROJECT (1–8), LOAD, ERASE, SAVE. PART SLOTS: PART (A–D), PLAY/EDIT, ERASE, SAVE. USER: SLOT (U01 …), LOAD, ERASE, SAVE. PRESETS: NO., ENG, FAV, LIST. TOOLS: TARGET (PROJECT, TRACK, SOUND, SONG, SYSTEM), ACTION, DO (OCT+); BANK. |

## 5. The five engines

Every engine has its **SOUND** pages and a **REC** page (SRC, BARS, RATE, DO: the same on all; see
[7](#7-rec-sampling-on-the-device)); RADIO has **CAPTURE** instead. Turn SELECT on EDIT to walk them. At power-on the
tracks are **DRUM-S** (KIT), **SAMPLER** (BASS), **SAMPLER**, **GRAIN** (CLOUD), **SAMPLER** and **EXT** (THRU); with
TRACKS 4 (the default) T5 and T6 sleep.

**No dead knobs.** If a mode does not use a knob, the knob gets another job and its name changes: on SAMPLER, outside
SLICE, SLICES becomes **CYCLE** (each note plays the next part) and outside LOOP, XFADE becomes **FADE** (fades out the
sample's end); on GRAIN OSC, DENSITY becomes **SKIP** (skips periods); on GRAIN, FEEDBACK on a slot repeats the grains
like an echo; on EXT, GAIN and WIDTH also shape the voices.

**FEEDBK** (SAMPLER, DRUM-S and EXT) is FM feedback, like an FM operator's: the output modulates the playback of the
sound itself. A little adds harmonics; halfway takes it to a saw; higher, to noise. Its intensity follows the note.

**MORPH on SAMPLER, GRAIN and EXT.** Another slot (**TO**) plays under the track, starting with each note at its pitch;
**MORPH** sets how much. **BLEND**: XFADE goes from one to the other, LAYER adds them, RING multiplies them, FOLLOW gives
the other one the track's dynamics. **MOVE** moves it on its own, slow to fast.

**RESAMPLE** records a track (T1 to T6), MAIN or the input into a slot (**TO**; THIS is the track's own). Set DO to
**GO** and press **OCT+**: while playing, it starts on the next bar. Try recording MAIN into a free slot and using it in
MORPH.

**TRIM**: START and END mark what stays. With DO on **CUT**, OCT+ trims; with DO on **SAVE**, OCT+ saves it to flash
(with the music stopped). Trimming a sample in RAM frees room to record more.

### DRUM-S — a sample drum kit

Eight sounds on the keys and on the drum grid of the sequencer. The kit is the slots **1–8 (A)** or **9–16 (B)**. The
top of the screen shows the sound of the key you press. White keys from the first one (F): KICK, SNARE, CLAP, HAT,
OPEN HAT, TOM, RIM, PERC, and again from the middle G; the black keys, the same 8 in order.

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **KIT** | KIT (A 1-8, B 9-16) | TUNE | LENGTH | TONE |
| **MORPH** | MORPH | BLEND (XFADE, LAYER, RING, VEL, SPEC, SCALE, HIT) | TO (KIT, 1–16) | FEEDBK |
| **SHAPE** | STRETCH | SHIFT | TRANS | T.SRC |
| **TEXTURE** | CONTRAST | DENS | VARIA | FILTER |
| **KIT 2** | SPREAD | CHOKE | DESTROY | TARGET (the slot REC and CHOP use) |
| **REC** | SRC | BARS | RATE | DO |

- **SOUND** and **SOUND 2**: two more pages to edit each hit. Knob 1 (**SOUND**) picks the hit: KICK, SNARE, CLAP,
  CHAT, OHAT, TOM, RIM or PERC (with the music stopped, playing a key picks it too). SOUND: **TUNE**, **DECAY**,
  **LEVEL** (at minimum it is muted). SOUND 2: **PAN**, **TONE**, **SLOT** (KIT is its own; 1–16 puts any other sample
  on that hit). The drawing shows the eight hits, the selected one big, each as big as its LEVEL, a dot on the edited
  ones. Saved with the project; loading another kit preset resets them.
- **SOUND 3** (beta121–123): **SYNTH** and **FREEZE** for the selected hit.
  - **SYNTH** 0–127 takes the sample toward JIANT FM's and JIANT BYTE's sound. On KICK and TOM it adds a swept sine
    body with its click and replaces half the sample's lows. On SNARE and RIM it adds crack and wires. On CLAP it builds
    the three 808 hits with their tail.
  - **FREEZE** 0–127 freezes the hit at 60 ms and stretches it forever with its texture, like Koala Sampler's stretch.
    The value is the frozen tail's length, in place of DECAY.
- **Pads on Noir** (beta126): KIT, TONE and the SOUND pages show the eight hits as named pads, the selected one white,
  each hit filling it from the bottom. On SOUND each pad shows the slot it plays and its waveform.
- **PUNCH** (kits only): PUNCH boosts the attack and body, SNAP the click, BOOM the lows, DRIVE saturates. At 0 the kit
  stays as it was.
- **MORPH**: each hit goes from sound A (its kit's) to B, as far as MORPH says. **TO** picks B: KIT is the same sound in
  the other kit (kick to kick); 1–16 is that slot for every sound of the kit. The screen shows A on top and B below,
  with their names; the middle bar shows how much of each plays.
- **BLEND**: SPEC goes from A to B band by band, the lows first. For a B that is not a drum (KEYS, BASS, PAD …):
  **SCALE** plays it in the song's scale, each kit sound making its own melody from the step it falls on (the same every
  time round); **HIT** turns it into its lane's drum (kick and tom: B's body swept down and dark; snare, clap and rim:
  its middle with noise; the hats: its top with noise; each with its own short decay).
- **Resample + MORPH**: on any track's REC page set SRC to MAIN (or T1–T6), pick the slot in TARGET and record; then
  on DRUM-S set TO to that slot and raise MORPH: the kit gradually turns into what you recorded.
- **CHOKE**: the closed hat cuts the open one.
- **SHAPE** (deform the kit; all four knobs for the whole kit, automatable, saved with the project):
  - **STRETCH** −64…63: the body's length without changing its pitch, x0.25 … x4 (0: as recorded).
  - **SHIFT** −24…+24 semitones: the body's pitch without changing its length (TUNE is still the plain resample: pitch
    and length together).
  - **TRANS** −64…63: up, the body ducks under the transient so the attack stands out; down, the transient goes down
    (−64: the hit fades in). It never raises the level above the sample.
  - **T.SRC** OFF, 1…16: the first 10 ms come from another slot (a kick's click on a pad, a snare's crack on a tom),
    the hit's own body fading in.
  - The **first 10 ms** of each hit always sound as recorded: STRETCH and SHIFT act on the body only.
- **TEXTURE**:
  - **CONTRAST** −64…63: up, the quiet parts of each hit go down (drier, gated); down, they come up (the tail held),
    never past the hit's peak.
  - **DENS** (density) −64…63: the grains' length: up a dense cloud, down blurred.
  - **VARIA** −64…63: each hit its own pitch (± 1 semitone) and level. Up, it changes on every hit; **down, it is fixed
    per step**, so each step of the pattern has its variation and sounds the same on every pass.
  - **FILTER**: the kit's ENV on the track's filter.
- **Sidechain**: each KICK hit of a DRUM-S track ducks the other tracks (see [12](#12-effects-modulation-and-the-mix)).
- HOME knobs: TUNE, DECAY, TONE, MORPH. Presets include KIT, TIGHT, MORPH, RING, VEL.

### SAMPLER — a sample on the keys

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **SAMPLE** | SLOT (1–16) | START | LENGTH | MODE (ONE, GATE, LOOP, PING, REV, SLICE, FREEZE) |
| **WARP** | TUNE (±24) | FEEDBK | TONE | DESTROY |
| **SHAPE** | XFADE | STRETCH | SHIFT | CONTRAST |
| **KEYS** | KEYS (PITCH, FIXED, SLOTS) | SLICES | SPREAD | CHOKE |
| **REC** | SRC | BARS | RATE | DO |

- **C4 plays the octave where the sample lives**: a bass sounds low, a lead high, without touching OCT.
- **MODE**: ONE plays to the end; GATE while the key is held; LOOP and PING loop the region (PING back and forth); REV
  backwards; SLICE cuts the region into SLICES, one a key. The **ENV** envelope works in all of them: in ONE, REV and
  SLICE, REL at maximum lets the whole sample play.
- **XFADE** (LOOP): the loop's end melts into its start (equal power, up to half the region), so any piece loops
  without a click. Outside LOOP it is **FADE**.
- **SHAPE**: **STRETCH** lengthens or shortens the sample without changing its pitch (x4 either way), **SHIFT** moves
  the pitch ±24 semitones without changing its length, **CONTRAST** up lowers the quiet parts (drier, cut), down raises
  them (the tail held). The first 10 ms always sound as recorded. They do not act on REV or PING. Presets: **SLOWPAD**
  and **OCTKEYS**.
- **KEYS**: PITCH plays the sample at the note; FIXED the same pitch on every key; SLOTS a slot on each key.
- The picture: the sample is a flat spring, squeezed in the middle when silent, stretching and growing as it plays; the
  posts are START and the end, each voice a ball where it reads.
- Presets include KEYS, PAD, VOX, BASS, BELL, CHOP, LOFI, RESO, RESAMPLE, SLOWPAD, OCTKEYS.

### GRAIN — granular, in stereo

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **CLOUD** | SLOT (1–16, LIVE, MST) | POS | SIZE | DENS |
| **TUNE** | TUNE (the part ±3 octaves) | FORMANT | GLIDE | DETUNE |
| **SPRAY** | SPRAY | SPREAD (pan per grain) | DETUNE | REVERSE |
| **OSC FB** | PLAY (CLOUD, OSC) | FORMANT | FEEDBACK | SHIMMER |
| **TRAVEL** | TRAVEL (FWD, REV, PING, RAND, FREEZE) | SPEED | REGION | WINDOW (HANN, TRI, PERC, SWELL) |
| **REC** | SRC | BARS | RATE | DO |

- 4 voices of 6 grains each.
- **TUNE** (after CLOUD) moves the part ±3 octaves, for basses.
- **SLOT LIVE** granulates the last half second of the USB input; **SLOT MST** granulates what the **other tracks**
  play: a granular delay. With LIVE, if audio comes in over USB it takes the input. GRAIN's own sound does not go back
  in, except through **FEEDBACK**: each echo at that percentage of the one before, at 100 % the echoes hold.
- **SHIMMER** raises some grains an octave; with FEEDBACK each pass climbs another, like a shimmer reverb. Try the
  presets **ECHOES** and **HALO**.
- **PLAY OSC**: the cloud as an oscillator. A grain starts on every period of the note played, so the pitch is always
  the key's; SIZE is how many periods a grain lasts (1: a buzzing pulse; 2 or more: smooth); **FORMANT** (±24
  semitones) changes the colour, not the pitch; POS, TRAVEL, SPEED and REGION move through the sample as through a
  wavetable; DENSITY becomes SKIP. Presets **OSC**, **SCANWAV**, **VOXSYN**.
- The picture: the sample a strip of bars at the bottom, POS … REGION in colour, each grain a disc rising from where it
  reads.
- Other presets: CLOUD, SHIMMER, FREEZE, STRETCH, SCAN, SCATTER, LIVE.

### EXT — the USB input, processed

What comes in over USB (the computer or phone with USB IN+OUT, or an interface on HOST), played and dirtied inside the
FM-1.

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **INPUT** | THRU | GAIN | FREEZE | WIDTH |
| **PROCESS** | FEEDBK | TONE | DESTROY | VOICES |
| **VOICES** | SIZE | DELAY | KEYS (PITCH …) | TARGET (the slot REC and CHOP use) |
| **REC** | SRC | BARS | RATE | DO |

- **THRU** lets the input through (use it to hear what you are about to sample).
- The keys play the input **tuned to the note**: two heads over the live ring. **FREEZE** holds the ring.
- Presets include THRU, HARMONY, OCTAVER, FREEZE, RESO, CRUSH, WIDE.

### RADIO — the receiver

A hundred **stations** on a dial, from **87.50 to 107.48 MHz**, a station every 0.20 MHz. A station plays songs one
after another, built from the sample slots (the factory's and your recordings) on the tempo: beats, bass, chords, a lead
and small chops of voice (phonemes, low in the mix). A song ends and another starts, never the same twice. Between two
stations there is **static**: a hiss and the whistle of the neighbours; rest the dial and the set pulls the station in.
RADIO's chops stay in key: the BEAT's toms and percs as recorded, the voices by octaves.

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **AIR** | DIAL | EXTREME | GAIN | KEYS (GATE, AIR, SEEK) |
| **PROCESS** | FEEDBK | TONE | DESTROY | PARTS |
| **STATION** | PITCH | SCAN | WEIRD | TARGET |
| **CAPTURE** | PAD | LEN | START | RATE |

- **DIAL** 0–999: the band, 87.50 to 107.48 MHz; each detent is a station. On HOME, a RADIO track's KNOB 1 is the DIAL.
- **KEYS**: **GATE** the air only while a note is held; **AIR** all the time; **SEEK** a note tunes away while held.
- **PARTS**: what of the song you hear: FULL, BEAT, BASS, CHORDS, LEAD, VOICES, NOBEAT.
- **SCAN**: the dial walks on by itself, a station every 8 to 1 bars.
- **WEIRD**: the songs go frantic, IDM-like.
- **FEEDBK · TONE · DESTROY**: the same processing as EXT, on the air.
- **TARGET**: the slot the capture records into.
- **CAPTURE** (EDIT 4): **LOOP** holds the song now playing on 1, 2, 4 or 8 bars, **START** is its first bar, **SONG**
  its number (saved with the project: a few bytes, no audio). **OCT+** records it as audio into TARGET at **RATE**, the
  loop's length from its first bar (a slot holds about 3 s at 22K, 6 s at 11K). **OCT−** chops TARGET into a kit. On
  any RADIO page, OCT+ captures what the part plays into TARGET at the next bar.
- Then any SAMPLER or DRUM-S track plays the capture: the quick sampler of ideas.

## 6. Samples: slots and banks

- **16 slots.** 1–8 are the kit: KICK, SNARE, CLAP, CHAT, OHAT, TOM, RIM, PERC. 9–16 are sounds to play: VOZ1, PAD,
  VOZ2, DRONE, VOZ3, VOZ4, AMEN1, AMEN2 (voices, a pad, a drone and two breaks, in every bank). The same roles sit in the
  same slots in every bank, so a pattern or a preset works with any of them.
- **3 factory banks**, chosen on **SAVE › TOOLS › BANK** and saved with the project:
  - **OBJETO** (the default at power-on): in 1–8 a classic analog drum machine, synthesized (kick with pitch drop,
    snare, clap, closed and open hats, tom, rim and cowbell).
  - **DURO**: gabber, breakcore, drones, synths.
  - **GOLPE**: real drums cut from Guido1291's drum stems (kick, snare, clap, hats, tom, clave and shaker), from the
    free library «Stems, Loops, and Samples» (shared on Reddit, r/WeAreTheMusicMakers, free to use).
  Changing bank changes at once the slots that hold a factory sound; a slot you recorded or saved is not touched.
- What you record or upload **replaces the slot over the factory bank**; **RESET** brings the factory sound back.
- Each slot keeps its sound as **8-bit µ-law** (cleaner) or **4-bit ADPCM** (twice the time in the same room), at
  **44.1, 22.05 or 11.025 kHz**. Fewer kHz: more time, more lo-fi.
- **Where each sample lives**: on the REC page a strip of 16 squares at the bottom: red in RAM, not saved (lost at
  power-off); green saved in flash; yellow edited, not saved; grey factory. On the right, how much RAM is left, in
  seconds; if it says FULL, SAVE or RESET a slot.

## 7. REC: sampling on the device

Every engine's **REC** page (EDIT 4: SELECT to the page with SRC, BARS, RATE, DO). The top shows where it records from
(USB, MAIN, T1 …) and to which slot; yellow while waiting for the bar, red while recording (the wave grows), then the
slot's wave.

1. Connect the FM-1 over USB. On the computer or phone pick the FM-1 as the audio output and play what you want to
   sample. To hear it first, use a track with EXT on THRU.
2. **ALGORITHM**: the track that will receive it. **EDIT**, SELECT to **REC**.
3. Where it goes: **SAMPLER** and **GRAIN** record into their **SLOT** (EDIT 1); **DRUM-S** and **EXT** into their
   **TARGET** (EDIT 3: KIT 2 / VOICES).
4. Set the knobs:
   - **KNOB 1 SRC**: **IN** (what comes in over USB), **MAIN** (what the FM-1 plays: a resample, effects included),
     **IN+MAIN**, **T1–T6** (one track alone, with its LEVEL and PAN, without the send effects) or **THIS** (the track
     that records: on EXT, the input as EXT processed it).
   - **KNOB 2 BARS**: from **1 BEAT** to **8 BAR**.
   - **KNOB 3 RATE**: **44K 8B, 22K 8B** (the default), **11K 8B, 44K 4B, 22K 4B, 11K 4B**.
   - **KNOB 4 DO → REC**, then **OCT+**. The knob only picks; OCT+ does it (the header says **OCT+: …**).
5. With the sequencer running it starts on the next bar (**REC AT NEXT BAR**); stopped, at once. When it ends the screen
   says **REC DONE** and the slot already plays what you recorded.

**Messages**
- **CUT SHORT: TRY 4B OR 11K**: what you asked for does not fit the recording memory and was cut; try 4B or fewer kHz.
- **NO ROOM: SAVE OR RESET**: the memory is full: save, or free a slot.

**Resample**: SRC MAIN records what is playing and plays it again on another track; T1–T6 takes one track out of the
mix; THIS on EXT records what EXT did to the input, so you can play a slot, process it and record over it again, a
loop of decay. On a RADIO track, **CAPTURE** does the recording (see [5](#5-the-five-engines)).

## 8. CHOP: a loop made a kit

1. Put the loop in a slot: record it, upload it, capture it from RADIO, or use the factory **AMEN1** (slot 15).
2. On a **DRUM-S** track set **TARGET** (KIT 2) to that slot; on SAMPLER or GRAIN, its **SLOT**.
3. On the REC page: **DO → CHOP**, then **OCT+** (on RADIO: **OCT−** chops TARGET).
4. EAR finds up to **8 hits** and puts them into the **other kit**: a loop in 9–16 goes to 1–8, one in 1–8 to 9–16. A
   DRUM-S track switches to that KIT by itself. The cuts are called CUT1 … CUT8.
5. Play the keys or make a pattern on SEQ: each lane is a hit of the break.

If the loop has no clear hits (a wall of noise, a pad), CHOP cuts it into **8 equal parts**, like a sampler's grid. The
cuts go to RAM like a recording: SAVE keeps them.

## 9. Saving samples, and back to factory

- What you record or upload lives first in **RAM** (about 50 KB). It plays at once, but **it is lost at power-off**.
- **DO → SAVE + OCT+** (on REC) or **Save to the device** (in the editor or Studio) moves it to the **flash** (188 KB).
  The sequencer must be stopped: writing the flash silences the audio for a moment. The RAM is then free to record more.
- **DO → RESET + OCT+** gives the slot back its factory sound. If it was saved, SAVE afterwards so the change stays.
- A power cut while saving leaves the bank empty, never broken: the factory sounds come back.

## 10. Samples from the computer: the editor and JIANT Studio

**The editor's SAMPLES tab**
1. Open the Editor in Chrome (computer or Android), connect the FM-1 over USB and accept MIDI.
2. **SAMPLES** shows the 16 slots: name, length, format, and whether each is factory, in RAM or saved.
3. Tap a slot and pick or drop a file: WAV, AIFF, MP3 or whatever the browser opens.
4. Choose the rate (44.1 / 22.05 / 11.025 kHz) and the format (8 bit or 4 bit). The editor makes it mono, trims the
   silence at the start, normalizes it and shows the wave; ▶ plays it as the FM-1 will. It also measures the sound's
   note and the slot goes in **tuned to it** (a sound with no steady note stays at C4).
5. **Send to the slot**: the slot plays it at once (the FM-1 says **SAMPLE IN**). **Save to the device**: into the
   flash, kept at power-off (the sequencer stops a moment).

A sound longer than what fits is cut with a fade, and the editor says so. To fill several slots: upload, save, upload
more, save. The transfer runs at a few KB a second.

**JIANT Studio › Samples**: the device's (or EAR's emulator's) two kits, slot by slot. Tap a wave to hear it; download
it as WAV; drop an audio file on a slot (or tap Replace) to put yours there, tuned to its note; **Tune** measures a sound
already on the device (a recording) and tunes the slot to its note (a noise, a hit or several notes are left as they
are; it needs beta109 or newer); CHOP a loop into a kit; go back to factory. What you upload stays in RAM, in yellow,
until **Save to flash**.

## 11. Sequencer, GEN and songs

- **SEQ**: STEP (up to 64 steps; PRESETS moves the cursor), EUCLID, FUGUE, AUTO and GEN, as in [4](#4-the-sections-and-their-pages).
  SEQ held is SEQ EDIT, as on JIANT FM; on a SEQ page, SEQ held + FX switches PUNCH KEYS (see [3](#3-the-panel)).
- **The piano roll**: on a melodic track the SEQ pages show the notes as a piano roll. Each row is a semitone (white-key
  rows dotted, every C named on the left); each note a capsule as long as it lasts (its tied steps, TIE, or else the
  track's GATE); an accent a ball at its head, a chord's other notes in other colours. At the bottom a dot per step,
  bigger on each beat; the numbered ball is the step you edit (STEP knob); the slanted band is the step playing. The top
  shows the step and its note, e.g. "STEP 6 C2". On a DRUM-S track the STEP grid shows all the kit's sounds.
- **EUCLID as a modifier**: ROTATE, HITS and STEPS reshape what a track already plays.
- **GEN, the die** (SEQ's fifth tab): a roll writes two bars on the **selected track only** (ALGORITHM picks it):
  drums, a bass (following the kick), chords or a melody, by its place among the tracks, in each track's key (ROOT,
  SCALE).
  - **KNOB 1 STYLE** (among them BOOM, HOUSE, TECHNO, BREAK, DUB, AFRO). **KNOB 2 DENS**: how much plays. **KNOB 3
    SWING**. **KNOB 4 SEED**.
  - Turning a knob rolls again with the new value; the same seed gives the same roll.
  - **OCT+**: another roll. **OCT−**: back to what there was before you started rolling.
  - It does not roll while a song plays.
- **Projects and songs**: **8 projects** (SAVE › PROJECTS), each a song: the sounds, every track's 64 steps, the
  automation and up to 16 rows. The **parts A–D** are the four 16-step pages of the step editor (ALL: the whole pattern).
  - **ARRANGE** (HOME › SONG): a row has its PART, its BARS and its SCENE. **ARRANGE 2**, for the selected track in a
    row: another PART, a **VAR** (MUTE, THIN, FILL, HALF, REV, SHIFT, OCT+, OCT−, VAR 1–4) and a **SLOT** (another
    sample or kit for that row).
  - **Live** (SAVE layer): F3–B3 play parts A–D on the next bar.
- **SCENE, CHORD, PROG, ARP** and the **FX layer's punch-ins** are JIANT FM's.

## 12. Effects, modulation and the mix

| FX group | Pages and knobs |
| --- | --- |
| **SENDS** | SENDS: DIST, DELAY, SPACE, CHORUS (the selected track's). CHORUS: RATE, DEPTH, STEREO, MIX. |
| **DIST** | DIST, TYPE, TONE, NOISE. |
| **DELAY** | TIME, FEEDBK, TONE, MIX — WIDE, PITCH, SCATTER, MOD — TYPE, PING, DRIVE, RIGHT. |
| **SPACE** | TYPE, SIZE, DAMP, PRE — DIFF, RATE, FILT, WIDE — the gates: SPACE, DELAY. |
| **MST** | CLIP, PUNCH, DUCK, D.REL — EQ: LOW, LO MID, HI MID, HIGH — TAPE, WOW. |

- **One reverb, SPACE** (JIANT FM's ROOM, renamed); projects that used SPRING, SHIMMER, RESO or CLOUD play with SPACE.
- The delay line is half JIANT FM's (16,384 samples: up to about 0.37 s at full rate), to leave room for recording.
- **GATE and STUTTER** (beta121): the SLICER and its stutter sequencer (FX › STUT) are gone. On the FX layer, the key
  that was **RPT 1/32** is now **GATE** (cuts the mix at 1/16) and the one that was **STRETCH** (F#5) is **STUTTER**
  (repeats each quarter bar), while held, over every track.
- **Sidechain (DUCK) and PUNCH** (FX › MASTER): each KICK hit on a DRUM-S track ducks the other tracks (not the DRUM-S
  ones). **DUCK** sets how much (100 = −30 dB) and **D.REL** how long it takes to come back (40 to 600 ms). **PUNCH**
  fattens DRUM-S hits: more body, without pushing the peak or the tail. The KICK is the kit's first sound (slot 1 in
  kit A, 9 in B): any sample you put there triggers the sidechain.
- **LFO, MOD, MOD SEQ, ENV, LIFE and MACROS** work as on JIANT FM. Routes to CUT (the matrix, LIFE, the FX layer) go
  to the track's FILTER on every engine.
- **GLO › SYSTEM › GLOBAL ENVELOPE**: ATTACK, DECAY, SUSTAIN and RELEASE scale every track's envelope at once (OFF in
  the middle leaves them as they are).
- **USB, MIDI and Bluetooth MIDI**: as on JIANT FM (USB audio in and out, TRS MIDI, BLE MIDI).

## 13. Capacities

| What | How much |
| --- | --- |
| Slots | 16 (and 3 factory banks) |
| Recording in RAM, at a time | about 50 KB: 1.2 s at 44 kHz 8-bit, 2.3 s at 22 kHz, 4.6 s at 11 kHz; twice as long in 4-bit |
| Saved bank (flash) | 188 KB: about 8.7 s at 22 kHz 8-bit or 14 s in 4-bit, shared among the slots |
| Longest take | 8 bars (if it fits in RAM) |
| REC sources | USB input, the FM-1's output (resample), both, one track, or the track itself (THIS) |
| RADIO | 100 stations, 87.50–107.48 MHz; a capture of 1, 2, 4 or 8 bars (a slot holds about 3 s at 22K, 6 s at 11K) |
| Tracks / steps | 6 tracks, up to 64 steps |
| GRAIN | 4 voices of 6 grains, from a slot or live: LIVE (the input) or MST (the mix), the last half second |
| Projects | 8, each a song with up to 16 rows |
| Upload from the editor | a few KB a second: a 1 s sound takes seconds |

## 14. The betas

What each beta brought, newest first (the firmware's own changes; the site and Studio changed alongside).

- **beta129**: two new factory breaks, **AMEN1** (slot 15, was LOOP) and **AMEN2** (slot 16, was BEAT), the same in the three
  banks: one bar each, ready for CHOP.
- **beta128**: **FREEZE** fixed. SAMPLER freezes where the sample still sounds, not in its silent end; DRUM-S: FREEZE is
  how long the frozen sound lasts (1: 0.5 s, 64: about 5 s, 127: a minute) and with SYNTH the body and claps freeze with
  the hit; GRAIN LIVE and MST freeze what was playing when the note came.
- **beta127**: Noir: the knob cards with a bigger name and the value doubled; the page list on page turns is gone.
- **beta126**: Noir keeps its LED screen and animations; only the knob cards, DRUM-S's pads and the slot grid are drawn
  crisp. A knob's value no longer shows over the picture: it is in its card.
- **beta124–125**: on SAMPLES and TRIM, turning SLOT shows the **grid of the 16 slots** (number, name, waveform and
  where each lives); on DRUM-S each pad shows its slot.
- **beta123**: **FREEZE**, the infinite stretch, in SAMPLER (MODE FREEZE) and DRUM-S (SOUND 3).
- **beta121–122**: DRUM-S **SYNTH** per hit (SOUND 3: SYNTH, FREEZE) takes the sample toward JIANT FM's and BYTE's
  kick, snare and clap; the SLICER and FX › STUT are gone; on the FX layer, **GATE** and **STUTTER** replace RPT 1/32
  and STRETCH.
- **beta120**: from JIANT FM V10.9.29: **COUNT-IN FREE** (the free loop: the tempo comes from the first pass), **IN
  KEY** on diatonic chords, and a project opens in LOOP.
- **beta119**: RADIO **pads**: hold OCT+ and play a white key to catch what is on the air into one of 16 pads (no
  audio: the song, start and length, saved with the project); KEYS → PADS plays them; CAPTURE: PAD, LEN, START, RATE.
  Songs with a synth bass, cleaner chords, kick ducking and a building intro; up to two RADIO tracks.
- **beta112–beta118**: a clearer Noir UI, GLO › MIDI OUT (each track's channel), a clean piano roll, and ARRANGE as a
  grid of bars × tracks with REC on ARRANGE and the OCTAVE knob.
- **beta111**: PUNCH KEYS from SEQ: on a SEQ page, SEQ held + FX switches it.
- **beta110**: **PUNCH KEYS** (MENU › AUDIO › PUNCH KEYS): the punch-in keys act on the selected track while held.
- **beta107–beta109**: RADIO's songs back to songs; WEIRD frantic (IDM); samples tuned to their note (the editor and
  Studio measure an upload's note; Studio's **Tune**).
- **beta104–beta106**: the knob readings in columns over their knobs; the step grid clear of its lane name; SCENE,
  SAMPLES and the presets list without overlaps.
- **beta103**: the FILTER page draws the filter's response; MIX and SENDS draw thin faders.
- **beta102**: RADIO in tune (its chops play the BEAT only, toms and percs as recorded, voices by octaves); the
  **CAPTURE** page (LOOP, START, SONG, RATE).
- **beta101**: the LED grid's thin lines readable; holding GLO over HOME no longer leaves HOME's picture under the knobs;
  a held layer's header shows the tempo.
- **beta99–beta100**: smoother visuals on the FM-1 (the screen's SPI at ~20 MHz); GRAIN's **TUNE** page (±3 octaves,
  FORMANT, GLIDE, DETUNE); every 4th GRAIN note no longer silent.
- **beta93–beta98**: RADIO tuning; kit fills and rolls from HOME (OCT on a DRUM-S track); no grey or black screens on
  hits and knobs; the FM-1 draws the LED dots, brighter and at a fraction of the CPU.
- **beta92**: RADIO's DIAL a station a detent; on HOME a RADIO track's KNOB 1 is the DIAL.
- **beta91** (the first published after beta64): **RADIO**, the receiver, as a fifth engine; the **LED screen** (four
  lights, the 5 × 7 dot face, COLOR DOTS / DARK / GLOW); **EUCLID as a modifier**; RADIO's voices as small phoneme
  chops; HOME's pictures across the whole screen, the signal dome among them.
- **beta56–beta64**: the drum STEP grid of all sounds; MORPH's BLEND **SCALE** and **HIT**; the **chord identifier**;
  the ARP's animation; PROJECT / SONG / TRACK screens, the SEQ's selection, **GEN per track**; more movement on the
  screens, skins.
- **beta46–beta55**: the **stutter sequencer** (FX › STUT) and its screen; the flash limit and **MENU › DISPLAY ›
  FLASH**; the knob strip low with big numbers and a ball on a line; new pictures.
- **beta44–beta45**: **MORPH on every engine**, **RESAMPLE**, SHIMMER and SPRAY fixed; **no dead knobs** in any engine
  mode.
- **beta34–beta43**: a real **piano roll** in SEQ; the sample pictures in motion; every engine its own figure.
- **beta29–beta33**: a line says what each knob does while it turns, the kit key's sound shown; MORPH with a
  destination (**TO**) and the A → B screen; **FEEDBK as FM feedback**; the envelope in every SAMPLER mode; **DUCK** and
  **PUNCH** back, triggered by DRUM-S's KICK; a clean kick and a reverb without the kick's lows.
- **beta21–beta26**: the default bank **OBJETO** (beta26: a classic analog drum machine kit); **GOLPE** the stems' drum
  kit (Guido1291's free library); beta25 fixes beta24's crash at power-on; beta22: **HOME, OCT+** euclidean ideas on
  every track, OCT− undo.
- **beta20**: a picture for each FX page and for the engines' pages.
- **beta19**: HOME as motion graphics, more contrast in the light rooms, the LFO in colour.
- **beta18**: animations on the screen (confetti and glitch).
- **beta17**: **GRAIN over the mix** (SLOT MST, FEEDBACK, SHIMMER; presets ECHOES, HALO), **REC of one track**
  (SRC T1–T6, THIS), **SHAPE on SAMPLER** (XFADE, STRETCH, SHIFT, CONTRAST; presets SLOWPAD, OCTKEYS).
- **beta16**: JIANT Studio's **Samples** manager (hear, WAV, replace, CHOP, factory, save).
- **beta15**: **CHOP**; on REC, DO picks and **OCT+** does it.
- **beta12–beta14**: the overprint look on the screens.
- **Before**: the four first engines and REC, the 8-bit / 4-bit slots and the flash bank, the light song (8 songs,
  parts, ARRANGE 2), SHAPE / TEXTURE / T.SRC / SPEC on DRUM-S, GRAIN's OSC and SAMPLER's XFADE, the first banks, GEN,
  the editor's SAMPLES tab, one reverb (SPACE), the cochlea boot.

## 15. Limits and troubleshooting

- **A beta**: recording over USB, the WAV upload and saving to flash still need testing on real FM-1 units.
- **The emulator has no audio input**: REC records MAIN (and single tracks) there, not IN.
- **4-bit ADPCM is lo-fi**: noisy, bright sounds (hats, snares, voices) are cleaner in 8-bit.
- **The banks' sounds** were chosen by analysis; if a sound does not convince you, it can be changed.
- **REC or CHOP during an upload** stops the upload rather than writing to the wrong place.
- **Installing**: Chrome on a computer or on Android, a direct data cable; iPhone cannot install (no Web MIDI). Back up
  your projects first.
- **Going back to JIANT FM**: install JIANT FM with its own installer. EAR keeps its saved samples in a flash area
  that JIANT FM uses for other things, so do not count on them surviving the change.

GPL-3.0 · Juan Jiant · based on Felucca (Leo Kuroshita, Hügelton Instruments) · GOLPE's kit from the free library
«Stems, Loops, and Samples» by Guido1291 (shared on Reddit, r/WeAreTheMusicMakers, free to use).
