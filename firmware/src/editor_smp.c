/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) SAMPLES over the editor's SysEx (web/EDITOR_PROTOCOL.md "SAMPLES"): the web editor turns a WAV into a
 * slot's blocks (mu-law 8-bit or IMA-ADPCM, smp.c) in the browser and sends them into the RAM arena, as REC would
 * record them; SAVE then puts them in the flash bank (smp_bank.c), as REC's SAVE. INFO's tag 'W' (0x57) says it is here.
 *   110 SMP (op, ..):
 *     op 0 LIST  ()                                  -> 0, rc, SMP_N, arena free (u21), bank free (u21),
 *                                                       per slot: user, saved, fmt, sh, root, frames (u21), name (5 B)
 *     op 1 BEGIN (slot, fmt, sh, root, frames u21, name 5 B) -> 1, rc   (the slot's old recording out: its space back)
 *     op 2 DATA  (offset u21, pack7 of the bytes)    -> 2, rc   (in order: offset the bytes so far)
 *     op 3 END   ()                                  -> 3, rc   (all of them: the slot plays it, from the arena)
 *     op 4 SAVE  ()                                  -> 4, rc   (the arena's recordings into the flash bank: stops the song)
 *     op 5 RESET (slot)                              -> 5, rc   (the factory's sound back)
 *     op 6 READ  (slot, offset u21, count u21 <= 448) -> 6, rc, pack7 of the slot's bytes [offset, offset+count)
 *                                                       (Studio's sample manager: hear a slot, save it as a WAV)
 *     op 8 TUNE  (slot, root, fine + 64)            -> 8, rc   (beta109: a recording's note, measured by the editor:
 *                                                       the root and 16ths of a semitone off it, -8 .. 7; rc 1 a
 *                                                       factory slot. BEGIN takes the fine tune too, a 14th byte; LIST
 *                                                       ends with each slot's, + 64)
 *     op 7 CHOP  (slot)                              -> 7, rc, cuts made, the kit's first slot (smp_chop.c; rc 6: no
 *                                                       hits, 2: no room)
 *   u21: three 7-bit bytes, LSB first. rc 0 done, 1 a bad request, 2 no room (the arena: SAVE or RESET first), 3 busy
 *   (a REC armed; SAVE: the song would not stop), 4 the flash failed, 5 out of order (no BEGIN, or a gap) */
enum { ED_SMP = 110 };
static struct { uint8_t on, slot, fmt, sh, root; int8_t tn; char nm[6]; uint32_t fr, len, pos, top; } ed_sm;
static int8_t ed_tn(uint32_t b) { return (int8_t)clamp((int32_t)b - 64, -8, 7); }
static uint32_t ed_u21(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 7 | (uint32_t)p[2] << 14; }
static void ed_b21(uint32_t v) { ed_b(v); ed_b(v >> 7); ed_b(v >> 14); }
static uint32_t ed_smp_bank_free(void)
{
    uint32_t k, n = 0;
    for (k = 0; k < SMP_N; k++)
        if (smp[k].user && smp[k].saved)
            n += smp_bytes(&smp[k]);
    return n < SB_SIZE ? SB_SIZE - n : 0u;
}
static uint32_t ed_smp_op(const uint8_t *a, uint32_t n)
{
    uint32_t k;
    switch (a[0]) {
    case 0:
        if (n != 1u) return 1;
        ed_b(0);
        ed_b(SMP_N);
        ed_b21(SMP_ARENA - smp_top);
        ed_b21(ed_smp_bank_free());
        for (k = 0; k < SMP_N; k++) {
            const smp_t *s = &smp[k];
            uint32_t j;
            ed_b(s->user); ed_b(s->saved); ed_b(s->fmt); ed_b(s->sh); ed_b(s->root);
            ed_b21(s->fr);
            for (j = 0; j < 5u; j++) ed_b((uint8_t)s->nm[j] & 0x7Fu);
        }
        for (k = 0; k < SMP_N; k++)                     /* (beta109: then each slot's fine tune, + 64) */
            ed_b((uint32_t)(smp[k].tn + 64));
        return 0xFFu;                                   /* (the reply written: rc 0 in it) */
    case 1: {
        uint32_t fr, len, j;
        if ((n != 13u && n != 14u) || a[1] >= SMP_N || a[2] > SMP_ULAW || a[3] > 2u || a[4] > 127u) return 1;
        fr = ed_u21(a + 5);
        if (!fr || fr > SMP_MAXFR || fr % SMP_BLK) return 1;
        if (srec.st != RQ_OFF) return 3;
        ed_sm.on = 0;
        smp_free(a[1]);                                 /* (its old recording out of the arena: room back) */
        len = smp_fbytes(fr, a[2]);
        if (len > SMP_ARENA - smp_top) return 2;
        ed_sm.slot = a[1]; ed_sm.fmt = a[2]; ed_sm.sh = a[3]; ed_sm.root = a[4];
        for (j = 0; j < 5u; j++) ed_sm.nm[j] = (char)(a[8 + j] >= 32u ? a[8 + j] : 0);
        ed_sm.nm[5] = 0;
        ed_sm.tn = n > 13u ? ed_tn(a[13]) : 0;
        ed_sm.fr = fr; ed_sm.len = len; ed_sm.pos = 0; ed_sm.top = smp_top;
        ed_sm.on = 1;
        return 0;
    }
    case 2: {
        static uint8_t buf[512];
        uint32_t c;
        if (!ed_sm.on) return 5;
        if (n < 6u) return 1;
        if (srec.st != RQ_OFF) { ed_sm.on = 0; return 3; }   /* (a REC armed writes at the arena's top too) */
        if (smp_top != ed_sm.top) { ed_sm.on = 0; return 5; }   /* (the arena moved meanwhile: a CHOP, a RESET: again) */
        if (ed_u21(a + 1) != ed_sm.pos) return 5;
        c = ed_unpack7(a + 4, n - 4u, buf, sizeof buf);
        if (!c || c > ed_sm.len - ed_sm.pos || ed_sm.len > SMP_ARENA - smp_top) return 1;
        memcpy(smp_arena + smp_top + ed_sm.pos, buf, c);   /* (past smp_top: no slot reads there yet) */
        ed_sm.pos += c;
        return 0;
    }
    case 3: {
        smp_t *s;
        if (!ed_sm.on || ed_sm.pos != ed_sm.len) return 5;
        if (srec.st != RQ_OFF) { ed_sm.on = 0; return 3; }
        if (smp_top != ed_sm.top) { ed_sm.on = 0; return 5; }
        s = &smp[ed_sm.slot];
        fm1_irq_off();
        s->d = smp_arena + smp_top;
        s->fr = (uint16_t)ed_sm.fr;
        s->sh = ed_sm.sh;
        s->fmt = ed_sm.fmt;
        s->root = ed_sm.root;
        s->tn = ed_sm.tn;
        s->user = 1;
        s->saved = 0;
        memcpy(s->nm, ed_sm.nm, sizeof s->nm);
        smp_top += ed_sm.len;
        fm1_irq_on();
        ed_sm.on = 0;
        ui_message("SAMPLE IN");
        return 0;
    }
    case 4:
        if (n != 1u) return 1;
        if (srec.st != RQ_OFF || ed_flash_stop()) return 3;
        ed_sm.on = 0;
        if (smp_bank_save()) return 4;
        ui_message("SAMPLES SAVED");
        return 0;
    case 5:
        if (n != 2u || a[1] >= SMP_N) return 1;
        if (smp_rec_busy(a[1])) srec.st = RQ_OFF;
        if (ed_sm.on && ed_sm.slot == a[1]) ed_sm.on = 0;
        smp_free(a[1]);
        return 0;
    case 6: {                                           /* READ: groups of a msb byte, then up to 7 bytes */
        uint32_t o, c, len, j;
        const uint8_t *d;
        if (n != 8u || a[1] >= SMP_N) return 1;
        o = ed_u21(a + 2); c = ed_u21(a + 5);
        len = smp[a[1]].fr ? smp_bytes(&smp[a[1]]) : 0u;
        if (c > 448u || o > len) return 1;
        if (c > len - o) c = len - o;
        d = smp[a[1]].d + o;
        ed_b(0);
        for (j = 0; j < c; j += 7u) {
            uint32_t k = c - j < 7u ? c - j : 7u, m = 0, i;
            for (i = 0; i < k; i++) m |= (uint32_t)(d[j + i] >> 7) << i;
            ed_b(m);
            for (i = 0; i < k; i++) ed_b(d[j + i]);
        }
        return 0xFFu;
    }
    case 8:                                             /* (beta109) TUNE: a slot's note, as the editor measured it */
        if (n != 4u || a[1] >= SMP_N || a[2] > 127u || !smp[a[1]].user) return 1;
        smp[a[1]].root = a[2];
        smp[a[1]].tn = ed_tn(a[3]);
        return 0;
    case 7: {
        uint32_t d0;
        int32_t r;
        if (n != 2u || a[1] >= SMP_N) return 1;
        if (srec.st != RQ_OFF) return 3;
        ed_sm.on = 0;
        r = smp_chop(a[1], &d0);
        if (r <= 0) return r ? 2u : 6u;
        ed_b(0); ed_b((uint32_t)r); ed_b(d0);
        ui_message("CHOP FROM STUDIO");
        return 0xFFu;
    }
    default:
        return 1;
    }
}
static int ed_smp_handle(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    uint32_t rc;
    if (cmd != ED_SMP || !n)
        return 0;
    ed_b(a[0]);
    rc = ed_smp_op(a, n);
    if (rc != 0xFFu)                                    /* (LIST wrote its own: rc 0, then the list) */
        ed_b(rc);
    return 1;
}
