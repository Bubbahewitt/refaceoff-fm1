/* SPDX-License-Identifier: GPL-3.0-only */
/* Host regression for the two performance banks. No device or recordings needed. */
#define EP_PAN_TEST 1
#include "ep_audio_test.c"
#include <assert.h>

static void reset_punch(int bank, int tempo)
{
    memset(&punch, 0, sizeof punch);
    punch.req = punch.cur = -1;
    punch.w = UINT32_MAX - 40000; /* wrap the sample index during the test */
    memset(&tape, 0, sizeof tape);
    for (unsigned j = 0; j < PUNCH_N; ++j) *px_slot(j) = 0;
    tape_bank = bank;
    tape_knob[0] = tape_knob[2] = 100;
    tape_knob[1] = 50;
    tape_knob[3] = 0;
    song.g[G_BPM] = tempo;
    song.playing = 0;
}

static void feed(unsigned at, int32_t *l, int32_t *r)
{
    for (unsigned i = 0; i < CTL; ++i) {
        unsigned k = at + i, phase = k % 9600;
        int32_t a = sine_i(k * 12799999u) + (sine_i(k * 31119911u) >> 2);
        a = a * (9600 - (int32_t)phase) / 6400;
        l[i] = a + (sine_i(k * 17000555u) >> 2);
        r[i] = a - (sine_i(k * 17000555u) >> 2);
    }
}

static void audition(int key, int tempo, int bank, int mute)
{
    static int32_t original[2][110000];
    int different = 0;
    int shared = key == PX_HALF || key == PX_LPF || key == PX_TEL;
    reset_punch(bank, tempo);
    if (mute) tape_knob[0] = 0;
    int64_t effect = 0, tail = 0;
    for (unsigned j = 0; j < 109984; j += CTL) {
        int32_t l[CTL], r[CTL], a[CTL], b[CTL];
        feed(j, l, r);
        memcpy(a, l, sizeof a);
        memcpy(b, r, sizeof b);
        if (j == 32768) punch.req = key;
        if (j == 107520) punch.req = -1;
        punch_process(l, r, CTL);
        for (unsigned i = 0; i < CTL; ++i) {
            int32_t delta = abs(l[i] - a[i]) + abs(r[i] - b[i]);
            assert(abs(l[i]) < 1000000 && abs(r[i]) < 1000000);
            if (mute || j < 32768 || j >= 107584) assert(!delta);
            if (j >= 32768 && j < 107520) effect += delta;
            if (j >= 99008 && j < 107520) tail += delta;
            if (shared && !mute) {
                if (!bank) {
                    original[0][j+i] = l[i];
                    original[1][j+i] = r[i];
                } else {
                    different |= original[0][j+i] != l[i] || original[1][j+i] != r[i];
                }
            }
        }
    }
    if (shared && bank && !mute) assert(different);
    assert(punch.cur < 0 && punch.g == 0);
    if (!mute) assert(effect > 2000000 && tail > 100000);
}

static void switches(void)
{
    reset_punch(1, 120);
    int32_t l[CTL], r[CTL], prng = 1;
    for (unsigned j = 0; j < 12000; j++) {
        feed(j * CTL, l, r);
        unsigned v = noise32(&prng);
        if (!(j % 11u)) punch.req = (int)(v % 19) - 3;
        if (punch.req < 0) punch.req = -1;
        if (!(j % 47u)) tape_bank ^= 1;
        if (!(j % 15u)) tape_knob[v & 3] = (v >> 8) & 1 ? 100 : 0;
        song.g[G_BPM] = 30 + (v >> 25);
        punch_process(l, r, CTL);
        for (unsigned i = 0; i < CTL; ++i) assert(abs(l[i]) < 1000000 && abs(r[i]) < 1000000);
    }
    tape_bank = 1;
    punch.req = TP_FREEZE - 16;
    tape_knob[3] = 100;
    for (int j = 0; j < 30; j++) { feed(j * CTL, l, r); punch_process(l, r, CTL); }
    assert(punch.cur == TP_FREEZE);
    unsigned cursor = punch.w;
    punch.req = -1;
    for (int j = 0; j < 1000; j++) {
        feed(j * CTL, l, r);
        punch_process(l, r, CTL);
        if (j == 900) assert(punch.cur == TP_FREEZE && punch.w == cursor);
    }
    assert(punch.cur == -1 && punch.g == 0 && cursor != punch.w);
}

static void splice_check(void)
{
    int32_t l[CTL], r[CTL];
    reset_punch(1, 100);
    for (int i = 0; i < CTL; ++i) l[i] = r[i] = 32000;
    punch_process(l, r, CTL);
    unsigned start = punch.w;
    punch.req = TP_FREEZE - 16;
    for (int j = 0; j < 3; ++j) punch_process(l, r, CTL);
    punch.req = -1;
    for (int j = 0; j < 7; ++j) {
        for (int i = 0; i < CTL; ++i) l[i] = r[i] = -32000;
        punch_process(l, r, CTL);
        if (j >= 2) for (int i = 0; i < CTL; ++i) assert(l[i] == -32000 && r[i] == -32000);
    }
    assert(!punch.splice && ring_raw(start+128) == -4000);
    for (unsigned j = 0; j <= 128; j++) assert(abs(ring_raw(start+j) - ring_raw(start+j-1)) < 65);
}

/* A new, locally sequenced phrase through the actual instrument, mixer and limiter. */
static void demo(const char *path, int dry)
{
    const int keys[] = {-1, TP_WARP, TP_DRIVE, TP_FLUTTER, TP_DRIFT,
                        TP_FREEZE, TP_SCATTER, TP_MIRROR, TP_FIFTH,
                        TP_SWAY, TP_PRISM, TP_CHIME, TP_DUCK,
                        TP_GHOST, TP_BLOOM, TP_MEMORY, TP_CHAOS, -1};
    const int chords[][4] = {{41, 60, 64, 69}, {36, 59, 62, 67}, {38, 57, 60, 65}, {34, 57, 60, 62}};
    const int line[] = {72, 76, 74, 69, 67, 69, 72, 67, 62, 64, 65, 69, 72, 74, 79, 76};
    reset_punch(1, 100);
    host_preset(&inst, ENGI_EP, 0);
    tape_knob[3] = 32;
    probe = fopen(path, "wb");
    assert(probe);
    wav_hdr(probe, 0);
    for (unsigned bar = 0; bar < NELEM(keys); ++bar) {
        const int *c = chords[bar % 4];
        for (unsigned s = 0; s < 16; ++s) {
            if (s == 0 || s == 10) for (unsigned i = 0; i < 4; ++i) inject(0x90, c[i], s ? 64 : 83 - i*3);
            if (s == 7 || s == 14) for (unsigned i = 0; i < 4; ++i) inject(0x80, c[i], 0);
            if (!dry && s == 3 && keys[bar] >= 0) punch.req = keys[bar] - 16;
            if (s == 15) punch.req = -1;
            if (s == 4 || s == 8 || s == 12) {
                int note = line[(bar*2+s/4) % 16];
                inject(0x90, note, 87);
            }
            if (s == 6 || s == 10 || s == 14) inject(0x80, line[(bar*2+(s-2)/4) % 16], 0);
            run_blocks(((bar*16+s+1)*6615 - written) / CTL, NULL);
        }
    }
    inject(0x90, 41, 65);
    inject(0x90, 60, 62);
    inject(0x90, 64, 57);
    inject(0x90, 69, 60);
    run_blocks(FS / CTL, NULL);
    inject(0x80, 41, 0);
    inject(0x80, 60, 0);
    inject(0x80, 64, 0);
    inject(0x80, 69, 0);
    run_blocks(FS / CTL, NULL);
    assert(peak < 32768 && peak > 1000);
    rewind(probe);
    wav_hdr(probe, written);
    assert(!ferror(probe));
    fclose(probe);
    printf("Classic EP demo, peak %d, %u frames\n", peak, written);
}

int main(int argc, char **argv)
{
    host_tracks_init();
    const int tempi[] = {30, 95, 120, 240};
    for (unsigned t = 0; t < NELEM(tempi); ++t) {
        for (int key = 0; key < 16; ++key) {
            if (key == PX_HALF || key == PX_LPF || key == PX_TEL) audition(key, tempi[t], 0, 0);
            audition(key, tempi[t], 1, 0);
            audition(key, tempi[t], 1, 1);
        }
    }
    /* The hidden voice yields to normal punches and returns on release. */
    reset_punch(1, 120);
    int32_t l[CTL],r[CTL];
    unsigned rates=0, prev=0;
    for(unsigned j=0;j<5000;j++) {
        feed(j*CTL,l,r);
        if(j==1100) peach_on=1;
        if(j==3000) punch.req=0;
        if(j==3100) punch.req=-1;
        if(j==4500) peach_on=0;
        punch_process(l,r,CTL);
        if(j>1105 && j<3000) {
            assert(punch.cur==TP_PEACH);
            if(tape.b.step!=prev) rates++;
            prev=tape.b.step;
        }
        if(j==3050) assert(punch.cur==TP_WARP);
        if(j==3400) assert(punch.cur==TP_PEACH);
        for(unsigned i=0;i<CTL;i++)assert(abs(l[i])<1000000 && abs(r[i])<1000000);
    }
    assert(rates>4 && punch.cur==-1 && !punch.g);
    switches();
    splice_check();
    puts("TAPE 16/16, 4 tempos, zero mix, release, switches, long hold, new TAPE keys distinct from PUNCH PASS");
    if (argc >= 2) demo(argv[1], argc > 2);
    return 0;
}
