/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) CHOP: a loop into a kit. REC > DO > CHOP takes the engine's slot (a break recorded, uploaded or the
 * factory's LOOP), finds its hits and lays up to eight of them, in order, into the other kit's slots (the slot in 1..8:
 * 9..16; else 1..8), a cut each: from its hit to the next one. The cuts are copies in the RAM arena, as REC's takes
 * (SAVE keeps them, RESET brings a slot's factory sound back); a DRUM-S track then plays that kit (KIT A / B), the
 * break's hits on its lanes, the sequencer's grid ready to play them in another order.
 *
 * The hits (smp_chop_find): the slot's loudness a block (32 frames: 0.7 ms at 44.1 kHz, 2.9 ms at 11 kHz), the peak;
 * a hit where the block is loud (an eighth of the loudest at least) and jumps over the loudest of the six blocks
 * before it (half again as loud, and by a sixteenth of the loudest); at least 45 ms after the last one. More than eight: the eight that jump the most, in
 * their order. Fewer than three (a wall of sound, a pad): eight even cuts instead, as a sampler's grid. The cuts begin
 * at the block of the hit (whole blocks: ADPCM's are self-contained, copied as they are). */
#define CHOP_MAX 8u
#define CHOP_CAND 32u
static uint8_t chop_even;                               /* 1: the last CHOP cut evenly (no hits found) */
static uint32_t smp_chop_blk_peak(srd_t *r, const smp_t *s, uint32_t b)
{
    uint32_t i, m = 0;
    for (i = b * SMP_BLK; i < (b + 1u) * SMP_BLK && i < s->fr; i++) {
        int32_t v = srd_at(r, s, i);
        uint32_t a = (uint32_t)(v < 0 ? -v : v);
        if (a > m) m = a;
    }
    return m;
}
/* slot s's hits: their blocks, in order, into at[] (CHOP_MAX at most); their number */
static uint32_t smp_chop_find(const smp_t *s, uint16_t *at, uint32_t max)   /* (beta80: max, SAMPLER BEAT 16) */
{
    static uint16_t cb[CHOP_CAND], cs[CHOP_CAND];
    srd_t r;
    uint32_t nb = s->fr / SMP_BLK, b, gmax = 1, n = 0, last = 0, gap, i, j, k, hist[6];
    memset(&r, 0, sizeof r);
    for (b = 0; b < nb; b++) {
        uint32_t p = smp_chop_blk_peak(&r, s, b);
        if (p > gmax) gmax = p;
    }
    gap = (45u * (44100u >> s->sh) / 1000u + SMP_BLK - 1u) / SMP_BLK;
    memset(&r, 0, sizeof r);
    memset(hist, 0, sizeof hist);
    for (b = 0; b < nb; b++) {
        uint32_t p = smp_chop_blk_peak(&r, s, b), prev = 0;
        int32_t jump;
        for (i = 0; i < 6u; i++) if (hist[i] > prev) prev = hist[i];   /* (the loudest of the ~6 blocks before) */
        jump = (int32_t)p - (int32_t)prev - (int32_t)(gmax / 16u);
        if (p * 8u >= gmax && 2u * p > 3u * prev && jump > 0 && (!n || b - last >= gap)) {
            if (n < CHOP_CAND) { cb[n] = (uint16_t)b; cs[n] = (uint16_t)(jump > 65535 ? 65535 : jump); n++; }
            last = b;
        }
        hist[b % 6u] = p;
    }
    while (n > max) {                                   /* the weakest out, until eight (max) */
        for (k = 0, i = 1; i < n; i++) if (cs[i] < cs[k]) k = i;
        for (j = k; j + 1u < n; j++) { cb[j] = cb[j + 1u]; cs[j] = cs[j + 1u]; }
        n--;
    }
    for (i = 0; i < n; i++) at[i] = cb[i];
    return n;
}
/* the cut: slot src's blocks [b0, b1) into slot k, in the arena (the room checked); its name */
static void smp_chop_put(uint32_t k, const smp_t *src, uint32_t b0, uint32_t b1, uint32_t no)
{
    smp_t *s = &smp[k];
    uint32_t len = smp_fbytes((b1 - b0) * SMP_BLK, src->fmt);
    memcpy(smp_arena + smp_top, src->d + smp_fbytes(b0 * SMP_BLK, src->fmt), len);
    fm1_irq_off();
    s->d = smp_arena + smp_top;
    s->fr = (uint16_t)((b1 - b0) * SMP_BLK);
    s->sh = src->sh;
    s->fmt = src->fmt;
    s->root = src->root;
    s->tn = src->tn;
    s->user = 1;
    s->saved = 0;
    s->nm[0] = 'C'; s->nm[1] = 'U'; s->nm[2] = 'T'; s->nm[3] = (char)('1' + no); s->nm[4] = 0;
    smp_top += len;
    fm1_irq_on();
}
/* CHOP slot src: its hits into the other kit; the cuts made (0: none found), *dst0 the kit's first slot; -1 the room
 * (none fit) */
static int32_t smp_chop(uint32_t src, uint32_t *dst0)
{
    uint16_t at[CHOP_MAX];
    uint32_t n, i, d0 = src < 8u ? 8u : 0u, made = 0;
    const smp_t *s;
    src %= SMP_N;
    *dst0 = d0;
    if (!smp[src].fr) return 0;
    n = smp_chop_find(&smp[src], at, CHOP_MAX);
    if (n < 3u && smp[src].fr >= CHOP_MAX * 4u * SMP_BLK) {   /* (a wall of sound, no hits standing out: eight even
                                                         * cuts, as a sampler's grid) */
        for (i = 0; i < CHOP_MAX; i++) at[i] = (uint16_t)(i * (smp[src].fr / SMP_BLK) / CHOP_MAX);
        n = CHOP_MAX;
        chop_even = 1;
    } else
        chop_even = 0;
    if (!n) return 0;
    for (i = 0; i < CHOP_MAX; i++) smp_free(d0 + i);    /* (the kit's old takes out: the arena's room back; src is in the
                                                         * other kit: untouched, though it may have moved down) */
    s = &smp[src];
    for (i = 0; i < n; i++) {
        uint32_t b1 = i + 1u < n ? at[i + 1u] : s->fr / SMP_BLK;
        if (smp_fbytes((b1 - at[i]) * SMP_BLK, s->fmt) > SMP_ARENA - smp_top) break;
        smp_chop_put(d0 + i, s, at[i], b1, i);
        made++;
    }
    return made ? (int32_t)made : -1;
}
