/* SPDX-License-Identifier: GPL-3.0-only */
/* PUNCH-IN FX, pocket-operator style: hold FX, press a white key (16 of them, F3..G5) and the
 * whole mix goes through that effect while the key is held; release it and the mix comes
 * back. Beat-synced to the tempo; loops start on the grid of the running transport.
 * A mono ring of the mix (PUNCH_N samples, 0.74 s) feeds the loops, reverse, tape stop,
 * half speed, wobble and echo; the filters, crush and gate run in stereo. TAPE reuses the same ring with an adjustable
 * release. The original bank keeps its 64-sample crossfades. Runs in the audio ISR (mix_block, fx.c). */
#define PUNCH_N 32768u                    /* power of two */
/* the transport clock (core.h clk_pos) places the loops and the gate on the grid */
static uint32_t clk_samples(void) { return clk_pos / (uint32_t)song.g[G_BPM]; }   /* samples into the beat */
#define PUNCH_NFX 16u
enum { PX_LOOP4, PX_LOOP8, PX_LOOP16, PX_LOOP32, PX_STUT, PX_REV, PX_STOP, PX_HALF,
       PX_LPF, PX_HPF, PX_TEL, PX_CRUSH, PX_DOWN, PX_GATE, PX_ECHO, PX_WOBBLE };
static const char *const PUNCH_NAME[PUNCH_NFX] = {
    "LOOP 4", "LOOP 8", "LOOP 16", "LOOP 32", "STUTTER", "REVERSE", "STOP", "HALF",
    "LOW", "HIGH", "PHONE", "CRUSH", "ALIAS", "GATE", "ECHO", "WOBBLE"};
/* Keep the full 32768-sample ring without shrinking the plate or waves. */
static int16_t px_pool[14080] __attribute__((section(".pool")));
static int16_t px_low[11776] __attribute__((section(".lowram")));
static int16_t px_ram[PUNCH_N-NELEM(px_pool)-NELEM(px_low)];
static inline int16_t *px_slot(uint32_t index){
    unsigned i=index & (PUNCH_N-1u);
    if(i<NELEM(px_pool))return px_pool+i;
    i-=NELEM(px_pool);
    return i<NELEM(px_low)?px_low+i:px_ram+(i-NELEM(px_low));
}
static struct {
    volatile int8_t req;          /* effect asked for by the keys (-1 none), ISR keyboard_block */
    volatile uint8_t hold;        /* FX button held (UI main loop) */
    uint32_t keybit;              /* the key that started it */
    int8_t cur;                   /* effect playing (fading out when req differs) */
    int32_t g;                    /* wet gain Q15 */
    uint32_t w;                   /* ring write index */
    int32_t splice, last;         /* rejoin the paused history after FREEZE */
    uint32_t start, t, len;       /* loop / reverse: start index, samples since, length */
    uint32_t pre;                 /* loops: samples of dry still to go to the next division */
    uint32_t k, sub;              /* position in the loop; HALF: odd / even sample */
    uint32_t dspd;                /* tape stop: speed step per sample */
    uint32_t gp;                  /* gate: samples into the 1/16 step */
    uint32_t rp;                  /* tape stop / wobble: read position Q16 */
    uint32_t spd;                 /* tape stop speed Q16 */
    uint32_t lfo;                 /* wobble phase */
    int32_t held_l, held_r, hn;   /* downsample */
    int32_t f1l, f2l, f1r, f2r, f3l, f4l, f3r, f4r;   /* filter states */
    int32_t cut;                  /* sweep, 0..127 << 8 */
} punch = {.req = -1, .cur = -1};

static uint32_t beat_samples(void) { return (uint32_t)FS * 60u / (uint32_t)song.g[G_BPM]; }

static int32_t ring_raw(uint32_t i) { return *px_slot(i); }   /* the stored 16 bits (mix / 8) */
static int32_t ring_at(uint32_t i) { return ring_raw(i) * 8; }
static int32_t ring_q16(uint32_t p)                 /* read at Q16 position, linear (on the stored values: no overflow) */
{
    int32_t a = ring_raw(p >> 16), b = ring_raw((p >> 16) + 1u);
    return (a + (((b - a) * (int32_t)((p >> 1) & 0x7FFFu)) >> 15)) * 8;
}

#include "punch_tape.h"

static void punch_start(int32_t id)
{
    uint32_t beat = beat_samples(), len, ph = clk_samples();
    static const uint8_t DIV[8] = {1, 2, 4, 8, 6, 1, 1, 2};   /* loops: beat / DIV */
    int32_t fx = punch_core(id);
    punch.cur = (int8_t)id;
    punch.t = punch.lfo = 0;
    if (id >= 16) {
        tp_start(id, beat);
        if (fx >= 16) return;
    }
    len = fx <= PX_HALF ? beat / DIV[fx] : beat;
    if (len > PUNCH_N - 1024u)
        len = PUNCH_N - 1024u;
    if (len < 64u)
        len = 64u;
    punch.len = len;
    punch.pre = 0;
    punch.start = punch.w;
    if (fx <= PX_STUT && song.playing) {                /* on the grid: */
        uint32_t back = ph % len;
        if (len - back <= 1536u) {                      /* just before a division: from that one */
            punch.pre = len - back;
        } else {                                        /* else from the last division start */
            punch.start = punch.w - back;
            punch.t = back;
        }
    }
    punch.rp = punch.w << 16;
    punch.spd = 65536u;
    punch.dspd = 65536u / len + 1u;
    punch.sub = 0;
    punch.k = punch.t % len;
    punch.lfo = 0;
    punch.hn = 0;
    punch.cut = 127 << 8;
    punch.f1l = punch.f2l = punch.f1r = punch.f2r = punch.f3l = punch.f4l = punch.f3r = punch.f4r = 0;
}

/* the wet sample for the mono ring effects (after the ring got this sample); no divide per
 * sample: k is the position in the loop, counted up and wrapped */
static int32_t punch_ring_fx(int32_t fx)
{
    uint32_t len = punch.len, k = punch.k;
    int32_t y;
    switch (fx) {
    case PX_REV:
        y = ring_at(punch.start - k);
        break;
    case PX_STOP:
        y = ring_q16(punch.rp);
        punch.rp += punch.spd;
        punch.spd = punch.spd > punch.dspd ? punch.spd - punch.dspd : 0u;   /* to a stop in a beat */
        return ((y >> 3) * (int32_t)(punch.spd >> 4)) >> 9;
    case PX_WOBBLE: {
        int32_t d = 700 + (sine_i(punch.lfo) * 180 >> 15);
        punch.lfo += 4u * (0xFFFFFFFFu / FS);           /* 4 Hz */
        return ring_q16((punch.w << 16) - ((uint32_t)d << 16));
    }
    default:                                        /* loops, HALF */
        y = ring_at(punch.start + k);
        break;
    }
    if (fx != PX_HALF || (punch.sub ^= 1u) == 0u)       /* HALF: every other sample */
        punch.k = k + 1u >= len ? 0u : k + 1u;
    /* declick at the seams */
    return k < 64u ? (y * (int32_t)k) >> 6 : len - k < 64u ? (y * (int32_t)(len - k)) >> 6 : y;
}

/* the loops, STUTTER, HALF and REVERSE replay ring samples [start, start + len) (REVERSE: up to start,
 * backwards). The ring keeps recording the mix, and after PUNCH_N samples (0.74 s) the writer comes
 * round into that span: it skips those slots once the loop is captured, so a held loop plays for as
 * long as the key is held. The rest of the ring keeps recording (the next effect has its past). */
static int punch_owns(int32_t fx, uint32_t w)
{
    uint32_t d = w - punch.start, len = punch.len;
    if (fx < 0 || fx > PX_HALF || fx == PX_STOP || punch.pre)
        return 0;
    if (fx == PX_REV)
        return d >= 1u && ((d + len - 1u) & (PUNCH_N - 1u)) < len;
    return d >= len && (d & (PUNCH_N - 1u)) < len;
}

/* l, r: the mix before the master (fx.c mix_block), n samples, in place */
static void punch_process(int32_t *l, int32_t *r, uint32_t n)
{
    uint32_t i;
    int32_t want = punch.req;
    if (want >= 0 && tape_bank) want += 16;
    uint32_t beat, step, echo_d;
    tsvf_t c1, c2;
    if (punch.cur < 0 && want < 0 && !punch.splice) {                   /* idle: only the ring */
        for (i = 0; i < n; i++)
            *px_slot(punch.w++) = (int16_t)clamp((l[i] + r[i]) >> 4, -32768, 32767);
        return;
    }
    if (punch.cur < 0 && want >= 0)
        punch_start(want);
    int32_t fall = 512 * 256;
    if (punch.cur >= 16) {
        /* Smooth encoder changes over a few milliseconds. */
        tape.motion += (tape_knob[1] * 256 - tape.motion) / 8;
        if (punch.cur == TP_DRIVE) tape.trim = tp_drive_trim();
        tape.mix += (tape_knob[0] * 32768 / 100 - tape.mix) / 8;
        tape.tone += (tape_knob[2] * 256 - tape.tone) / 8;
        if (tape.mix < 8) tape.mix = 0;
        if (tape.mix > 32760) tape.mix = 32768;
        if (tape.tone > 25592) tape.tone = 25600;
        if (want < 0) {
            int32_t fade = tape_knob[3];
            fall = (32768 * 256) / (64 + 3 * fade * fade);
        }
    }
    beat = beat_samples();                              /* per block: no divide per sample */
    step = beat / 4u ? beat / 4u : 1u;
    echo_d = beat * 3u / 4u;
    if (echo_d > PUNCH_N - 64u) echo_d = PUNCH_N - 64u;
    if (punch.cur == PX_GATE)
        punch.gp = (song.playing ? clk_samples() : punch.t) % step;
    {   /* filter sweeps: per block */
        int32_t fx = punch_core(punch.cur);
        if (fx == PX_LPF && punch.g > 0)
            punch.cut = punch.cut > (34 << 8) ? punch.cut - 96 : 34 << 8;   /* closes over ~1 s */
        if (fx == PX_HPF && punch.g > 0)
            punch.cut = punch.cut > (88 << 8) ? punch.cut - 64 : 88 << 8;
        tsvf_coef(&c1, fx == PX_LPF ? punch.cut : fx == PX_HPF ? (127 << 8) - punch.cut + (40 << 8) : 96 << 8, 90);
        tsvf_coef(&c2, 58 << 8, 40);                  /* PHONE: low cut ~ 500 Hz */
    }
    for (i = 0; i < n; i++) {
        int32_t x = l[i], y = r[i], wl = x, wr = y, m = (x + y) >> 1;
        int32_t id = punch.cur, fx = punch_core(id);
        uint32_t target = want == id && id >= 0 ? 32767u : 0u;
        if (id != TP_FREEZE && !punch_owns(fx, punch.w))                   /* (a held loop keeps its material) */
            *px_slot(punch.w) = (int16_t)clamp(m >> 3, -32768, 32767);
        if (fx >= 16)
            tp_sample(id, x, y, &wl, &wr);
        else switch (fx) {
        case PX_LPF:
            wl = tsvf_lp(&c1, x >> 1, &punch.f1l, &punch.f2l) * 2;
            wr = tsvf_lp(&c1, y >> 1, &punch.f1r, &punch.f2r) * 2;
            break;
        case PX_HPF:
            wl = x - (tsvf_lp(&c1, x >> 1, &punch.f1l, &punch.f2l) * 2);
            wr = y - (tsvf_lp(&c1, y >> 1, &punch.f1r, &punch.f2r) * 2);
            break;
        case PX_TEL: {
            int32_t b = tsvf_lp(&c1, m >> 1, &punch.f1l, &punch.f2l);        /* < 2.5 kHz */
            b -= tsvf_lp(&c2, b, &punch.f3l, &punch.f4l);                   /* > 500 Hz */
            wl = wr = softclip(b * 4) >> 1;
            break;
        }
        case PX_CRUSH:
            wl = x >= 0 ? x & ~0x7FF : -((-x) & ~0x7FF);   /* towards zero: no offset */
            wr = y >= 0 ? y & ~0x7FF : -((-y) & ~0x7FF);
            break;
        case PX_DOWN:
            if (--punch.hn <= 0) {
                punch.hn = 8;
                punch.held_l = x;
                punch.held_r = y;
            }
            wl = punch.held_l;
            wr = punch.held_r;
            break;
        case PX_GATE: {
            uint32_t p = punch.gp;
            int32_t gg = p < step / 2u ? 32767 : 0;
            punch.gp = p + 1u >= step ? 0u : p + 1u;
            if (p < 64u) gg = (int32_t)p * 512;
            else if (p >= step / 2u && p < step / 2u + 64u) gg = 32767 - (int32_t)(p - step / 2u) * 512;
            wl = ((x >> 3) * gg) >> 12;
            wr = ((y >> 3) * gg) >> 12;
            break;
        }
        case PX_ECHO: {
            uint32_t d = echo_d;
            int32_t e;
            e = (ring_raw(punch.w - d) * 18000) >> 12;  /* (x 8 after: no overflow on a hot mix) */
            *px_slot(punch.w) = (int16_t)clamp((m + e) >> 3, -32768, 32767);   /* feedback */
            wl = x + e;
            wr = y + e;
            break;
        }
        default:
            if (fx < 0)
                break;
            if (punch.pre) {                            /* waiting for the division */
                if (!--punch.pre) {
                    punch.start = punch.w + 1u;
                    punch.k = 0;
                }
                break;
            }
            wl = wr = punch_ring_fx(fx);
            break;
        }
        if ((uint32_t)punch.g < target)
            punch.g = punch.g + 512 > 32767 ? 32767 : punch.g + 512;
        else if ((uint32_t)punch.g > target) {
            tape.fall_frac += fall;
            punch.g -= tape.fall_frac >> 8;
            tape.fall_frac &= 255;
            if (punch.g < 0) punch.g = 0;
        }
        int32_t gain = punch.g;
        if (id >= 16) {
            /* At full tone/mix the shared HALF, LOW and PHONE stay bit-exact. */
            int32_t tone = tape.tone >> 8;
            int32_t c = 256 + ((tone * tone * 6652) >> 10);
            if (tone < 100) {
                tape.shade_l += mulq16(wl - tape.shade_l, (uint32_t)c);
                tape.shade_r += mulq16(wr - tape.shade_r, (uint32_t)c);
                wl = tape.shade_l;
                wr = tape.shade_r;
            } else {
                tape.shade_l = wl;
                tape.shade_r = wr;
            }
            gain = mulq15(gain, tape.mix);
        }
        l[i] = x + ((((wl - x) >> 3) * (gain >> 3)) >> 9);   /* (no 32-bit overflow) */
        r[i] = y + ((((wr - y) >> 3) * (gain >> 3)) >> 9);
        if (id != TP_FREEZE) {
            /* Discontinuities at a stopped head would turn into ticks in
             * subsequent MIRROR/MEMORY reads. Only splice the ring, never dry. */
            if (punch.splice) {
                int16_t *slot = px_slot(punch.w);
                *slot = (int16_t)tp_blend(*slot, punch.last, punch.splice * 256);
                --punch.splice;
            }
            punch.w++;
        }
        punch.t++;
        if (punch.g == 0 && want != id) {                /* faded out: the next one, or none */
            if (id == TP_FREEZE) {
                punch.last = ring_raw(punch.w - 1u);
                punch.splice = 128;
            }
            if (want >= 0)
                punch_start(want);
            else
                punch.cur = -1;
        }
    }
}

/* the keyboard (seq.c keyboard_block) while FX is held: white key index 0..15, -1 = black */
static int32_t punch_key(uint32_t k)
{
    static const int8_t W[12] = {0, -1, 1, -1, 2, -1, 3, 4, -1, 5, -1, 6};   /* from F */
    int32_t i = W[k % 12u];
    return i < 0 ? -1 : (int32_t)(k / 12u) * 7 + i;
}
