/* SPDX-License-Identifier: GPL-3.0-only */
/* TAPE performance bank. Original fixed-point designs inspired by CHOMPI TAPE
 * and TEMPO. Shares the punch history, no second tape or per-voice buffers.
 * The UI always passes a physical key (0..15). Only the audio side adds 16. */
enum {
    TP_WARP = 16, TP_DRIVE, TP_FLUTTER, TP_DRIFT,
    TP_FREEZE, TP_SCATTER, TP_MIRROR, TP_FIFTH,
    TP_SWAY, TP_PRISM, TP_CHIME, TP_DUCK,
    TP_GHOST, TP_BLOOM, TP_MEMORY, TP_CHAOS, TP_PEACH
};
static const char *const TAPE_KEYS[16] = {
    "warble", "drive", "flutter", "drift", "freeze", "scatter", "mirror", "fifth",
    "sway", "prism", "chime", "duck", "ghost", "bloom", "memory", "chaos"
};
static volatile uint8_t peach_on;
static volatile uint8_t tape_bank = 1, tape_knob[4] = {100, 50, 100, 0};

typedef struct {
    uint32_t pos, step;                 /* wrapping Q16 position and signed rate modulo 2^32 */
    int32_t pan;
} tape_head_t;

static struct {
    tape_head_t a, b;
    uint32_t hop, cross, scale, phase, unit, events;
    int32_t seed, slew, target, level, env, shade_l, shade_r;
    int32_t motion, mix, tone, fall_frac, trim;
} tape;

/* Raw 16-bit history units. A 0..32768 interpolant never overflows here. */
static inline int32_t tp_blend(int32_t a, int32_t b, int32_t frac)
{
    return a + (((b - a) * frac) >> 15);
}

static inline int32_t tp_read(tape_head_t *h)
{
    int32_t v = ring_q16(h->pos) >> 3;
    h->pos += h->step;
    return v;
}

/* Change heads at a beat subdivision. Leave space on BOTH sides for two
 * hops of travel, including the previous head's fade. No future reads. */
static void tp_next(int32_t id)
{
    uint32_t r = noise32(&tape.seed), n = tape.events++, hop = tape.hop;
    uint32_t delay = tape.unit, step = 65536u;
    int32_t pan = (n & 1u) ? 10000 : -10000;
    int32_t move = tape.motion >> 8;
    switch (id) {
    case TP_SCATTER:                                 /* flick small straight slices across the field */
        delay = hop * (1u + (((r >> 16) * (2u + (uint32_t)move / 5u)) >> 16));
        pan = ((int32_t)(r & 255u) - 128) * (40 + move);
        break;
    case TP_MIRROR:                                  /* breathe into the start of a reversed beat */
        step = 0u - 65536u;
        delay = 96u + (uint32_t)move * 24u;
        pan = pan / 2;
        break;
    case TP_PEACH: {
        /* Crossfade random octaves, fifths and slightly detuned unison. */
        static const uint32_t pitch[] = {32768, 65536, 98304, 131072};
        step = pitch[(r >> 20) & 3u] + ((r >> 8) & 511u) - 256u;
        delay = 2u * hop + 128u;
        pan = ((int32_t)(r & 255u) - 128) * 72;
        break;
    }
    case TP_FIFTH:                                   /* just fifth above the live notes */
        step = 98304u;
        delay = 2u * hop + (uint32_t)move * 42u;
        pan = pan * move / 100;
        break;
    case TP_PRISM:                                   /* octave above, with an alternating dotted tap */
        step = 131072u;
        delay = tape.unit * (2u + ((n & 1u) && move > 30));
        break;
    case TP_BLOOM:                                   /* a low bed and high glints overlap */
        step = n & 1u ? 131072u : 32768u;
        delay = tape.unit * 2u + ((r >> 24) * (uint32_t)move >> 2);
        pan = pan * 3 / 4;
        break;
    case TP_MEMORY: {                                /* step back through the last few subdivisions */
        static const uint8_t order[8] = {2, 3, 1, 4, 2, 5, 3, 1};
        delay = tape.unit * order[n & 7u];
        if ((int32_t)(r >> 25) < move) step = n & 1u ? 32768u : 0u - 65536u;
        break;
    }
    case TP_CHAOS: {
        static const uint32_t speeds[4] = {32768u, 65536u, 131072u, 0u - 65536u};
        step = (int32_t)(r >> 25) <= move + 25 ? speeds[(r >> 12) & 3u] : 65536u;
        delay = hop * (1u + ((r >> 16) & 7u));
        pan = ((int32_t)(r & 255u) - 128) * 125;
        break;
    }
    }
    /* Peach always starts 2 hops + 128 back. Even a 2x head with
     * detune stays behind the writer for the entire overlap. */
    uint32_t near = (step == 131072u || step == 98304u) ? 2u * hop + 4u : 4u;
    uint32_t far = PUNCH_N - 4u - (step == 0u - 65536u ? 4u * hop : step == 32768u ? hop : 0u);
    if (delay < near) delay = near;
    if (delay > far) delay = far;
    tape.a = tape.b;
    tape.b = (tape_head_t){(punch.w - delay) << 16, step, clamp(pan, -15000, 15000)};
    if (!n) tape.a = tape.b;
}

/* Compensate the soft clipper's increasing input gain at control rate. */
static inline int32_t tp_drive_trim(void)
{
    return 24576 * 256 / (512 + 14 * (tape.motion >> 8));
}

static void tp_start(int32_t id, uint32_t beat)
{
    memset(&tape, 0, sizeof tape);
    tape.seed = (int32_t)(punch.w | 0x5421041u);
    tape.motion = tape_knob[1] * 256;
    if (id == TP_DRIVE) tape.trim = tp_drive_trim();
    tape.mix = tape_knob[0] * 32768 / 100;
    tape.tone = tape_knob[2] * 256;
    tape.unit = beat / 4u;
    while (tape.unit > 7000u) tape.unit >>= 1;
    tape.hop = tape.unit;
    if (id == TP_SCATTER || id == TP_CHAOS) {
        tape.hop >>= (tape.motion > 75 * 256) ? 2 : 1;
    }
    tape.cross = (id == TP_SCATTER || id == TP_CHAOS || id == TP_MEMORY) ? 384u : tape.hop;
    tape.scale = 0x7fffffffu / tape.cross;
    tape.phase = tape.hop;
    if (id == TP_FREEZE) {
        punch.len = tape.unit * (tape.motion < 33 * 256 ? 4u : tape.motion < 67 * 256 ? 2u : 1u);
        punch.start = punch.w - punch.len - 1024u;
        punch.k = 0;
    }
}

/* Read two overlapping heads. Short overlaps keep the attacks for rhythmic
 * cuts. Long overlaps turn pitch changes into swells. */
static void tp_grains(int32_t id, int32_t *left, int32_t *right)
{
    if (tape.phase >= tape.hop) {
        tp_next(id);
        tape.phase = 0;
    }
    uint32_t k = tape.phase++;
    int32_t b = tp_read(&tape.b), p = tape.b.pan;
    int32_t l = mulq15(b, 16384 - p), r = mulq15(b, 16384 + p);
    if (k < tape.cross) {
        int32_t a = tp_read(&tape.a), q = (int32_t)((k * tape.scale) >> 16);
        p = tape.a.pan;
        l = tp_blend(mulq15(a, 16384 - p), l, q);
        r = tp_blend(mulq15(a, 16384 + p), r, q);
    }
    *left = l;
    *right = r;
}

/* New wet voices use a little direct sound for the low end. Buffers carry
 * mix / 8. Feedback is bounded before the history is written. */
static void tp_sample(int32_t id, int32_t x, int32_t y, int32_t *wl, int32_t *wr)
{
    uint32_t w = punch.w, t = punch.t, u = tape.unit;
    int32_t m = clamp((x + y) >> 4, -32768, 32767);
    int32_t move = tape.motion >> 8;
    int32_t l, r;
    switch (id) {
    case TP_WARP:
    case TP_FLUTTER:
    case TP_DRIFT: {
        int fast = id == TP_FLUTTER;
        if (!(t & (fast ? 2047u : 8191u)))
            tape.target = ((int32_t)(noise32(&tape.seed) >> 16) - 32768) * (move + 12);
        tape.slew += (tape.target - tape.slew) >> (fast ? 9 : 12);
        punch.lfo += fast ? 1080000u : 94000u;
        int32_t swing = sine_i(punch.lfo) * (move + 12);
        int32_t d = fast ? (swing >> 1) + (tape.slew >> 1) : swing * 3 + tape.slew;
        uint32_t p = (w - (fast ? 96u : 320u)) << 16;
        l = ring_q16(p - (uint32_t)d);
        if (id == TP_DRIFT) {
            r = ring_q16(p + (uint32_t)d - (170u << 16));
            *wl = (x + l * 3) >> 2;
            *wr = (y + r * 3) >> 2;
        } else {
            int32_t drop = fast ? clamp((tape.slew - 180000) >> 5, 0, 24000) : 0;
            l = (mulq15(softclip(l), 32767 - drop) * 7) >> 3;
            *wl = l + (x >> 3);
            *wr = l + (y >> 3);
        }
        break;
    }
    case TP_DRIVE: {
        int32_t gain = 768 + 38 * move;
        *wl = mulq15(softclip((clamp(x, -262144, 262143) * gain) >> 8), tape.trim) + (x >> 2);
        *wr = mulq15(softclip((clamp(y, -262144, 262143) * gain) >> 8), tape.trim) + (y >> 2);
        break;
    }
    case TP_FREEZE: {
        /* Stop the tape writer. Blend the extra tail into the loop head. */
        uint32_t k = punch.k;
        l = ring_raw(punch.start + k);
        if (k < 1024u)
            l = tp_blend(ring_raw(punch.start + punch.len + k), l, (int32_t)k * 32);
        punch.k = k + 1u == punch.len ? 0u : k + 1u;
        *wl = l * 7 + (x >> 3);
        *wr = l * 7 + (y >> 3);
        break;
    }
    case TP_SWAY: { /* Panned tape taps trade places against a centered dry note. */
        punch.lfo += 26000u + (uint32_t)move * 2400u;
        int32_t pan = sine_i(punch.lfo) >> 1;
        l = ring_raw(w - u);
        r = ring_raw(w - 3u*u);
        *wl = (x >> 1) + tp_blend(l,r,16384 + pan) * 6;
        *wr = (y >> 1) + tp_blend(l,r,16384 - pan) * 6;
        break;
    }
    case TP_CHIME: { /* Quadrature ring modulation, roughly 45 to 550 Hz. */
        punch.lfo += 4382619u + (uint32_t)(move * move) * 4900u;
        *wl = (x >> 1) + mulq15(m, sine_i(punch.lfo)) * 6;
        *wr = (y >> 1) + mulq15(m, sine_i(punch.lfo + 0x40000000u)) * 6;
        break;
    }
    case TP_DUCK: {
        int32_t a = m < 0 ? -m : m;
        tape.env += (a - tape.env) >> (a > tape.env ? 7 : 12);
        int32_t g = 31000 - clamp(tape.env * (4 + move / 3), 0, 28500);
        l = ring_raw(w - 2u * u);
        r = ring_raw(w - 4u * u);
        *px_slot(w) = (int16_t)clamp(m + mulq15(r, 12000 + move * 130), -32768, 32767);
        *wl = x + mulq15(l, g) * 5;
        *wr = y + mulq15(r, g) * 5;
        break;
    }
    case TP_GHOST: {
        /* Each fresh attack opens a short slice on the left. A quieter
         * echo on the right leaves space for the original hit. */
        int32_t a = m < 0 ? -m : m;
        tape.env += (a - tape.env) >> (a > tape.env ? 5 : 10);
        tape.slew += (tape.env - tape.slew) >> 11;
        if (tape.phase >= u && tape.env > 2 * tape.slew + 45) tape.phase = 0;
        uint32_t k = tape.phase;
        if (k < 3u * u) tape.phase++;
        int32_t target = k >= u && k < u + u / 2u ? 30000 : 0;
        tape.level += (target - tape.level) >> 7;
        l = mulq15(ring_raw(w - u), tape.level);
        int32_t shadow = mulq15(ring_raw(w - 2u * u), 7000 + move * 140);
        *wl = x + l * 6 + shadow;
        *wr = y + l * 2 + shadow * 5;
        break;
    }
    default: {
        tp_grains(id, &l, &r);
        int32_t dry = 5, wet = 12;
        if (id == TP_PEACH) { dry = 6; wet = 9; }
        else if (id == TP_BLOOM) {
            if (tape.level < 32768) tape.level += 2;
            l = mulq15(l, tape.level);
            r = mulq15(r, tape.level);
            wet = 10 + move / 8;
            dry = 7;
        } else if (id == TP_MEMORY || id == TP_PRISM) {
            *px_slot(w) = (int16_t)clamp(m + mulq15(l + r, 8500 + move * 100), -32768, 32767);
            dry = 7;
            wet = 10;
        } else if (id == TP_CHAOS) dry = 3;
        *wl = ((x * dry) >> 3) + l * wet;
        *wr = ((y * dry) >> 3) + r * wet;
        break;
    }
    }
}
