# Curación del contenido de fábrica

Propuesta. Nada de esto está cableado al firmware: los proyectos viejos siguen sonando igual porque el binario no cambió. Los números salen de decodificar `WT_Z` y de renderizar con el motor del host (`lofi_float`, `dx_kit_load` + `dx_run_fx`, y `tests/hostsim` para los presets). Los WAV están normalizados a pico para escucharlos en el teléfono; el pico, el RMS y el borde crudos están en el `metrics.tsv` de cada carpeta.

El borde es el promedio de `|muestra − muestra anterior|`. Un seno limpio a este tono da un borde de ~770 con pico 24576. Más borde, a igual pico, es más filo / alias / click.

## 1. Qué es cada conjunto

### Ondas WAVE (`WT_Z`, 16 tablas)

| | |
|---|---|
| Dónde | `firmware/src/wave_tables.h`, lo arma `tools/gen_wave_tables.py` a partir de las fórmulas de JIANT BYTE (el CI no lo regenera: el header está commiteado) |
| Formato | 16 tablas, nombres fijos en código (`SINE` … `SATUR`). Cada una guarda 1, 2 u 8 cuadros de 128 muestras int8, Rice. `WT_ZSIZE` = 8186 bytes. `WT_KEPT` dice cuántos cuadros hay; el resto de la grilla de POS se copia o se mezcla |
| Cómo se usa | WAVE guarda el índice de tabla (A/B, 0..15) y POS. En cada nota `eng_wave.c` decodifica `WT_Z`. El proyecto no guarda el ciclo, guarda el id |

POS 0 es lo que suena al elegir la onda. Siete tablas (`SINE`, `FM2`, `FMR`, `DRIVE`, `ODD`, `FORMT`, `SINTR`) en ese cuadro son el mismo seno (correlación > 0.92). El carácter, cuando existe, está en otros cuadros de POS.

### Fórmulas MATH F01–F48

| | |
|---|---|
| Dónde | `lofi_float` en `firmware/src/eng_lofi.c` (el `switch`, casos 0..47). No es una tabla: son literales en el código |
| Formato | 48 fórmulas. F01 = caso 0. Las elige `ALGO >> 2` en MATH (WAVE = FLOAT) y, en DRUM-X, `dx_fml[lane]` 1..48 dentro de `dx_layer` |
| Ganancia | `DX_FGN[48]` en `drumx_voice.c` baja el golpe después, porque varias fórmulas medían hasta 14× el borde del FM nativo. No cambia el espectro, solo el nivel |
| Cómo se usa | El proyecto guarda el número (`ALGO`, o `'D' 'F'` con el id y el RATIO). La fórmula se evalúa en vivo |

F01 hoy no es un seno: lleva la envolvente del paso y salta de parcial (`t>>11 ^ t>>13`). En el render, pico 32702 y RMS 14057 (un seno tendría RMS ~0.71 del pico; este da 0.43).

BYTE (`lofi_byte`, B01…) es otro switch. No entra en este candidato.

### Presets y kits

| | |
|---|---|
| Presets | `static const preset_t` en cada `eng_*.c`. 229 en los motores que se pueden elegir (ANALOG 26, PHASE 16, MATH 13, VOICE 15, WHEEL 10, STRING 16, WAVE 26, DRUM 13, WEST 20, FM6 15, ADD 16, ANIMAL 31, INPUT 12). FM6 además tiene 8 voces en `tools/gen_fm6_patches.py` → `felucca_fm6.h`; el preset elige el slot y el proyecto se queda con la voz empaquetada |
| Kits | `DX_KITS[12]` en `drumx_voice.c` (8 lanes × modo + patch A/B de 5 bytes + LAYER). El preset 13, MATH LAB, no es un kit nuevo: carga DRUM-X, pasa las lanes a FM y les pone `DX_KFML` |
| Cómo se usa | Cargar un preset **copia** los parámetros al track (`apply_preset_to`) y, si es DRUM, copia el kit entero (`dx_kit_load`). El proyecto guarda `p[]`, el kit (`dx[8]`), layers, sends y los ids de fórmula. Al abrirlo se restauran esas copias, no se vuelve a leer la tabla de fábrica |

INPUT en el host da silencio: no hay señal de entrada. No es un preset roto.

## 2. Qué tan mal está

### Ondas, en POS 0

Medido sobre el cuadro que suena al elegir la tabla (`docs/curacion/data/waves_report.txt`):

- **PULSE** es silencio (128 ceros). El pulso aparece recién en cuadros más altos de POS.
- **SAWSQ** y **BITS** cierran el ciclo con un salto de 254 sobre un pico de 128: un click de escala completa en cada vuelta. **STEP** salta 128, **NOISE** 118. NOISE en POS 0 tiene 8 valores distintos: no es ruido, es una escalera gruesa.
- Siete tablas son el mismo seno. El spread de FM2 / DRIVE / ODD / SINTR (qué tanto se aleja el resto de la grilla del primer cuadro) está entre 0.00 y 0.12: mover POS casi no cambia el timbre. TRISY, FOLD, FORMT y NOISE sí se mueven (spread 0.8–1.0), pero el default sigue siendo pobre o, en FORMT, otro seno.

### Fórmulas

Render de 0.5 s, el reloj de FLOAT con un ciclo del seno cada 128 muestras (344 Hz), sin el lowpass del motor, para que el filo no quede escondido. Borde de un seno de referencia: ~770.

| | borde | pico |
|---|---:|---:|
| F34 | 13714 | 32767 |
| F13 | 11484 | 32644 |
| F24 | 9647 | 32767 |
| F29 | 9559 | 32767 |
| F48 | 7895 | 32767 |
| F11, F02, F42 | 4800–5700 | 32767 |

Varias están clavadas en 32767 (el seno a full) y el borde es 6–18× el de un seno. El catálogo no tiene un orden: un FM con el índice caminando, una melodía leída de un nibble random, un hash a full como “snare”, un kick y un pad mezclados. `DX_FGN` es el parche de nivel de eso (F13 queda en 68/128, F48 en 70/128).

### Kits

Los hats cerrados de DRUM-X, 909, 808, INDUSTRIAL, ACOUSTIC, DUB y TECHNO correlacionan entre 0.96 y 0.99: es un solo hat. El bell de DRUM-X, 909, BREAKS y LATIN PERC correlaciona **1.000** (los mismos cinco bytes; el cowbell de LATIN es el bell de DRUM-X). Los kicks y los snares sí cambian de kit.

En los 229 presets, por el host y en seco, una nota en C4:

- **ANALOG 808 COWBELL** es un tick de ~11 ms (pico 6505) y después silencio. RMS 44 en la nota: no hay cuerpo.
- **PHASE GROWL** tiene borde 4380 con RMS alto: el más filoso de los melódicos.
- **MATH BASS** e **INIT FLOAT** correlacionan > 0.98. El bajo promete saltos de parcial y el filtro del preset lo deja en un seno, al lado del init.
- **BYTEBEAT** y **BYTE SYNC** son la misma fórmula; en una sola nota el lock de tempo no se oye.
- **STRING NYLON** ≈ **INIT STRING**, **ADD ORGAN** ≈ **INIT ADD**, y **WEST** WIND / SEA / TAPE AIR se pisan. El resto de los melódicos, en esta medida, no está roto: hay que afinarlos de oído, no tirarlos.
- Los presets DRUM medidos por hostsim **no cargan el kit** (el host deja el kit de arranque y solo mueve las perillas). Esa correlación no dice que 909 y LATIN sean el mismo kit. La comparación de kits es la de `renders/*/kits/`.

## 3. Proyectos viejos

| Cambio | ¿Cambia un proyecto ya guardado? | Por qué |
|---|---|---|
| Presets (`preset_t`) y las 8 voces FM6 | No | El proyecto y el user preset guardan la copia de los parámetros y, en FM6, la voz empaquetada. La tabla de fábrica se lee al cargar el preset, en INIT, en el encendido y cuando el generador arma un sonido nuevo |
| `DX_KITS`, `DX_KFML`, layers de fábrica | No | El kit del tema está adentro del proyecto (`dx[8]`, `'D' 'L'`, `'D' 'F'`). Cargar el preset de fábrica copia el kit; abrirlo no |
| `WT_Z` o `WT_KEPT` | Sí, en todo WAVE que use una tabla 0..15 | El proyecto guarda el índice y POS. El ciclo se lee en vivo. U1..U6 son otra flash y no se tocan |
| Los `case` de `lofi_float`, o `DX_FGN` | Sí, en todo MATH con ese ALGO y en todo DRUM-X con ese id en `'D' 'F'` | El id se resuelve en vivo. `DX_FGN` además cambia el nivel aunque la fórmula quede igual |

No hay forma de costo cero en código que reemplace `WT_Z` o el `switch` y deje los proyectos viejos idénticos: el id apunta a datos vivos, y no hay un segundo banco. Agregar un banco o un byte de versión ya es código y flash.

Lo que sí se puede cablear después sin mover un proyecto viejo: los presets y los kits. El encendido, NEW PROJECT y el generador pasan a usar el contenido nuevo; un tema guardado no.

Los candidatos de ondas y de fórmulas quedan para cuando aceptes que F13 y la tabla FM2 dejen de ser los de hoy. Si se cablean las fórmulas, `DX_FGN` tiene que ir a 128 en las 48: el candidato ya viene nivelado, y la ganancia vieja los bajaría otra vez (el timbre no cambia, el golpe sí).

## 4. El candidato

Misma cantidad, mismo layout, sin código nuevo. No está incluido por ningún `.c` del firmware.

### Ondas — `docs/curacion/data/wave_tables_candidate.h`

16 ciclos diseñados, uno por nombre (el nombre vive en código y no se puede cambiar sin tocarlo). Pico int8 a 108, sin DC, armónicos enteros así el ciclo cierra. Rice con `KEPT` 1 en todas, como SINE hoy: **813 bytes contra 8186**. POS deja de mover esas tablas; es el mismo comportamiento que SINE ya tiene. El salto de costura más grande del set nuevo es 16 (FORMT), contra 254 en la fábrica.

Orden, de simple a denso: seno, FM 2:1 suave, FM 3:1, triángulo, sierra/cuadrada a 12 armónicos, tanh, ring 1×3, un fold, impares, pulso ~28 %, escalera de 8 con cruce, seno a 7 niveles, formante, banda plana hasta el armónico 16 (el “ruido” de un solo ciclo; un ruido de verdad no cierra), seno+tercera, saturación asimétrica.

### Fórmulas — `docs/curacion/data/fml_candidate.h`

Los mismos operadores (`S`, `PM`, la envolvente `E` del paso, `R[]`, `mulq15`, el `aux` del barrido). 48 casos, en este orden:

| | |
|---|---|
| F01–F08 | tonos estables: seno, FM suave, tercera, quinta, sierra, cuadrada, órgano |
| F09–F16 | movimiento lento: vibrato, trémolo, coro, FM que respira, gliss que cierra el ciclo, escala mayor, quinta, tríada |
| F17–F24 | pulsados con `E`: pizz, campana, mazo, madera, arpa, 5:2, parcial, FM 3:1 |
| F25–F32 | graves: sub, FM 1:1, sub+quinta, bombo, tom, redoblante, reese, sub+octava |
| F33–F40 | percusión corta: hat, shaker, rim, cencerro, clave, conga, güiro, metal |
| F41–F48 | pads: batido, quinta con trémolo, aire, formante, ring, acorde, riser, euclid suave |

El borde más alto del set nuevo es ~2200 (F40, F34, F18), contra 13714. F01 después es un seno (RMS 0.71 del pico).

Los presets FLOAT que conviene apuntar a esos roles, **junto** con el switch y no antes (si solo se cambia el ALGO, el preset nuevo cae en una fórmula vieja): `docs/curacion/data/math_preset_algos.tsv`. BYTE no se toca.

### Kits — `docs/curacion/data/kits_candidate.h`

12 kits + MATH LAB, el mismo `dx_lane_t`. A y B son el mismo instrumento; B un poco más agudo y más brillante, para que MORPH 64 sea el sonido y no un promedio de dos cosas distintas. Los hats dejan de ser el mismo metal a COLOR 127: 909 corto y alto, 808 largo y opaco, LOFI y HIP HOP en pasa-banda, LATIN con güiro de verdad en el cerrado. El bell de DRUM-X, el de 909 y el cowbell dejan de compartir los cinco bytes. GLITCH y MATH LAB usan fórmulas del tramo tonal (bombo F28, redoblante F30, hat F33, metal F40, tom F29) con ratios 1, 3/2 y 2.

`CAND_DRUM_E` son las perillas del preset DRUM (MORPH TUNE TONE DECAY NOISE SNAP BODY DRIVE) para que el kit se oiga sin el empujón de COLOR que tenían las copias.

El resto de los motores: dejar los presets que midieron bien. Cuando se pase a oído, alargar el cowbell (hoy es un tick), bajar el filo de PHASE GROWL, y separar NYLON de INIT STRING y ADD ORGAN de INIT ADD. No hace falta reescribir 229 sonidos para eso.

## 5. Escuchar

Todo está en `docs/curacion/renders/`, mono, 44.1 kHz, corto. ~10 MB.

Herramientas (no las usa el build): `docs/curacion/tools/curar_waves.py`, `audition.c` (se compila contra `tests/hostsim.c` después de `tools/gen_tables.py`, `gen_fm6_patches.py` y `gen_lyrics.py`), `score_presets.py`.

Un recorte para el teléfono, en crudo sobre la rama `grok/fm-curacion`:

- [F34 antes](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/before/fml/F34.wav) · [F34 después](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/after/fml/F34.wav)
- [F01 antes](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/before/fml/F01.wav) · [F01 después](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/after/fml/F01.wav)
- [F14 escala](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/after/fml/F14.wav) · [F28 bombo](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/after/fml/F28.wav)
- [PULSE antes (mudo)](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/before/W09_PULSE.wav) · [PULSE después](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/after/W09_PULSE.wav)
- [SAWSQ antes](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/before/W04_SAWSQ.wav) · [SAWSQ después](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/after/W04_SAWSQ.wav)
- [SENO después](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/after/W00_SINE.wav) · [FM2 después](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/after/W01_FM2.wav) · [NOISE después](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/after/W13_NOISE.wav)
- Bell idéntico: [kit 0](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/before/kits/k00_bell.wav) y [kit 1](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/before/kits/k01_bell.wav) · [bell nuevo](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/after/kits/k00_bell.wav)
- [hat DRUM-X antes](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/before/kits/k00_hatc.wav) · [hat 909 después](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/after/kits/k01_hatc.wav) · [808 kick después](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/after/kits/k02_kick.wav) · [güiro](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/after/kits/k10_hatc.wav)
- [cowbell, el tick](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/before/presets/ANALOG_25_808_COWBELL.wav) · [PHASE GROWL](https://github.com/juanjiant-bit/JIANT/raw/grok/fm-curacion/docs/curacion/renders/before/presets/PHASE_06_GROWL.wav)

Las 16 ondas, las 48 fórmulas y los cuatro golpes (kick, snare, hat cerrado, bell) de los 13 kits están en `before/` y `after/` con el mismo nombre.
