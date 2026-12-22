# JIANT EAR — Manual de usuario

**JIANT EAR beta129 para el M-VAVE FM-1** (una versión de prueba; el paquete del instalador y el emulador de JIANT
Studio son los dos la beta129). El aparato se presenta como **JIANT EAR V10.8.89**: la versión de JIANT FM de la que
salió.

> *English version: [MANUAL-EAR.md](MANUAL-EAR.md).*

> **Una beta.** JIANT EAR es un firmware aparte, todavía en prueba. Todo lo de este manual anda en el emulador (el
> mismo código que el firmware) y en las pruebas automáticas; grabar por USB, subir WAV y guardar en la flash todavía
> necesitan más pruebas en FM-1 reales. Hacé copia de los proyectos que quieras conservar antes de instalarlo.

**EAR, un receptor.** JIANT FM hace sus sonidos con síntesis; EAR es el que escucha. Pensalo como un aparato de un
futuro roto que escucha el aire buscando rastros de señal humana: lo que capta llega en pedazos (caras, voces, beats), y
vos los captás, los cortás y los volvés a transmitir. En la práctica convierte el FM-1 en una **caja de samples**: toma
sus sonidos de afuera (tu voz, un disco, la calle, lo que toca otra pista), los corta en golpes y granos y los vuelve a
poner en el aire. Este manual nombra cada página, perilla y mensaje como los muestra el aparato.

## Contenido

1. [Qué es JIANT EAR](#1-qué-es-jiant-ear)
2. [Instalar, probar y conectar](#2-instalar-probar-y-conectar)
3. [El panel](#3-el-panel)
4. [Las secciones y sus páginas](#4-las-secciones-y-sus-páginas)
5. [Los cinco motores](#5-los-cinco-motores)
6. [Samples: slots y bancos](#6-samples-slots-y-bancos)
7. [REC: samplear en el aparato](#7-rec-samplear-en-el-aparato)
8. [CHOP: un loop hecho kit](#8-chop-un-loop-hecho-kit)
9. [Guardar samples y volver a fábrica](#9-guardar-samples-y-volver-a-fábrica)
10. [Samples desde la computadora: el editor y JIANT Studio](#10-samples-desde-la-computadora-el-editor-y-jiant-studio)
11. [Secuenciador, GEN y canciones](#11-secuenciador-gen-y-canciones)
12. [Efectos, modulación y la mezcla](#12-efectos-modulación-y-la-mezcla)
13. [Capacidades](#13-capacidades)
14. [Las betas](#14-las-betas)
15. [Límites y problemas](#15-límites-y-problemas)

---

## 1. Qué es JIANT EAR

- **Seis pistas**, cada una con uno de **cinco motores** que tocan sonidos grabados: **DRUM-S** (una batería de
  samples), **SAMPLER** (un sample en las teclas), **GRAIN** (granular), **EXT** (la entrada USB, procesada en vivo) y
  **RADIO** (el receptor: cien estaciones en un dial, que tocan canciones hechas con los slots).
- **16 slots de samples** y **3 bancos de fábrica**: OBJETO (el de siempre), DURO y GOLPE.
- **Grabar en el aparato** lo que entra por USB, lo que está sonando en el FM-1 (resample) o una pista, a tiempo con
  el compás; **capturar** lo que toca una estación de RADIO.
- **Subir WAV** desde el editor web o JIANT Studio, por el mismo cable; lo que subís entra afinado a su nota.
- **CHOP**: un loop cortado en sus golpes, listo para tocar como kit.
- **El secuenciador** de JIANT FM (hasta 64 pasos, un piano roll, EUCLID, FUGUE, automatización), **canciones**, SCENE,
  los efectos, un **secuenciador de stutter** y la matriz de modulación.
- **GEN**: un dado que te tira una parte para la pista elegida que encaja con las otras; en HOME, **OCT+** tira ideas en
  todas las pistas.

Las palabras de la portada: **SEÑAL** (el audio: lo que entra y lo que suena), **ESTACIONES** (RADIO: canciones hechas
con lo que captó el aparato, en un dial), **CAPTURA** (agarrar lo que está en el aire, en el próximo compás, en un
slot), **MUESTRAS** (fragmentos humanos captados: los de fábrica y tus grabaciones) e **INTERFERENCIA** (un golpe corre
de costado una franja de la imagen, como mucho tres veces por segundo).

**Lo que no está** (es de JIANT FM): los motores de síntesis (ANALOG, FM6, MATH, WAVE …), DRUM-X, DRONE CLAY, el
generador de canciones de HOME, JAM y TAKE. **Los proyectos de JIANT FM abren**: sus secuencias, canciones, efectos y
automatización quedan, y sus pistas pasan a ser motores de EAR.

## 2. Instalar, probar y conectar

Todo vive en **JIANT Studio** (elegí **EAR** arriba) y en la página propia de EAR adentro:

- **Emulador**: el mismo código del firmware en el navegador. Tocá la pantalla para prender el sonido. Cualquier
  navegador moderno; girá el teléfono para un panel más grande. El emulador no tiene entrada de audio: ahí REC solo
  puede grabar MAIN (y pistas sueltas).
- **Instalador**: pone la beta en el FM-1 por USB, desde Chrome en Android o en una computadora (con cable OTG en el
  teléfono). Pide permiso de MIDI (SysEx): aceptalo. El iPhone no tiene Web MIDI, así que no puede instalar. Hacé
  copia antes.
- **Editor**: sonidos, pasos, mezcla y la biblioteca del FM-1 desde la computadora o el teléfono, más la pestaña
  **SAMPLES** (ver [10](#10-samples-desde-la-computadora-el-editor-y-jiant-studio)).
- **Guía**: la guía corta de uso, en español y en inglés, actualizada con cada beta. En el aparato, **MENU › DISPLAY ›
  HELP** elige el idioma de la ayuda: ES, EN u OFF.
- **Studio › Samples**: los 16 samples del aparato o del emulador de EAR: escucharlos, bajarlos como WAV, reemplazarlos,
  afinarlos, cortar loops en kits, guardar en la flash.

Al prender, la pluma dibuja una cóclea (una espiral) y escribe **JIANT EAR**; MENU › ABOUT también dice JIANT EAR.

## 3. El panel

Los mismos controles que en JIANT FM:

| Control | Hace |
| --- | --- |
| **ALGORITHM** | Elige la pista (T1–T6; T5 y T6 solo con GLO › SYSTEM › TRACKS 6). |
| **Botones de sección** (HOME, EDIT, ENV, LFO, FX, SEQ, SCL, ARP, GLO, SAVE) | Abren su sección (su "sala"). Adentro, otro toque va al grupo siguiente. |
| **SELECT** | Recorre las páginas de la sección. Se frena en los extremos. |
| **KNOB 1–4** | Los cuatro bloques de abajo de la pantalla: cada uno muestra su nombre y su valor en grande, y una bolita sobre una línea marca dónde está la perilla. |
| **PRESETS** | Los sonidos de la pista. La lista recorre los cinco motores, así que PRESETS también cambia el motor. **EDIT apretado + PRESETS**: el primer sonido del motor siguiente / anterior. En SEQ › STEP mueve el cursor de paso. |
| **OCT+ / OCT−** | La octava del teclado; en las páginas y mensajes que lo piden, **OCT+** lo hace y **OCT−** cancela o deshace. |
| **PLAY / REC** | Arrancar / parar; armar la grabación, como en JIANT FM. |
| **Las teclas** | Tocan la pista elegida: el kit de DRUM-S, SAMPLER y GRAIN a la altura de la nota, EXT afinado a la nota, RADIO según su modo KEYS. |

**El renglón de arriba.** Arriba de la pantalla, un renglón de bloques muestra la pista, un bloque por pestaña (la
abierta prendida, con su página, por ejemplo DELAY 1/3) y el tempo. Mientras girás una perilla, el renglón dice qué
hace. Si mantenés una capa, ahí también se ve el tempo. Si tocás 3 o más notas a la vez en una pista melódica, arriba
aparece el **nombre del acorde**, con su fundamental y extensiones (CMAJ7, DMIN7, G7-9, C/E; menor se escribe MIN y
bemol con guion).

Las capas de JIANT FM andan como allá (manteniendo un botón): **FX** los efectos punch-in en las teclas, con **KNOB 1**
el **DJ FILTER** maestro y **KNOB 2–4** las macros M2–M4; **GLO** mutes, solos y UNDO (GLO + G4); **SAVE** las partes
de la canción en vivo; **SEQ** apretado: SEQ EDIT; **HOME** apretado: el MENU.

**PUNCH KEYS.** En cualquier página de SEQ, mantené **SEQ** y tocá **FX** para prenderlo o apagarlo (también está en
**MENU › AUDIO › PUNCH KEYS**; la pantalla dice PUNCH KEYS ON / OFF). Prendido, las teclas que tienen un efecto de
punch-in (de D4 a F5: OCT−, OCT+, HALF, DECAY, STUTTER, ATK, ARP, RND, y LOOP 3 en G#4) dejan de tocar nota y aplican
su efecto **solo a la pista elegida** mientras las apretás, sin mantener FX. Al soltar, se va. Las demás teclas siguen
tocando notas.

**¿Sin ideas?**
- **HOME, OCT+** tira un patrón euclideano distinto en cada pista: la batería con su densidad y su giro, las melódicas
  como bajo, acordes, melodía y arpegio, y sus sonidos. Apretalo hasta que algo te guste; **OCT−** deshace. Después se
  ajusta en SEQ › EUCLID. Con una pista **DRUM-S** elegida, OCT toca las octavas del kit: **OCT+** FILLS, OCT+ dos
  veces RATCH SETS, **OCT−** FLAM y KICK / TOM.
- **El dado de sonidos: EDIT apretado + SELECT** inventa un sonido nuevo para la pista según su rol (bajo, colchón o
  lead): el sample, el modo, la región, el tono, la envolvente y los efectos (en un kit, también cada golpe). La
  afinación se mueve solo por octavas, así sigue en la tonalidad. **OCT+** lo deja, **OCT−** vuelve al de antes,
  **SELECT** tira otra vez.

**La pantalla.** La pantalla del FM-1 se dibuja como un **panel de LEDs**: cada píxel una luz redonda con cuatro
niveles (apagada, tenue, media y llena), la letra una fuente de puntos de 5 × 7. En HOME los dibujos ocupan toda la
pantalla (caras captadas del aire, la cúpula de señal que sube, el escaneo que lee algo desconocido) y se mueven con el
sonido; cada motor tiene su figura en sus páginas (SAMPLER un resorte plano, GRAIN discos que giran, DRUM-S pelotas en
fila, EXT franjas que respiran con la entrada); la página FILTER dibuja la respuesta del filtro, y MIX y SENDS dibujan
cada pista como un fader finito. Un golpe corre de costado una franja de la imagen un instante, nunca más de tres veces
por segundo, y nada destella.
- **MENU › DISPLAY › COLOR**: **DOTS** (los LEDs apagados se siguen viendo), **DARK** (solo la luz) o **GLOW** (niveles
  medios más brillantes, un panel más suave). La versión en color (JIANT EAR Color) conserva los dibujos en color.
- **MENU › DISPLAY › FLASH**: cómo puede cambiar de color el fondo, como mucho 3 veces por segundo: **SOFT** (de
  fábrica) lo funde, **ON** corta, **OFF** lo deja quieto.

## 4. Las secciones y sus páginas

Lo que tiene cada sección en EAR (visto en las pantallas de la beta20, con los cambios de después anotados). Los grupos
son las pestañas; SELECT recorre todas las páginas.

| Sección | Grupos · páginas | Perillas |
| --- | --- | --- |
| **HOME** | **TRACKS** · LIFE · MACROS — **TRACK** — **SONG** (ARRANGE, ARRANGE 2) | TRACKS: LEVEL, PAN, DELAY, SPACE (envíos) de la pista elegida. LIFE: FILTER, TIMBRE, STEREO, FX. MACROS: M1–M4 con sus destinos (de fábrica M1 CUT, M2 REV, M3 DLY, M4 DIST). TRACK: las cuatro perillas HOME del motor (en una pista RADIO la KNOB 1 es el DIAL). ARRANGE: ROW, PART, BARS, SCENE. |
| **EDIT** | **SOUND**: las páginas del motor y **REC** (RADIO: **CAPTURE**) — **TONE**: LEVEL · FILTER — **FOCUS** (SAMPLER, GRAIN) — **PLAY** (SAMPLER, GRAIN) | Ver [5](#5-los-cinco-motores). LEVEL: GAIN, LEVEL, PAN. FILTER: TYPE, CUT, RES, IMAGE (la página dibuja la respuesta: LP, HP, BP, COMB). FOCUS: PARAM, su valor, SRC, AMT (un slot de MOD apuntado ahí). PLAY: POLY, GLIDE, UNISON, VEL. |
| **ENV** | **AMP** | ATTACK, DECAY, SUSTAIN, RELEASE. |
| **LFO** | **LFO** · LFO 2 · LFO DEST — **MOD** — **MOD SEQ** · MOD SEQ 2 | LFO: RATE, WAVE, MODE, FADE; después PHASE; DEST: PITCH, FILTER, SHAPE, AMP. MOD: SLOT, SRC, DEST, AMT. MOD SEQ: STEP, LEVEL, LEN, SLEW; después DIV. |
| **FX** | **SENDS** · CHORUS — **DIST** — **DELAY** (tres páginas) — **SPACE** (tres páginas) — **MST** (MASTER, EQ, TAPE) | Ver [12](#12-efectos-modulación-y-la-mezcla). |
| **SEQ** | **STEP** (cuatro páginas) — **EUCLID** (dos) — **FUGUE** — **AUTO** (dos) — **GEN** | STEP: STEP, LANE (DRUM-S) / NOTE, HIT, ACC; LEN, DIV, SWING, GATE; SPAN, FIT; PITCH, CHANCE, HUMAN, REC GRID. EUCLID: DENS, STEPS, ROTATE, LANE; ACCENT, GHOST, RATCHET, VARY. FUGUE: HEAD, RATE, DIR, INTVL. AUTO: PLAY, EVENT, LOCK, CLEAR; ROW, STEP, PARAM, VALUE. GEN: STYLE, DENS, SWING, SEED. |
| **SCL** | **KEY** — **CHORD** — **PROG** — **SCENE** | KEY: ROOT, SCALE, QUANT, ALL TRK. CHORD: CHORD, VOICING, STRUM, TRANS. PROG: PROG, LENGTH, EVOLVE, SKIP. SCENE: LEADER, TRACK, ROLE, CHORD. |
| **ARP** | **ARP** · ARP 2 | MODE, RATE, OCT, GATE; SWING, PROB, HOLD, ORDER. |
| **GLO** | **MIX** — **SENDS** — **SYSTEM**: GLOBAL · SYSTEM · KEY SPLIT · KEY SPLIT 2 · GLOBAL ENVELOPE | MIX: LEVEL, PAN, MUTE, BPM (un toque de OCT+: DJ FILT). SENDS: CHORUS, DELAY, SPACE. GLOBAL: BPM, SWING, CLOCK, TUNE. SYSTEM: TRACKS, LOAD, ROUTE, CPU. KEY SPLIT: SPLIT, LOW TRK, HIGH TRK, KEY CUT; LOW OCT, HIGH OCT, MIDI CH, MIDI CUT. GLOBAL ENVELOPE: ATTACK, DECAY, SUSTAIN, RELEASE (OFF en el medio). |
| **SAVE** | **PROJECT**: PROJECTS · PART SLOTS — **SOUND**: USER · PRESETS — **TOOLS** | PROJECTS: PROJECT (1–8), LOAD, ERASE, SAVE. PART SLOTS: PART (A–D), PLAY/EDIT, ERASE, SAVE. USER: SLOT (U01 …), LOAD, ERASE, SAVE. PRESETS: NO., ENG, FAV, LIST. TOOLS: TARGET (PROJECT, TRACK, SOUND, SONG, SYSTEM), ACTION, DO (OCT+); BANK. |

## 5. Los cinco motores

Cada motor tiene sus páginas de **SOUND** y una página **REC** (SRC, BARS, RATE, DO: la misma en todos; ver
[7](#7-rec-samplear-en-el-aparato)); RADIO tiene **CAPTURE** en su lugar. Girá SELECT en EDIT para recorrerlas. Al
prender, las pistas son **DRUM-S** (KIT), **SAMPLER** (BASS), **SAMPLER**, **GRAIN** (CLOUD), **SAMPLER** y **EXT**
(THRU); con TRACKS 4 (lo de fábrica) T5 y T6 duermen.

**Ninguna perilla queda muerta.** Si un modo no usa una perilla, le da otra tarea y su nombre cambia: en SAMPLER, fuera
de SLICE, SLICES pasa a ser **CYCLE** (cada nota toca la parte siguiente) y fuera de LOOP, XFADE pasa a ser **FADE**
(apaga el final del sample); en GRAIN OSC, DENSITY pasa a ser **SKIP** (saltea períodos); en GRAIN, FEEDBACK sobre un
slot repite los granos como un eco; en EXT, GAIN y WIDTH también cambian las voces.

**FEEDBK** (SAMPLER, DRUM-S y EXT) es feedback FM, como el de un operador de FM: la salida modula la lectura del propio
sonido. Poco le suma armónicos; la mitad lo lleva a una sierra; arriba, a ruido. Su intensidad sigue la nota.

**MORPH en SAMPLER, GRAIN y EXT.** Debajo de la pista suena otro slot (**TO**), que arranca con cada nota y a su altura;
**MORPH** dice cuánto. **BLEND**: XFADE pasa de uno al otro, LAYER los suma, RING los multiplica, FOLLOW le da al otro
la dinámica de la pista. **MOVE** lo mueve solo, de lento a rápido.

**RESAMPLE** graba una pista (T1 a T6), MAIN o la entrada en un slot (**TO**; THIS es el de la pista). Poné DO en
**GO** y apretá **OCT+**: si está sonando, arranca en el próximo compás. Probá grabar MAIN en un slot libre y usarlo en
MORPH.

**TRIM**: START y END marcan lo que queda. Con DO en **CUT**, OCT+ recorta; con DO en **SAVE**, OCT+ lo guarda en la
flash (con la música parada). Recortar un sample de la RAM libera lugar para grabar más.

### DRUM-S — una batería de samples

Ocho sonidos en las teclas y en la grilla de batería del secuenciador. El kit son los slots **1–8 (A)** o **9–16 (B)**.
Arriba de la pantalla aparece el sonido de la tecla que apretás. Teclas blancas desde la primera (F): KICK, SNARE,
CLAP, HAT, HAT ABIERTO, TOM, RIM, PERC, y otra vez desde el G del medio; las negras, los mismos 8 en orden.

| Página | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **KIT** | KIT (A 1-8, B 9-16) | TUNE | LENGTH | TONE |
| **MORPH** | MORPH | BLEND (XFADE, LAYER, RING, VEL, SPEC, SCALE, HIT) | TO (KIT, 1–16) | FEEDBK |
| **SHAPE** | STRETCH | SHIFT | TRANS | T.SRC |
| **TEXTURE** | CONTRAST | DENS | VARIA | FILTER |
| **KIT 2** | SPREAD | CHOKE | DESTROY | TARGET (el slot que usan REC y CHOP) |
| **REC** | SRC | BARS | RATE | DO |

- **SOUND** y **SOUND 2**: dos páginas más para editar cada golpe. La perilla 1 (**SOUND**) elige el golpe: KICK,
  SNARE, CLAP, CHAT, OHAT, TOM, RIM o PERC (con la música parada, tocar una tecla también lo elige). SOUND: **TUNE**,
  **DECAY**, **LEVEL** (al mínimo queda mudo). SOUND 2: **PAN**, **TONE**, **SLOT** (KIT es el suyo; 1–16 pone
  cualquier otro sample en ese golpe). El dibujo muestra los ocho golpes, el elegido grande, cada uno tan grande como su
  LEVEL, un punto en los editados. Se guarda con el proyecto; cargar otro preset de kit los vuelve a cero.
- **SOUND 3** (beta121–123): **SYNTH** y **FREEZE** del golpe elegido.
  - **SYNTH** 0–127 lleva el sample hacia el sonido de JIANT FM y JIANT BYTE. En el KICK y el TOM suma un cuerpo
    sinusoidal que barre de agudo a grave, con su click, y reemplaza la mitad de los graves del sample. En el SNARE y el
    RIM suma crack y bordonas. En el CLAP arma los tres golpes 808 con su cola.
  - **FREEZE** 0–127 congela el golpe a los 60 ms y lo estira infinito con su textura, como el estiramiento de Koala
    Sampler. El valor es el largo de la cola congelada, en lugar de DECAY.
- **Los pads en Noir** (beta126): KIT, TONE y las páginas SOUND muestran los ocho golpes como pads con su nombre. El
  elegido va en blanco y cada golpe lo llena desde abajo. En SOUND, cada pad muestra el número de slot que toca y su
  forma de onda (más brillante si le elegiste un SLOT).
- **PUNCH** (solo en kits): PUNCH sube el ataque y el cuerpo, SNAP el click, BOOM los graves, DRIVE satura. En 0 el kit
  queda como estaba.
- **MORPH**: cada golpe va del sonido A (el de su kit) al B, tanto como diga MORPH. **TO** elige el B: KIT es el mismo
  sonido en el otro kit (bombo con bombo); 1–16 es ese slot para todos los sonidos del kit. La pantalla muestra A arriba
  y B abajo, con su nombre; la barra del medio dice cuánto de cada uno suena.
- **BLEND**: SPEC va de A a B banda por banda, primero los graves. Para un B que no es batería (KEYS, BASS, PAD …):
  **SCALE** lo toca en la escala de la canción y cada sonido del kit arma su propia melodía según el paso en que cae
  (se repite en cada vuelta); **HIT** lo convierte en el golpe de su carril (bombo y tom: el cuerpo de B barrido hacia
  abajo y oscuro; caja, clap y rim: su medio con ruido; los hats: su parte aguda con ruido; cada uno con su caída corta).
- **Resample + MORPH**: en la página REC de cualquier pista poné SRC en MAIN (o T1–T6), elegí el slot en TARGET y
  grabá; después en DRUM-S poné TO en ese slot y subí MORPH: el kit se va transformando en lo que grabaste.
- **CHOKE**: el hat cerrado corta al abierto.
- **SHAPE** (deformar el kit; las cuatro perillas para todo el kit, automatizables, se guardan con el proyecto):
  - **STRETCH** −64…63: el largo del cuerpo sin cambiar su altura, x0,25 … x4 (0: como se grabó).
  - **SHIFT** −24…+24 semitonos: la altura del cuerpo sin cambiar su largo (TUNE sigue siendo el resample de siempre:
    altura y largo juntos).
  - **TRANS** −64…63: para arriba, el cuerpo se agacha debajo del transitorio y el ataque se destaca; para abajo, el
    transitorio baja (−64: el golpe entra en fade). Nunca sube el nivel por encima del sample.
  - **T.SRC** OFF, 1…16: los primeros 10 ms salen de otro slot (el click de un bombo sobre un pad, el chasquido de un
    redoblante sobre un tom), y el cuerpo propio del golpe entra en fade.
  - Los **primeros 10 ms** de cada golpe siempre suenan como se grabaron: STRETCH y SHIFT actúan solo sobre el cuerpo.
- **TEXTURE**:
  - **CONTRAST** −64…63: para arriba, las partes bajas de cada golpe bajan (más seco, con gate); para abajo, suben (la
    cola sostenida), nunca más allá del pico del golpe.
  - **DENS** (densidad) −64…63: el largo de los granos: para arriba una nube densa, para abajo borroso.
  - **VARIA** −64…63: cada golpe con su propia altura (± 1 semitono) y nivel. Para arriba cambia en cada golpe; **para
    abajo queda fijo por paso**, así cada paso del patrón tiene su variación y suena igual en cada vuelta.
  - **FILTER**: la ENV del kit sobre el filtro de la pista.
- **Sidechain**: cada golpe del KICK de una pista DRUM-S baja las otras pistas (ver [12](#12-efectos-modulación-y-la-mezcla)).
- Perillas de HOME: TUNE, DECAY, TONE, MORPH. Entre los presets: KIT, TIGHT, MORPH, RING, VEL.

### SAMPLER — un sample en las teclas

| Página | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **SAMPLE** | SLOT (1–16) | START | LENGTH | MODE (ONE, GATE, LOOP, PING, REV, SLICE, FREEZE) |
| **WARP** | TUNE (±24) | FEEDBK | TONE | DESTROY |
| **SHAPE** | XFADE | STRETCH | SHIFT | CONTRAST |
| **KEYS** | KEYS (PITCH, FIXED, SLOTS) | SLICES | SPREAD | CHOKE |
| **REC** | SRC | BARS | RATE | DO |

- **El C4 toca la octava donde vive el sample**: un bajo suena grave, un lead agudo, sin mover OCT.
- **MODE**: ONE toca hasta el final; GATE mientras tenés la tecla apretada; LOOP y PING repiten la región (PING de ida
  y vuelta); REV al revés; SLICE corta la región en SLICES, una por tecla; **FREEZE** (beta123) llega antes del final de
  la región y se queda ahí, estirado infinito con su textura, mientras mantenés la tecla (poné END donde hay sonido). La envolvente **ENV** actúa en todos: en ONE,
  REV y SLICE, REL al máximo deja sonar el sample entero.
- **XFADE** (LOOP): el final del loop se funde con su comienzo (potencia constante, hasta la mitad de la región), así
  cualquier pedazo loopea sin click. Fuera de LOOP es **FADE**.
- **SHAPE**: **STRETCH** alarga o acorta el sample sin cambiar su altura (x4 para cada lado), **SHIFT** mueve la altura
  ±24 semitonos sin cambiar el largo, **CONTRAST** para arriba baja las partes bajas (más seco, cortado), para abajo las
  sube (la cola sostenida). Los primeros 10 ms siempre suenan como se grabaron. No actúan sobre REV ni PING. Presets:
  **SLOWPAD** y **OCTKEYS**.
- **KEYS**: PITCH toca el sample a la nota; FIXED la misma altura en todas las teclas; SLOTS un slot en cada tecla.
- El dibujo: el sample es un resorte plano, juntito en el medio cuando calla, que se estira y crece cuando suena; los
  postes son START y el final, cada voz una pelota donde lee.
- Entre los presets: KEYS, PAD, VOX, BASS, BELL, CHOP, LOFI, RESO, RESAMPLE, SLOWPAD, OCTKEYS.

### GRAIN — granular, en estéreo

| Página | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **CLOUD** | SLOT (1–16, LIVE, MST) | POS | SIZE | DENS |
| **TUNE** | TUNE (la parte ±3 octavas) | FORMANT | GLIDE | DETUNE |
| **SPRAY** | SPRAY | SPREAD (paneo por grano) | DETUNE | REVERSE |
| **OSC FB** | PLAY (CLOUD, OSC) | FORMANT | FEEDBACK | SHIMMER |
| **TRAVEL** | TRAVEL (FWD, REV, PING, RAND, FREEZE) | SPEED | REGION | WINDOW (HANN, TRI, PERC, SWELL) |
| **REC** | SRC | BARS | RATE | DO |

- 4 voces de 6 granos cada una.
- **TUNE** (después de CLOUD) mueve la parte ±3 octavas, para bajos.
- **SLOT LIVE** granula el último medio segundo de la entrada USB; **SLOT MST** granula lo que tocan **las otras
  pistas**: un delay granular. Con LIVE, si entra audio por USB toma la entrada. El sonido propio de GRAIN no vuelve a
  entrar, salvo por **FEEDBACK**: cada eco a ese porcentaje del anterior, al 100 % los ecos se sostienen.
- **SHIMMER** sube algunos granos una octava; con FEEDBACK cada pasada sube otra, como una reverb shimmer. Probá los
  presets **ECHOES** y **HALO**.
- **PLAY OSC**: la nube como oscilador. Arranca un grano en cada período de la nota tocada, así la altura siempre es la
  de la tecla; SIZE es cuántos períodos dura un grano (1: un pulso que zumba; 2 o más: suave); **FORMANT** (±24
  semitonos) cambia el color, no la altura; POS, TRAVEL, SPEED y REGION se mueven por el sample como por una wavetable;
  DENSITY pasa a ser SKIP. Presets **OSC**, **SCANWAV**, **VOXSYN**.
- El dibujo: el sample es una tira de barras abajo, con POS … REGION en color, y cada grano un disco que sube desde
  donde lee.
- Otros presets: CLOUD, SHIMMER, FREEZE, STRETCH, SCAN, SCATTER, LIVE.

### EXT — la entrada USB, procesada

Lo que entra por USB (la computadora o el teléfono con USB IN+OUT, o una interfaz en HOST), tocado y ensuciado adentro
del FM-1.

| Página | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **INPUT** | THRU | GAIN | FREEZE | WIDTH |
| **PROCESS** | FEEDBK | TONE | DESTROY | VOICES |
| **VOICES** | SIZE | DELAY | KEYS (PITCH …) | TARGET (el slot que usan REC y CHOP) |
| **REC** | SRC | BARS | RATE | DO |

- **THRU** deja pasar la entrada (usalo para escuchar lo que vas a samplear).
- Las teclas tocan la entrada **afinada a la nota**: dos cabezales sobre el anillo en vivo. **FREEZE** congela el
  anillo.
- Entre los presets: THRU, HARMONY, OCTAVER, FREEZE, RESO, CRUSH, WIDE.

### RADIO — el receptor

Cien **estaciones** en un dial, de **87.50 a 107.48 MHz**, una estación cada 0,20 MHz. Una estación toca canciones una
atrás de otra, armadas con los samples de los slots (los de fábrica y tus grabaciones) al tempo: beats, bajo, acordes,
un lead y pedacitos de voz (fonemas, bajitos en la mezcla). Termina una canción y empieza otra, nunca dos veces la
misma. Entre dos estaciones hay **estática**: un soplido y el silbido de las vecinas; dejá quieto el dial y el aparato
engancha la estación. Los cortes de RADIO quedan en tono: los toms y percusiones del BEAT como se grabaron, las voces
por octavas.

| Página | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
| --- | --- | --- | --- | --- |
| **AIR** | DIAL | EXTREME | GAIN | KEYS (GATE, AIR, SEEK) |
| **PROCESS** | FEEDBK | TONE | DESTROY | PARTS |
| **STATION** | PITCH | SCAN | WEIRD | TARGET |
| **CAPTURE** | PAD | LEN | START | RATE |

- **DIAL** 0–999: la banda, de 87.50 a 107.48 MHz; cada muesca es una estación. En HOME, la KNOB 1 de una pista RADIO
  es el DIAL.
- **KEYS**: **GATE** el aire solo mientras apretás una nota; **AIR** todo el tiempo; **SEEK** una nota sintoniza otra
  cosa mientras la apretás; **PADS** las teclas blancas tocan los pads (ver abajo) y el aire calla.
- **PARTS**: qué parte de la canción escuchás: FULL, BEAT, BASS, CHORDS, LEAD, VOICES, NOBEAT.
- **SCAN**: el dial camina solo, una estación cada 8 a 1 compases.
- **WEIRD**: las canciones se ponen frenéticas, tipo IDM.
- **FEEDBK · TONE · DESTROY**: el mismo procesamiento que EXT, sobre el aire.
- **TARGET**: el slot donde graba la captura en audio.
- El sonido de las canciones (beta119): el bajo es un sinte propio, afinado (antes era el DRONE estirado); los acordes
  suenan más arriba, sin barro, y el acorde anterior se apaga solo bajo el nuevo; el bombo baja el bajo y los acordes
  (más en HOUSE y TECHNO); las variaciones solo suman golpes fantasma, nunca sacan uno; la intro arranca con la
  batería sola.
- **Hasta dos pistas RADIO** a la vez (una tercera comparte el receptor de la segunda).

**Los pads: el sampler de ideas** (beta119)
- En cualquier página de RADIO, **mantené OCT+ y tocá una tecla blanca**: el pad de esa tecla agarra lo que suena ahora,
  desde su compás (o su tiempo, si LEN es menos de un compás). Son 16 pads, de F a G desde la tecla más baja de la
  octava. La pantalla dice **PAD n CAUGHT**; la tira de 16 cuadros muestra los pads (guardado: medio; sonando: lleno).
- Un pad no guarda audio: guarda el número de la canción, dónde empieza, su largo, la familia, EXTREME, WEIRD y PARTS
  (10 bytes). No gasta RAM y se guarda con el proyecto. Suena con los samples de los slots: si cambiás un slot, el pad
  cambia con él.
- **KEYS → PADS**: cada tecla blanca toca su pad desde el principio, en loop mientras la mantenés; otra tecla lo corta
  (un fundido de 3 ms). El secuenciador también los toca: grabá con REC y secuenciás los pedazos.
- **CAPTURE** (EDIT 4): **PAD** elige el pad que se ve; **LEN** (1/4, 1/2, 1, 2 o 4 compases) y **START** (el tiempo
  donde empieza) cambian ese pad; LEN es también el largo de la próxima captura. **RATE** es la calidad de la grabación
  en audio.
- **OCT+ solo** (sin tecla) graba en audio lo que suena en TARGET, LEN de largo, para tocarlo en SAMPLER o DRUM-S.
  **OCT−** corta TARGET en un kit.

## 6. Samples: slots y bancos

- **16 slots.** 1–8 son el kit: KICK, SNARE, CLAP, CHAT, OHAT, TOM, RIM, PERC. 9–16 son sonidos para tocar: VOZ1, PAD,
  VOZ2, DRONE, VOZ3, VOZ4, AMEN1, AMEN2 (voces, un pad, un drone y dos breaks, en todos los bancos). Los mismos roles están
  en los mismos slots en todos los bancos, así un patrón o un preset anda con cualquiera.
- **3 bancos de fábrica**, que se eligen en **SAVE › TOOLS › BANK** y se guardan con el proyecto:
  - **OBJETO** (el de siempre al prender): en 1–8 una caja de ritmos analógica clásica, sintetizada (bombo con caída
    de tono, caja, clap, hats cerrado y abierto, tom, rim y cowbell).
  - **DURO**: gabber, breakcore, drones, sintes.
  - **GOLPE**: batería real recortada de los stems de batería de Guido1291 (bombo, caja, clap, hats, tom, clave y
    shaker), de la librería libre «Stems, Loops, and Samples» (compartida en Reddit, r/WeAreTheMusicMakers, para usar
    libremente).
  Cambiar de banco cambia enseguida los slots que tienen un sonido de fábrica; un slot que grabaste o guardaste no se
  toca.
- Lo que grabás o subís **reemplaza al slot por encima del banco de fábrica**; **RESET** trae de vuelta el de fábrica.
- Cada slot guarda su sonido en **µ-law de 8 bits** (más limpio) o **ADPCM de 4 bits** (el doble de tiempo en el mismo
  lugar), a **44,1, 22,05 u 11,025 kHz**. Menos kHz: más tiempo, más lo-fi.
- **Dónde vive cada sample**: en la página REC, una tira de 16 cuadros abajo: rojo en RAM, sin guardar (se pierde al
  apagar); verde guardado en la flash; amarillo editado sin guardar; gris de fábrica. A la derecha, cuánta RAM queda, en
  segundos; si dice FULL, hacé SAVE o RESET de un slot.

## 7. REC: samplear en el aparato

La página **REC** de cada motor (EDIT 4: SELECT hasta la página con SRC, BARS, RATE, DO). Arriba dice de dónde graba
(USB, MAIN, T1 …) y a qué slot; amarillo mientras espera el compás, rojo mientras graba (la onda crece), y después la
onda del slot.

1. Conectá el FM-1 por USB. En la computadora o el teléfono elegí el FM-1 como salida de audio y poné lo que querés
   samplear. Para escucharlo antes, usá una pista con EXT en THRU.
2. **ALGORITHM**: la pista que lo va a recibir. **EDIT**, SELECT hasta **REC**.
3. Adónde va: **SAMPLER** y **GRAIN** graban en su **SLOT** (EDIT 1); **DRUM-S** y **EXT** en su **TARGET** (EDIT 3:
   KIT 2 / VOICES).
4. Poné las perillas:
   - **KNOB 1 SRC**: **IN** (lo que entra por USB), **MAIN** (lo que toca el FM-1: un resample, con efectos),
     **IN+MAIN**, **T1–T6** (una pista sola, con su LEVEL y PAN, sin los efectos de envío) o **THIS** (la pista que
     graba: en EXT, la entrada como la procesó EXT).
   - **KNOB 2 BARS**: de **1 BEAT** a **8 BAR**.
   - **KNOB 3 RATE**: **44K 8B, 22K 8B** (lo de fábrica), **11K 8B, 44K 4B, 22K 4B, 11K 4B**.
   - **KNOB 4 DO → REC**, y después **OCT+**. La perilla solo elige; OCT+ lo hace (el encabezado dice **OCT+: …**).
5. Con el secuenciador andando arranca en el compás siguiente (**REC AT NEXT BAR**); parado, enseguida. Cuando termina
   la pantalla dice **REC DONE** y el slot ya toca lo que grabaste.

**Mensajes**
- **CUT SHORT: TRY 4B OR 11K**: lo que pediste no entra en la memoria de grabación y se cortó; probá 4B o menos kHz.
- **NO ROOM: SAVE OR RESET**: la memoria está llena: guardá, o liberá un slot.

**Resample**: SRC MAIN graba lo que está sonando y lo vuelve a tocar en otra pista; T1–T6 saca una pista de la mezcla;
THIS en EXT graba lo que EXT le hizo a la entrada, así podés tocar un slot, procesarlo y volver a grabar encima, un
loop de desgaste. En una pista RADIO graba **CAPTURE** (ver [5](#5-los-cinco-motores)).

## 8. CHOP: un loop hecho kit

1. Poné el loop en un slot: grabalo, subilo, capturalo de RADIO, o usá el **AMEN1** de fábrica (slot 15).
2. En una pista **DRUM-S** poné **TARGET** (KIT 2) en ese slot; en SAMPLER o GRAIN, su **SLOT**.
3. En la página REC: **DO → CHOP**, y después **OCT+** (en RADIO: **OCT−** corta TARGET).
4. EAR encuentra hasta **8 golpes** y los pone en el **otro kit**: un loop en 9–16 va a 1–8, uno en 1–8 a 9–16. Una
   pista DRUM-S pasa sola a ese KIT. Los cortes se llaman CUT1 … CUT8.
5. Tocá las teclas o armá un patrón en SEQ: cada carril es un golpe del break.

Si el loop no tiene golpes claros (una pared de ruido, un pad), CHOP lo corta en **8 partes iguales**, como la grilla de
un sampler. Los cortes van a la RAM como una grabación: SAVE los guarda.

## 9. Guardar samples y volver a fábrica

- Lo que grabás o subís vive primero en la **RAM** (unos 50 KB). Suena enseguida, pero **se pierde al apagar**.
- **DO → SAVE + OCT+** (en REC) o **Guardar en el aparato** (en el editor o en Studio) lo pasa a la **flash**
  (188 KB). El secuenciador tiene que estar parado: escribir la flash calla el audio un momento. Después la RAM queda
  libre para grabar más.
- **DO → RESET + OCT+** le devuelve al slot su sonido de fábrica. Si estaba guardado, hacé SAVE después para que el
  cambio quede.
- Un corte de luz mientras guarda deja el banco vacío, nunca roto: vuelven los sonidos de fábrica.

## 10. Samples desde la computadora: el editor y JIANT Studio

**La pestaña SAMPLES del editor**
1. Abrí el Editor en Chrome (computadora o Android), conectá el FM-1 por USB y aceptá MIDI.
2. **SAMPLES** muestra los 16 slots: nombre, largo, formato, y si cada uno es de fábrica, está en RAM o guardado.
3. Tocá un slot y elegí o soltá un archivo: WAV, AIFF, MP3 o lo que abra el navegador.
4. Elegí la frecuencia (44,1 / 22,05 / 11,025 kHz) y el formato (8 bits o 4 bits). El editor lo pasa a mono, recorta el
   silencio del comienzo, lo normaliza y muestra la onda; ▶ lo toca como lo va a tocar el FM-1. También mide la nota del
   sonido y el slot entra **afinado a esa nota** (un sonido sin nota estable queda en C4).
5. **Enviar al slot**: el slot lo toca enseguida (el FM-1 dice **SAMPLE IN**). **Guardar en el aparato**: a la flash,
   queda al apagar (el secuenciador para un momento).

Un sonido más largo de lo que entra se corta con un fade, y el editor te avisa. Para llenar varios slots: subí,
guardá, subí más, guardá. La transferencia va a unos pocos KB por segundo.

**JIANT Studio › Samples**: los dos kits del aparato (o del emulador de EAR), slot por slot. Tocá una onda para
escucharla; bajala como WAV; soltá un archivo de audio en un slot (o tocá Reemplazar) para poner el tuyo, afinado a su
nota; **Afinar** mide un sonido que ya está en el aparato (una grabación) y afina el slot a su nota (un ruido, un golpe o
varias notas quedan como están; necesita la beta109 o más nueva); cortá un loop en un kit con CHOP; volvé a fábrica. Lo
que subís queda en RAM, en amarillo, hasta **Guardar en la flash**.

## 11. Secuenciador, GEN y canciones

- **SEQ**: STEP (hasta 64 pasos; PRESETS mueve el cursor), EUCLID, FUGUE, AUTO y GEN, como en
  [4](#4-las-secciones-y-sus-páginas). SEQ apretado es SEQ EDIT, como en JIANT FM; en una página de SEQ, SEQ apretado +
  FX prende o apaga PUNCH KEYS (ver [3](#3-el-panel)).
- **El piano roll**: en una pista melódica las páginas de SEQ muestran las notas como un piano roll. Cada fila es un
  semitono (las filas de teclas blancas con puntos, cada Do con su nombre a la izquierda); cada nota una cápsula tan
  larga como dura (sus pasos ligados, TIE, o si no el GATE de la pista); el acento una pelota en su cabeza, las otras
  notas de un acorde en otros colores. Abajo un punto por paso, más grande en cada tiempo; la pelota con número es el
  paso que editás (perilla STEP); la banda inclinada es el paso que suena. Arriba dice el paso y su nota, por ejemplo
  «PASO 6 C2». En una pista DRUM-S la grilla de STEP muestra todos los sonidos del kit.
- **EUCLID como modificador**: ROTATE, HITS y STEPS reforman lo que una pista ya toca.
- **GEN, el dado** (la quinta pestaña de SEQ): una tirada escribe dos compases **solo en la pista elegida** (la elige
  ALGORITHM): batería, un bajo (siguiendo al bombo), acordes o una melodía, según su lugar entre las pistas, en la
  tonalidad de cada pista (ROOT, SCALE).
  - **KNOB 1 STYLE** (entre ellos BOOM, HOUSE, TECHNO, BREAK, DUB, AFRO). **KNOB 2 DENS**: cuánto suena. **KNOB 3
    SWING**. **KNOB 4 SEED**.
  - Girar una perilla vuelve a tirar con el valor nuevo; la misma semilla da la misma tirada.
  - **OCT+**: otra tirada. **OCT−**: vuelve a lo que había antes de empezar a tirar.
  - No tira mientras suena una canción.
- **Proyectos y canciones**: **8 proyectos** (SAVE › PROJECTS), cada uno una canción: los sonidos, los 64 pasos de
  cada pista, la automatización y hasta 16 filas. Las **partes A–D** son las cuatro páginas de 16 pasos del editor de
  pasos (ALL: el patrón entero).
  - **ARRANGE** (HOME › SONG): una fila tiene su PART, sus BARS y su SCENE. **ARRANGE 2**, para la pista elegida en una
    fila: otra PART, una **VAR** (MUTE, THIN, FILL, HALF, REV, SHIFT, OCT+, OCT−, VAR 1–4) y un **SLOT** (otro sample o
    kit para esa fila).
  - **En vivo** (capa SAVE): F3–B3 tocan las partes A–D en el compás siguiente.
- **SCENE, CHORD, PROG, ARP** y los **punch-in de la capa FX** son los de JIANT FM.

## 12. Efectos, modulación y la mezcla

| Grupo de FX | Páginas y perillas |
| --- | --- |
| **SENDS** | SENDS: DIST, DELAY, SPACE, CHORUS (los de la pista elegida). CHORUS: RATE, DEPTH, STEREO, MIX. |
| **DIST** | DIST, TYPE, TONE, NOISE. |
| **DELAY** | TIME, FEEDBK, TONE, MIX — WIDE, PITCH, SCATTER, MOD — TYPE, PING, DRIVE, RIGHT. |
| **SPACE** | TYPE, SIZE, DAMP, PRE — DIFF, RATE, FILT, WIDE — los gates: SPACE, DELAY. |
| **MST** | CLIP, PUNCH, DUCK, D.REL — EQ: LOW, LO MID, HI MID, HIGH — TAPE, WOW. |

- **Una sola reverb, SPACE** (la ROOM de JIANT FM, con otro nombre); los proyectos que usaban SPRING, SHIMMER, RESO o
  CLOUD suenan con SPACE.
- La línea de delay es la mitad de la de JIANT FM (16.384 muestras: hasta unos 0,37 s a frecuencia completa), para
  dejar lugar a la grabación.
- **GATE y STUTTER** (beta121): el SLICER y su secuenciador de stutter (FX › STUT) se fueron. En la capa FX, la tecla
  que era **RPT 1/32** ahora es **GATE** (corta la mezcla a 1/16) y la que era **STRETCH** (F#5) es **STUTTER** (repite
  cada 1/4 de compás), mientras las mantenés, sobre todas las pistas.
- **Sidechain (DUCK) y PUNCH** (FX › MASTER): cada golpe del KICK de una pista DRUM-S baja las otras pistas (las DRUM-S
  no). **DUCK** dice cuánto (100 = −30 dB) y **D.REL** cuánto tarda en volver (40 a 600 ms). **PUNCH** engorda los
  golpes de DRUM-S: más cuerpo, sin pisar el pico ni la cola. El KICK es el primer sonido del kit (slot 1 en el kit A,
  9 en el B): cualquier sample que pongas ahí dispara el sidechain.
- **LFO, MOD, MOD SEQ, ENV, LIFE y MACROS** andan como en JIANT FM. Las rutas a CUT (la matriz, LIFE, la capa FX) van
  al FILTER de la pista en todos los motores.
- **GLO › SYSTEM › GLOBAL ENVELOPE**: ATTACK, DECAY, SUSTAIN y RELEASE escalan la envolvente de todas las pistas a la
  vez (OFF en el medio las deja como están).
- **USB, MIDI y MIDI Bluetooth**: como en JIANT FM (audio USB de entrada y salida, MIDI TRS, MIDI BLE).

## 13. Capacidades

| Qué | Cuánto |
| --- | --- |
| Slots | 16 (y 3 bancos de fábrica) |
| Grabación en RAM, de una vez | unos 50 KB: 1,2 s a 44 kHz 8 bits, 2,3 s a 22 kHz, 4,6 s a 11 kHz; el doble en 4 bits |
| Banco guardado (flash) | 188 KB: unos 8,7 s a 22 kHz 8 bits o 14 s en 4 bits, repartidos entre los slots |
| Toma más larga | 8 compases (si entra en la RAM) |
| Fuentes de REC | la entrada USB, la salida del FM-1 (resample), las dos, una pista, o la propia pista (THIS) |
| RADIO | 100 estaciones, 87.50–107.48 MHz; una captura de 1, 2, 4 u 8 compases (un slot entra unos 3 s a 22K, 6 s a 11K) |
| Pistas / pasos | 6 pistas, hasta 64 pasos |
| GRAIN | 4 voces de 6 granos, desde un slot o en vivo: LIVE (la entrada) o MST (la mezcla), el último medio segundo |
| Proyectos | 8, cada uno una canción con hasta 16 filas |
| Subida desde el editor | unos pocos KB por segundo: un sonido de 1 s tarda segundos |

## 14. Las betas

Lo que trajo cada beta, de la más nueva a la más vieja (los cambios del firmware; la web y Studio cambiaron al lado).

- **beta129**: dos breaks nuevos de fábrica, **AMEN1** (slot 15, era LOOP) y **AMEN2** (slot 16, era BEAT), iguales en los tres
  bancos: un compás cada uno, listos para CHOP.
- **beta128**: **FREEZE** arreglado. SAMPLER congela donde el sample todavía suena, no en el silencio del final; DRUM-S:
  FREEZE es cuánto dura lo congelado (1: 0,5 s, 64: unos 5 s, 127: un minuto) y con SYNTH el cuerpo y los claps quedan
  congelados con el golpe; GRAIN LIVE y MST congelan lo que sonaba al tocar la nota.
- **beta127**: Noir: los casilleros de las perillas con el nombre más grande y el valor al doble; se fue la lista de
  páginas al cambiar de página.
- **beta126**: Noir conserva su pantalla LED y sus animaciones; solo los casilleros de las perillas, los pads de
  DRUM-S y la grilla de slots se ven nítidos. El valor de una perilla ya no aparece encima del dibujo: está en su
  casillero.
- **beta124–125**: en SAMPLES y TRIM, al girar SLOT aparece la **grilla de los 16 slots** (número, nombre, forma de
  onda y dónde vive cada uno: fábrica, RAM, guardado, editado); en DRUM-S, cada pad muestra su slot.
- **beta123**: **FREEZE**: el estiramiento infinito, en SAMPLER (MODE FREEZE) y en DRUM-S (SOUND 3).
- **beta121–122**: DRUM-S **SYNTH** por golpe (SOUND 3); el SLICER y FX › STUT se fueron; en la capa FX, **GATE** y
  **STUTTER** en lugar de RPT 1/32 y STRETCH.
- **beta120**: de JIANT FM V10.9.29: **COUNT-IN FREE** (MENU › COUNT-IN: el loop libre, el tempo sale de la primera
  vuelta y la toma empieza en la primera nota), **IN KEY** en los acordes diatónicos, y un proyecto abre en LOOP.
- **beta119**: RADIO: **los pads** (OCT+ y una tecla blanca capturan; KEYS PADS los toca; CAPTURE: PAD, LEN, START);
  canciones con bajo sintetizado, acordes sin barro, el ducking del bombo, grooves que no se rompen y una intro que
  arma; hasta dos pistas RADIO. Lugar: ui_play.c compilado por tamaño.
- **beta112–beta118**: la UI Noir más clara, los retoques de FM V10.9.16, la animación de Color, GLO › MIDI OUT (el
  canal de cada pista), la jerarquía de semitonos de Noir, el piano roll limpio, y ARRANGE como grilla de compases ×
  pistas con REC en ARRANGE y la perilla OCTAVE (EDIT › LEVEL, KNOB 4).
- **beta111**: PUNCH KEYS desde SEQ: en una página de SEQ, SEQ apretado + FX lo prende o lo apaga.
- **beta110**: **PUNCH KEYS** (MENU › AUDIO › PUNCH KEYS): las teclas de punch-in actúan sobre la pista elegida
  mientras las apretás.
- **beta107–beta109**: las canciones de RADIO vuelven a ser canciones; WEIRD frenético (IDM); samples afinados a su nota
  (el editor y Studio miden la nota de lo que subís; **Afinar** en Studio).
- **beta104–beta106**: las lecturas de las perillas en columnas sobre sus perillas; la grilla de pasos libre del nombre
  del carril; SCENE, SAMPLES y la lista de presets sin superposiciones.
- **beta103**: la página FILTER dibuja la respuesta del filtro; MIX y SENDS dibujan faders finitos.
- **beta102**: RADIO afinado (sus cortes tocan solo el BEAT, los toms y percusiones como se grabaron, las voces por
  octavas); la página **CAPTURE** (LOOP, START, SONG, RATE).
- **beta101**: las líneas finas se leen en la grilla de LEDs; mantener GLO sobre HOME ya no deja el dibujo de HOME
  debajo de las perillas; el encabezado de una capa mantenida muestra el tempo.
- **beta99–beta100**: dibujos más fluidos en el FM-1 (el SPI de la pantalla a ~20 MHz); la página **TUNE** de GRAIN
  (±3 octavas, FORMANT, GLIDE, DETUNE); cada 4.ª nota de GRAIN ya no queda muda.
- **beta93–beta98**: RADIO mejor sintonizado; fills y redobles del kit desde HOME (OCT en una pista DRUM-S); sin
  pantallas grises o negras en golpes y perillas; el FM-1 dibuja los puntos de LED, más brillantes y con una fracción de
  la CPU.
- **beta92**: el DIAL de RADIO, una estación por muesca; en HOME la KNOB 1 de una pista RADIO es el DIAL.
- **beta91** (la primera publicada después de la beta64): **RADIO**, el receptor, como quinto motor; la **pantalla de
  LEDs** (cuatro luces, la fuente de puntos de 5 × 7, COLOR DOTS / DARK / GLOW); **EUCLID como modificador**; las voces
  de RADIO como pedacitos de fonemas; los dibujos de HOME en toda la pantalla, entre ellos la cúpula de señal.
- **beta56–beta64**: la grilla de STEP de batería con todos los sonidos; **SCALE** y **HIT** en el BLEND de MORPH; el
  **identificador de acordes**; la animación del ARP; las pantallas PROJECT / SONG / TRACK, la selección del SEQ,
  **GEN por pista**; más movimiento en las pantallas, pieles.
- **beta46–beta55**: el **secuenciador de stutter** (FX › STUT) y su pantalla; el límite de la flash y **MENU ›
  DISPLAY › FLASH**; la tira de perillas abajo con números grandes y una bolita sobre una línea; dibujos nuevos.
- **beta44–beta45**: **MORPH en todos los motores**, **RESAMPLE**, SHIMMER y SPRAY arreglados; **ninguna perilla
  muerta** en ningún modo de motor.
- **beta34–beta43**: un **piano roll** de verdad en SEQ; los dibujos de los samples en movimiento; cada motor con su
  figura.
- **beta29–beta33**: una línea dice qué hace cada perilla mientras gira, se ve el sonido de cada tecla del kit; MORPH
  con destino (**TO**) y la pantalla A → B; **FEEDBK como feedback FM**; la envolvente en todos los modos de SAMPLER;
  **DUCK** y **PUNCH** otra vez, disparados por el KICK de DRUM-S; un bombo limpio y una reverb sin los graves del
  bombo.
- **beta21–beta26**: el banco de siempre **OBJETO** (beta26: un kit de caja de ritmos analógica clásica); **GOLPE** el
  kit de los stems (la librería libre de Guido1291); la beta25 arregla el cuelgue al prender de la beta24; beta22:
  **HOME, OCT+** ideas euclideanas en todas las pistas, OCT− deshace.
- **beta20**: un dibujo para cada página de FX y para las páginas de los motores.
- **beta19**: HOME como motion graphics, más contraste en las salas claras, el LFO en color.
- **beta18**: animaciones en la pantalla (confeti y glitch).
- **beta17**: **GRAIN sobre la mezcla** (SLOT MST, FEEDBACK, SHIMMER; presets ECHOES, HALO), **REC de una pista**
  (SRC T1–T6, THIS), **SHAPE en SAMPLER** (XFADE, STRETCH, SHIFT, CONTRAST; presets SLOWPAD, OCTKEYS).
- **beta16**: el gestor de **Samples** de JIANT Studio (escuchar, WAV, reemplazar, CHOP, fábrica, guardar).
- **beta15**: **CHOP**; en REC, DO elige y **OCT+** lo hace.
- **beta12–beta14**: el aspecto de sobreimpresión en las pantallas.
- **Antes**: los cuatro primeros motores y REC, los slots de 8 / 4 bits y el banco en flash, la canción liviana (8
  canciones, partes, ARRANGE 2), SHAPE / TEXTURE / T.SRC / SPEC en DRUM-S, el OSC de GRAIN y el XFADE de SAMPLER, los
  primeros bancos, GEN, la pestaña SAMPLES del editor, una sola reverb (SPACE), el arranque con la cóclea.

## 15. Límites y problemas

- **Una beta**: grabar por USB, subir WAV y guardar en la flash todavía necesitan pruebas en FM-1 reales.
- **El emulador no tiene entrada de audio**: ahí REC graba MAIN (y pistas sueltas), no IN.
- **El ADPCM de 4 bits es lo-fi**: los sonidos ruidosos y brillantes (hats, redoblantes, voces) quedan más limpios en
  8 bits.
- **Los sonidos de los bancos** se eligieron por análisis; si un sonido no te convence, se puede cambiar.
- **REC o CHOP durante una subida** frenan la subida en vez de escribir en el lugar equivocado.
- **Instalar**: Chrome en una computadora o en Android, un cable de datos directo; el iPhone no puede instalar (no tiene
  Web MIDI). Hacé copia de tus proyectos antes.
- **Volver a JIANT FM**: instalá JIANT FM con su propio instalador. EAR guarda sus samples en una zona de la flash que
  JIANT FM usa para otras cosas, así que no cuentes con que sobrevivan al cambio.

GPL-3.0 · Juan Jiant · basado en Felucca (Leo Kuroshita, Hügelton Instruments) · el kit de GOLPE, de la librería libre
«Stems, Loops, and Samples» de Guido1291 (compartida en Reddit, r/WeAreTheMusicMakers, para usar libremente).
