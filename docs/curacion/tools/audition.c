/* Host audition for the curation proposal. Not part of the firmware build.
 * Same sources as tests/hostsim.c: lofi_float, wv_step, dx_run_fx, dx_kit_load.
 *   audition fml-before OUTDIR
 *   audition fml-after  OUTDIR
 *   audition kits-before OUTDIR
 *   audition kits-after  OUTDIR
 * Waves are rendered by curar_waves.py (the factory decoder's int8 frames).
 * Writes mono 16-bit WAV, 44100 Hz. */
#define main hostsim_main
#include "../../../tests/hostsim.c"
#undef main
#include "../data/fml_candidate.h"
#include "../data/kits_candidate.h"

enum { AUD_FS = 44100, AUD_FML_N = 22050, AUD_KIT_N = 19845 };

static void wav_mono(const char *path, const int16_t *s, uint32_t n)
{
    FILE *f = fopen(path, "wb");
    uint32_t v;
    uint16_t a = 1, ch = 1, bits = 16, ba = 2;
    uint32_t sr = AUD_FS, br = AUD_FS * 2u;
    if (!f) { perror(path); exit(1); }
    fwrite("RIFF", 1, 4, f); v = 36 + n * 2u; fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); v = 16; fwrite(&v, 4, 1, f);
    fwrite(&a, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f);
    fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); v = n * 2u; fwrite(&v, 4, 1, f);
    fwrite(s, 2, n, f);
    fclose(f);
}

/* Peak-normalize to about -3 dBFS for phone listening. A near-silent buffer stays quiet. */
static FILE *met;

static void stats_add(const char *name, const int32_t *x, uint32_t n)
{
    uint32_t i, zc = 0;
    int64_t acc = 0, edge = 0, rms = 0;
    int32_t pk = 0, prev = 0;
    if (!met) return;
    for (i = 0; i < n; i++) {
        int32_t a = x[i] < 0 ? -x[i] : x[i], d = x[i] - prev;
        acc += x[i];
        rms += (int64_t)x[i] * x[i];
        if (a > pk) pk = a;
        if (d < 0) d = -d;
        edge += d;
        if (i && ((prev < 0 && x[i] >= 0) || (prev >= 0 && x[i] < 0))) zc++;
        prev = x[i];
    }
    fprintf(met, "%s\t%d\t%.1f\t%.2f\t%.1f\t%u\n", name, pk,
            (double)acc / (double)n, sqrt((double)rms / (double)n), (double)edge / (double)n, zc);
}

static void norm_write(const char *path, int32_t *x, uint32_t n, const char *tag)
{
    static int16_t y[48000];
    uint32_t i;
    int32_t pk = 1, fade = AUD_FS / 200;
    stats_add(tag, x, n);
    for (i = 0; i < n; i++) {
        int32_t a = x[i] < 0 ? -x[i] : x[i];
        if (a > pk) pk = a;
    }
    if (n > 48000u) n = 48000u;
    for (i = 0; i < n; i++) {
        int32_t s = pk < 80 ? x[i] : (int32_t)(((int64_t)x[i] * 23170) / pk);
        if (i + (uint32_t)fade > n) s = (int32_t)((int64_t)s * (int32_t)(n - i) / fade);
        if (s > 32767) s = 32767;
        if (s < -32768) s = -32768;
        y[i] = (int16_t)s;
    }
    wav_mono(path, y, n);
}

/* FLOAT at MOTION 64 (time x1) and TIME LOCK's pitch clock is not reproduced: t advances
 * 32 steps per cycle of a 128-sample period (fundamental 344.5 Hz). Same clock for every formula,
 * so level and spectrum compare. aux is the formula's own state, as on the device. */
static void render_fml(int32_t *y, uint32_t n, uint32_t f, int after)
{
    uint32_t i, tf = 0, tt = 0;
    int32_t aux = 0;
    const uint32_t ti = (32u << 24) / 128u;
    for (i = 0; i < n; i++) {
        uint32_t x = (tt << 8) | (tf >> 16);
        int32_t s = after ? fml_curated(f, tt, x, &aux) : lofi_float(f, tt, x, &aux);
        y[i] = s;
        tf += ti;
        tt += tf >> 24;
        tf &= 0xFFFFFFu;
    }
}

static void dump_fml(const char *dir, int after)
{
    static int32_t y[AUD_FML_N];
    char path[512];
    uint32_t f;
    for (f = 0; f < 48u; f++) {
        snprintf(path, sizeof path, "%s/F%02u.wav", dir, f + 1u);
        render_fml(y, AUD_FML_N, f, after);
        norm_write(path, y, AUD_FML_N, path);
        fprintf(stderr, "%s\n", path);
    }
}

/* One hit, morph 64, no knob offsets: the kit's own A/B middle. Blocks of CTL. */
static void render_hit(int32_t *y, uint32_t n, uint32_t lane, int32_t morph)
{
    dx_voice_t v;
    uint32_t done = 0;
    memset(&v, 0, sizeof v);
    v.trig = 1;
    while (done < n) {
        int32_t b[CTL];
        uint32_t k, m = n - done;
        if (m > CTL) m = CTL;
        dx_run_fx(&dx_kit[lane], &v, morph, 0, 0, 0, 0, 0, 0, b, m, 0);
        for (k = 0; k < m; k++) y[done + k] = b[k];
        done += m;
    }
}

static const char *const LANE_NM[8] = {"kick", "snare", "clap", "hatc", "hato", "tom", "rim", "bell"};

static void load_after_kit(uint32_t k)
{
    const cand_kit_t *K = &CAND_KITS[k];
    uint32_t l;
    memcpy(dx_kit, K->lane, sizeof dx_kit);
    memcpy(dx_lay, K->lay, sizeof dx_lay);
    memset(dx_wva, 0, sizeof dx_wva);
    memset(dx_wvb, 0, sizeof dx_wvb);
    dx_tone = 0;
    dx_hands = 0;
    for (l = 0; l < 8u; l++) {
        dx_fml[l] = K->fml[l];
        dx_frt[l] = K->frt[l];
    }
}

static void dump_kits(const char *dir, int after)
{
    static int32_t y[AUD_KIT_N];
    static const uint8_t lanes[] = {DV_KICK, DV_SNARE, DV_HATC, DV_BELL};
    char path[512];
    uint32_t k, i;
    for (k = 0; k < CAND_NKIT; k++) {
        if (after) load_after_kit(k);
        else dx_kit_load(k);
        for (i = 0; i < 4u; i++) {
            snprintf(path, sizeof path, "%s/k%02u_%s.wav", dir, k, LANE_NM[lanes[i]]);
            render_hit(y, AUD_KIT_N, lanes[i], 64);
            norm_write(path, y, AUD_KIT_N, path);
        }
        fprintf(stderr, "kit %u %s\n", k, after ? "after" : "before");
    }
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: audition fml-before|fml-after|kits-before|kits-after DIR\n");
        return 2;
    }
    {
        char mp[512];
        snprintf(mp, sizeof mp, "%s/metrics.tsv", argv[2]);
        met = fopen(mp, "w");
        if (met) fprintf(met, "name\tpeak\tdc\trms\tedge\tzc\n");
    }
    if (!strcmp(argv[1], "fml-before")) dump_fml(argv[2], 0);
    else if (!strcmp(argv[1], "fml-after")) dump_fml(argv[2], 1);
    else if (!strcmp(argv[1], "kits-before")) dump_kits(argv[2], 0);
    else if (!strcmp(argv[1], "kits-after")) dump_kits(argv[2], 1);
    else return 2;
    if (met) fclose(met);
    return 0;
}
