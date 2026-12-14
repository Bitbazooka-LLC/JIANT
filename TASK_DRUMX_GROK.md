# Tarea para Grok: DRUM-X (JIANT FM) — directivas completas

Juan pide que hagas vos el trabajo pesado. Esta sesión solo te deja las directivas.

- **Repo:** juanjiant-bit/JIANT.
- **De dónde partir:** `codex/v66-clean` en `95390fc` (V10.9.25, la pública).
- **Dónde trabajar:** una rama `grok/drumx-wave` hecha desde ese commit. No publiques nada sin el OK de Juan.
- **Al terminar:** mandá cada commit a `codex/v66-clean` y a `codex/visual-ui` (el mismo contenido en las dos). Cuando el CI "V23 editing and WEST beta" esté verde, publicá una beta siguiendo los pasos de `HANDOFF_GROK.md`.

## Reglas
- Nunca sacar nada en silencio.
- El CPU **no puede subir** para quien no usa la función. Medilo con el CPU TEST del Studio, o al menos con instrucciones por muestra en el bucle de la voz.
- Código de terceros: solo ideas.
- No poner ids de modelo en los commits.
- Los proyectos viejos tienen que abrir y **sonar igual**. Cuidado con el formato de guardado: project.c usa las secciones 'D' y 'F' para el kit.
- **Flash muy justa:** quedan unos 800 B libres en la imagen. Probablemente haya que liberar espacio:
  - el código muerto de JAM y TAKE (song_main.c: take_*, jam_poll, clip_launch, jam_switch… — ver el mapa en el commit 5b2103c);
  - o mover funciones de UI a `late_fns` en `tools/build.py`.
- Compilar: `AC79_SDK=/root/fw-AC79_AIoT_SDK JIELI_TOOLCHAIN=/root/.jieli/toolchain python3 tools/build.py`, y después `git checkout tools/audio_map.txt`.
  - Si cambiás código del sonido (drumx_voice.c), corré `FELUCCA_REPIN=1` y commiteá juntos `tools/audio_layout.txt` y `tools/audio_map.txt`.
  - Si aparece "layout gap … exceeds pinned address", agregá esa función de UI a `late_fns`.
- Tests: `cc -O1 -w -Itests -Ibuild/gen -Ifirmware/src tests/ui_test.c -lm` (tiene que decir "all passed"), además de `tests/drumx_test.c`, `tests/dx_math_test.c`, `tests/drumx_oct_test.c`, `tests/drum_voice_extensions_test.c` y `tests/voice_test.c`.
  - Antes de tocar nada, corrélos en la base: algunos tests que el CI no corre ya fallaban.

## 1) El volumen salta al doble o al triple (hacerlo primero, es chico)
- **Síntoma** (Juan): al pasar de las formas de onda nativas de DRUM-X a las wavetables "generadas en base a float", el volumen sube al doble o al triple.
- **Dónde mirar:**
  - `firmware/src/drumx_voice.c` `dx_layer` (~línea 143). Ahí, con una fórmula MATH (`fl = dx_fml[ln]`, de 1 a 48, F01–F48), el modulador pasa de `sine_i` a `lofi_float(...)`. Comparalo también con la ruta de la onda (`L->mode & 3`: `DXW_SINE`, `DXW_METAL`…) en `dx_run` (~línea 277).
  - En la UI, la WAVE FM / RATIO de SOUND 3 (`ui_dx.c`).
- **Qué hacer:**
  - Medí el pico y el RMS de una nota de DRUM-X con onda nativa y con F01–F48 en un arnés de host (modelo: `tests/dx_math_test.c`).
  - Normalizá la salida o el índice del modulador de las fórmulas para que el nivel percibido coincida con el de las nativas. Un factor por fórmula en una tabla chica alcanza; no lo calcules en tiempo real.
  - Los proyectos que ya usan fórmulas van a sonar más bajos. Avisale a Juan en las notas de la versión, o agregá una compensación si hace falta.

## 2) El selector de lado A/B, al principio de la edición
- **Hoy:** SIDE (A/B) está en **SOUND 4**, KNOB 2 (`ui_dx.c` ~líneas 28, 58, 132-136: `dx_ui_side`).
  - Las páginas: SOUND (LANE PITCH DECAY LEVEL), SOUND 2 (LANE NOISE COLOR PMOD), SOUND 3 (LANE MODE PM.TYPE SEND), SOUND 4 (LANE SIDE LAYER FEEDBK).
- **Juan quiere:** "debería estar al principio de las páginas de edición", porque hoy hay que ir a buscarlo.
- **Propuesta:**
  - SIDE pasa a la página **SOUND** (la primera), en un lugar visible. Por ejemplo, KNOB 1 = LANE y KNOB 2 = SIDE, corriendo PITCH, DECAY y LEVEL; o mostrando el lado en el título ("SOUND · A").
  - Que el lado elegido se vea en todas las páginas SOUND, por ejemplo con "A" o "B" grande en la cabecera.
  - No saques nada: si un parámetro se mueve de página, que siga existiendo.
  - Actualizá los tests de ui_test.c que cuentan las páginas o los parámetros de DRUM.
- Las páginas visuales (`ui.vis`) muestran los cuatro parámetros arriba (`ui_draw.c` `draw_vis_over`). Revisá que entren.

## 3) Una forma de onda distinta en A y en B, con MORPH entre las dos (lo importante)
- **Juan:** "Drum-x debería poder tener en cada lado A o B una forma de onda diferente y el morph debería ser en forma de onda: mapear el recorrido de un ciclo y hacer la interpolación entre puntos hacia los valores de la otra forma de onda. Que sea súper liviano. Y que los usuarios puedan subir sus wavetables a DRUM-X o generarlas en el Studio."
- **Hoy:** MORPH (EDIT 2, MRPH) interpola los **parámetros** entre los parches A y B del sonido. La forma de onda es `mode & 3` y no se interpola.
- **Diseño liviano recomendado:**
  - Cada lado (A y B) puede elegir una forma de onda: las nativas, más las tablas de un ciclo (por ejemplo 256 puntos de int16).
  - Si las dos son nativas, se usa la ruta de hoy, **sin costo extra**.
  - Solo si un lado usa tabla, el oscilador lee las dos tablas con la misma fase y mezcla: `s = a[i] + (((b[i] - a[i]) * m) >> 15)`, con `m` = MORPH en Q15. Puede ser con interpolación lineal entre puntos vecinos, o sin ella si alcanza.
  - Precalculá por bloque lo que se pueda: el puntero a cada tabla y `m`.
  - Las nativas como tabla: se pueden generar a 256 puntos una vez (en flash o en RAM en `pool`) para poder mezclarlas con cualquier tabla.
- **Tablas de usuario:**
  - Reusá lo que ya tiene WAVE: sus tablas de usuario U1–U6, el protocolo del editor (ver `web/EDITOR_PROTOCOL.md`, los comandos de wavetable de WAVE) y el almacenamiento (`tests/wt_store_test.c`).
  - Lo ideal es que DRUM-X pueda elegir esas mismas tablas, sin tablas nuevas en flash.
- **Studio:**
  - Juan quiere generarlas o subirlas desde el Studio (`web/studio/studio.js`).
  - Si ya existe una vista para subir tablas a WAVE, sumá "usar en DRUM-X".
  - Si no, ver `web/studio/presetlab.js` y el editor del Studio para subir a U1–U6.
- **Guardado:**
  - Agregá al kit (secciones 'D'/'F' de project.c) qué onda o tabla usa cada lado.
  - Los proyectos viejos abren con "nativa" en los dos lados.
  - Probá que un backup del Studio lo conserve (`tests/backup_test.c`).
- **Visual:** en SOUND 3, o donde esté MODE, que el dibujo muestre la forma de onda de A, la de B y la mezcla actual según MORPH.

## Al terminar, mandale a Juan
- Qué cambió y qué se mueve de lugar.
- Las mediciones de CPU antes y después, con y sin tablas.
- El link del instalador beta: https://juanjiant-bit.github.io/JIANT/preview/webapp/installer/
- Todo corto y en español rioplatense.
