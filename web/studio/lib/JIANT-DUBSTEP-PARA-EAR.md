# JIANT Dubstep (BYTE): un banco para la Librería de Studio

De la sesión de JIANT BYTE para la sesión de EAR (2026-12-21). Pedido de Juan:
un sample pack de dubstep con las referencias y los motores nuevos (DRUM-W y MUTANT de BYTE v1.9.6 beta),
como banco en JIANT Studio y para EAR.

## Qué hay en esta rama

- `web/studio/lib/jiant-dubstep-byte/`: 114 sonidos, FLAC 16 bit 44,1 kHz mono, 8,9 MB, en 9 carpetas
  (kicks, snares, claps, hats, percs, designed hits, drum loops 140, MUTANT one-shots F1, MUTANT loops 140 Fm).
- `web/studio/lib/library-jiant-dubstep.json`: el mismo esquema que `library.json`
  (`title`, `author`, `source`, `folders[].name`, `folders[].items[] {n, f, d}`). Las rutas `f` son relativas a `lib/`.
- No se tocó `studio.js` ni `library.json`: la rama es esta misma de beta128 más estos archivos.

## Qué falta (es de EAR, no lo hice)

1. Que la Librería lea más de una biblioteca (o sumar estas carpetas a `library.json`). Hoy el título y
   el texto `libLead` nombran solo a Guido1291: con dos bancos, cada uno con su título y autor.
2. Los loops de 140 son exactos (151200 muestras = 2 compases a 140) y loopean sin corte: si la Librería
   o un slot saben de BPM, marcarlos como loops a 140.
3. Los one-shots de MUTANT están en Fa1 (MIDI 29): para SAMPLER, la nota raíz es Fa1.

Los WAV de 24 bit originales los tiene Juan (el zip del chat).
