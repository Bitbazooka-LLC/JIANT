# Ondas curadas (un ciclo, .jwt)

16 ciclos de 128 muestras, 8 bits, lineal, para subir con el protocolo WAVE (`.jwt` v1: magic `JWT1`, 1 frame, `log2len` 7). El pico queda en 118 (±0.93 de la escala) y la continua está sacada. Cada ciclo es periódico: el salto del último punto al primero es el mismo que el de cualquier otro par de muestras vecinas, así que el empalme no agrega un click.

El firmware de hoy no las elige solas. Cuando exista el reemplazo de fábrica, se suben como un `.jwt` de un frame. Los ids 0..15 de fábrica no cambian.

| archivo | nombre | qué es |
| --- | --- | --- |
| 01-sine.jwt | SINE | seno |
| 02-tri.jwt | TRI | triangular, armónicos impares 1/k² |
| 03-saw.jwt | SAW | sierra, armónicos 1..28 en 1/k (el flanco es el de la sierra, limitado en banda) |
| 04-square.jwt | SQUARE | cuadrada, impares 1/k |
| 05-pulse25.jwt | PULSE25 | pulso al 25 % |
| 06-pulse12.jwt | PULSE12 | pulso al 12.5 % |
| 07-pulse37.jwt | PULSE37 | pulso al 37.5 % |
| 08-harm3.jwt | HARM3 | fundamental + 2ª y 3ª |
| 09-harm5.jwt | HARM5 | cinco armónicos en 1/k |
| 10-octave.jwt | OCTAVE | fundamental, octava y doceava |
| 11-vowel-ah.jwt | VOWEL AH | abierta (formantes bajos) |
| 12-vowel-ee.jwt | VOWEL EE | cerrada, energía más arriba |
| 13-vowel-oh.jwt | VOWEL OH | redonda, pocos armónicos |
| 14-softclip.jwt | SOFTCLIP | seno pasado por tanh, re-limitado |
| 15-folded.jwt | FOLDED | seno plegado una vez, re-limitado |
| 16-bell.jwt | BELL | 1, 3, 5, 8 y 12, cada vez más chicos |
