/* Candidate FLOAT formulas F01..F48. Same engine as eng_lofi.c lofi_float:
 * S(x) = sin(2 pi x / 8192), PM(y,k) = phase mod of k/16 turn, E = the step envelope,
 * R[] the just ratios, softclip / mulq15 already in the firmware. Not wired in.
 * Ordered simple tone -> motion -> pluck -> bass/kick -> perc -> pad.
 * Each case stays one expression family the current switch already uses. */
#pragma once
#define FML_S(x) sine_i((uint32_t)(x) << 19)
#define FML_PM(y, k) ((uint32_t)(((int32_t)(y) * (int32_t)(k)) >> 6))

static int32_t fml_curated(uint32_t f, uint32_t t, uint32_t x, int32_t *aux)
{
    static const uint8_t R[8] = {16, 18, 20, 21, 24, 27, 30, 32};   /* 1 9/8 5/4 4/3 3/2 5/3 15/8 2, Q4 */
    static const uint8_t SC[8] = {0, 2, 4, 5, 7, 5, 4, 2};           /* major up and back, indices into R */
    uint32_t st = t >> 11, fr = t & 2047u, d, r0;
    int32_t E = 32767 - (int32_t)(fr << 4), a, b, n;
    switch (f & 63u) {
    case 0: return FML_S(x) * 3 >> 2;                                                     /* F01 sine */
    case 1: return FML_S(x + FML_PM(FML_S(x * 2u), 3)) * 3 >> 2;                          /* F02 soft FM 2:1 */
    case 2: return FML_S(x + FML_PM(FML_S(x * 3u), 2)) * 3 >> 2;                          /* F03 soft FM 3:1 */
    case 3: return (FML_S(x) + FML_S(x * 3u) / 3) * 5 >> 3;                               /* F04 third */
    case 4: return (FML_S(x) * 2 + FML_S((x >> 4) * R[4])) / 4;                           /* F05 fifth */
    case 5: a = FML_S(x) + FML_S(x * 2u) / 2 + FML_S(x * 3u) / 3 + FML_S(x * 4u) / 4;
            return a / 2;                                                                 /* F06 soft saw */
    case 6: a = FML_S(x) + FML_S(x * 3u) / 3 + FML_S(x * 5u) / 5;
            return a * 3 >> 2;                                                            /* F07 soft square */
    case 7: a = FML_S(x) + (FML_S(x * 2u) >> 1) + (FML_S(x * 4u) >> 2) + (FML_S(x * 8u) >> 3);
            return a >> 1;                                                                /* F08 organ */
    case 8: return FML_S(x + FML_PM(FML_S(t << 1), 2)) * 3 >> 2;                          /* F09 vibrato */
    case 9: return mulq15(FML_S(x), 24576 + (FML_S(t << 2) >> 3));                       /* F10 tremolo */
    case 10: return (FML_S(x) + FML_S(x + (uint32_t)(FML_S(t << 1) >> 7))) * 3 >> 3;     /* F11 chorus */
    case 11: return FML_S(x + FML_PM(FML_S(x * 2u), 2 + (FML_S(t) >> 13))) * 3 >> 2;     /* F12 breathing FM */
    case 12: return FML_S(x + ((t & 4095u) << 1)) * 3 >> 2;                              /* F13 glide, seamless wrap */
    case 13: return mulq15(FML_S((x >> 4) * R[SC[st & 7u]]), E);                         /* F14 scale, one note a step */
    case 14: d = SC[(t >> 13) & 7u];
             return (FML_S((x >> 4) * R[d]) + FML_S((x >> 4) * R[(d + 4u) & 7u])) * 3 >> 3; /* F15 root + fifth */
    case 15: d = SC[(t >> 13) & 7u];
             return (FML_S((x >> 4) * R[d]) + FML_S((x >> 4) * R[(d + 2u) & 7u])
                     + FML_S((x >> 4) * R[(d + 4u) & 7u])) / 4;                           /* F16 triad */
    case 16: return mulq15(FML_S(x + FML_PM(FML_S(x * 2u), E >> 13)), E);                /* F17 plucked FM, index <= 4 */
    case 17: return mulq15((FML_S(x * 5u) + (FML_S(x * 7u) >> 1)) * 2 / 3, E);          /* F18 bell */
    case 18: return mulq15(FML_S(x + FML_PM(FML_S(x * 4u), 3)), E);                      /* F19 mallet */
    case 19: return fr < 220u ? FML_S(x * 6u) * (int32_t)(220u - fr) >> 8 : 0;          /* F20 wood tick */
    case 20: return mulq15(FML_S(x) + (FML_S(x * 2u) >> 2), E) >> 1;                    /* F21 harp */
    case 21: return mulq15(FML_S(x * 2u + FML_PM(FML_S(x * 5u), 2)), E);                 /* F22 5:2 chime */
    case 22: return (FML_S(x) + mulq15(FML_S(x * 3u), E)) >> 1;                          /* F23 partial struck */
    case 23: return FML_S(x + FML_PM(FML_S(x * 3u), 3 + (FML_S(t) >> 14))) * 3 >> 2;    /* F24 FM 3:1 slow */
    case 24: return FML_S(x >> 1) * 3 >> 2;                                              /* F25 sub */
    case 25: return FML_S(x + FML_PM(FML_S(x), 5)) * 3 >> 2;                             /* F26 FM bass 1:1 */
    case 26: return (FML_S(x >> 1) * 2 + FML_S((x >> 5) * 24u)) / 4;                     /* F27 sub + fifth */
    case 27: {                                                                            /* F28 kick */
        uint32_t k = fr < 900u ? (900u - fr) * (900u - fr) >> 6 : 0u;
        int32_t e = fr < 1600u ? (int32_t)(1600u - fr) : 0;
        *aux += (int32_t)k + 24;
        return sine_i((uint32_t)*aux << 13) * e >> 11;
    }
    case 28: {                                                                            /* F29 tom, tail near G3 */
        uint32_t k = fr < 400u ? (400u - fr) * (400u - fr) >> 8 : 0u;
        int32_t e = fr < 1400u ? (int32_t)(1400u - fr) : 0;
        *aux += (int32_t)k + 1600;
        return sine_i((uint32_t)*aux << 13) * e >> 11;
    }
    case 29: {                                                                            /* F30 snare: pitched body + noise */
        int32_t eb = fr < 380u ? (int32_t)(380u - fr) : 0;
        int32_t en = fr < 520u ? (int32_t)(520u - fr) * 50 : 0;
        n = (int32_t)((t * 2654435761u) >> 17) - 16384;
        a = FML_S(x * 2u) * eb >> 10;
        return (a >> 1) + mulq15(n, en > 20000 ? 20000 : en);
    }
    case 30: return (FML_S(x) + FML_S(x + (x >> 6))) >> 1;                               /* F31 reese */
    case 31: return (FML_S(x >> 1) * 3 + FML_S(x)) >> 2;                                 /* F32 sub + octave */
    case 32: {                                                                            /* F33 hat, short noise under a high partial */
        int32_t e = fr < 220u ? (int32_t)(220u - fr) * 110 : 0;
        n = (int32_t)((t * 2654435761u) >> 17) - 16384;
        return mulq15(n, e > 22000 ? 22000 : e) + (e ? (FML_S(x * 6u) >> 4) : 0);
    }
    case 33: {                                                                            /* F34 shaker */
        int32_t e = 18000 + (FML_S(t << 3) >> 2);
        n = (int32_t)((t * 2654435761u) >> 17) - 16384;
        return mulq15(n, e < 0 ? 0 : (e > 24000 ? 24000 : e));
    }
    case 34: return fr < 160u ? (FML_S(x * 5u) + (FML_S(x * 8u) >> 1)) * (int32_t)(160u - fr) >> 8 : 0; /* F35 rim */
    case 35: r0 = R[5];
             return mulq15(FML_S((x >> 4) * r0) + (FML_S((x >> 4) * R[2]) >> 1), E > 18000 ? 18000 : E); /* F36 cowbell */
    case 36: return fr < 140u ? FML_S(x * 5u) * (int32_t)(140u - fr) >> 8 : 0;          /* F37 clave */
    case 37: {                                                                            /* F38 conga */
        uint32_t k = fr < 360u ? (360u - fr) * (360u - fr) >> 6 : 0u;
        int32_t e = fr < 1200u ? (int32_t)(1200u - fr) : 0;
        *aux += (int32_t)k + 1500;
        return sine_i((uint32_t)*aux << 13) * e >> 11;
    }
    case 38: {                                                                            /* F39 guiro ticks, ramped */
        uint32_t u = t & 255u;
        return u < 36u ? FML_S(x * 7u) * (int32_t)(36u - u) >> 6 : 0;
    }
    case 39: return FML_S(x * 2u + FML_PM(FML_S(x * 5u), 2)) * 3 >> 2;                   /* F40 metal */
    case 40: return (FML_S(x) + FML_S(x + 48u + (uint32_t)(FML_S(t) >> 8))) >> 1;       /* F41 slow beat */
    case 41: return mulq15((FML_S(x) + FML_S((x >> 4) * R[4])) >> 1, 24576 + (FML_S(t << 1) >> 3)); /* F42 fifth trem */
    case 42: n = (int32_t)((t * 2654435761u) >> 18) - 8192;
             return (FML_S(x * 2u) >> 2) + mulq15(n, 5000 + (FML_S(t) >> 3));           /* F43 air */
    case 43: return (FML_S(x) >> 2) + (FML_S(x * 5u) + FML_S(x * 6u) + FML_S(x * 7u)) / 5; /* F44 formant */
    case 44: return (FML_S(x) * FML_S(x * 3u) >> 15) * 3 >> 2;                           /* F45 ring */
    case 45: d = SC[(t >> 14) & 7u];
             n = (int32_t)((t * 2654435761u) >> 19) - 4096;
             return (FML_S((x >> 4) * R[d]) + FML_S((x >> 4) * R[(d + 4u) & 7u])) / 3 + (n >> 2); /* F46 chord + air */
    case 46: return FML_S(x + ((t & 8191u) << 4)) * 3 >> 2;                              /* F47 slow riser */
    case 47: {                                                                            /* F48 soft euclid + chord */
        int32_t tick = ((st * 5u) & 7u) < 3u && fr < 160u ? (int32_t)(160u - fr) << 5 : 0;
        d = SC[(st >> 1) & 7u];
        n = (int32_t)((t * 2654435761u) >> 18) - 8192;
        b = (FML_S((x >> 4) * R[d]) + FML_S((x >> 4) * R[(d + 4u) & 7u])) / 3;
        return b + (mulq15(n, tick) >> 2);
    }
    default: return FML_S(x) >> 1;
    }
}
#undef FML_S
#undef FML_PM
