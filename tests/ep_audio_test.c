/* SPDX-License-Identifier: GPL-3.0-only
 * EP Station, offline diagnostics through the actual MIDI queue, voices,
 * effects and stereo limiter. The transport stays stopped. From project root:
 * cc -O1 -g -w -fsanitize=address,undefined -fno-sanitize=shift-base -fno-sanitize-recover=all \
 *   -Ibuild/gen -Ifirmware/src -Ifirmware/hal tests/ep_audio_test.c \
 *   -lm -lpthread -o build/ep_audio_test
 * build/ep_audio_test [optional-probe.wav]
 */
#define main hostsim_main
#include "hostsim.c"
#undef main

static int errors, peak;
static unsigned model;
static FILE *probe;
static unsigned written;
static void verify(int ok, const char *message)
{
    if (!ok) {
        fprintf(stderr, "%s: %s\n", EP_NAMES[model], message);
        errors++;
    }
}

/* No device or I/O port. MIDI input is the in-process hostsim FIFO. */
static void inject(unsigned status, unsigned a, unsigned b)
{
    midi_in_q[mi_w++ % MQ] = (status >> 4) | (status << 8) | (a << 16) | (b << 24);
}

static double run_blocks(unsigned count, double *mono)
{
    double squares = 0;
    for (unsigned block = 0; block < count; ++block) {
        int32_t out[CTL * 2];
        mix_block(out, CTL);
        for (unsigned i = 0; i < CTL * 2; ++i) {
            int32_t sample = out[i];
            squares += (double)sample * sample;
            if (sample < -32768 || sample > 32767)
                peak = 32768;
            else if (abs(sample) > peak)
                peak = abs(sample);
        }
        for (unsigned i = 0; i < CTL * 2; i += 2) {
            if (mono) *mono++ = 0.5 * (out[i] + out[i + 1]);
            if (probe) wav_put(probe, out[i], out[i + 1]);
        }
        if (probe) written += CTL;
    }
    return sqrt(squares / (count * CTL * 2));
}

static double listen_ms(unsigned ms)
{
    return run_blocks((ms * FS + 1000 * CTL - 1) / (1000 * CTL), NULL);
}

static int matching(unsigned note, unsigned velocity, unsigned sustained)
{
    for (unsigned i = 0; i < NVOICE; ++i) {
        const voice_t *v = &inst.v[i];
        if (v->active && v->gate && v->note == note && v->vel == velocity && v->sus == sustained)
            return 1;
    }
    return 0;
}

/* Measure the fundamental in the *output*, independently of the pitch table.
 * The scan includes adjacent semitones. The energy floor rejects silence,
 * missing fundamentals and spurious peaks from unrelated partials. */
static double middle_c(void)
{
    static double data[CTL * 320];
    const double tau = 6.283185307179586;
    const double c4 = 440 * exp2(-9.0 / 12);
    double rms = run_blocks(NELEM(data) / CTL, data);
    for (unsigned i = 0; i < NELEM(data); ++i)
        data[i] *= 1 - cos(tau * i / NELEM(data));
    double best = 0, hz = 0;
    for (int step = -100; step <= 100; ++step) {
        double f = c4 + step * .25, k = 2 * cos(tau * f / FS);
        double x = 0, y = 0;
        for (unsigned i = 0; i < NELEM(data); ++i) {
            double z = data[i] + k * x - y;
            y = x;
            x = z;
        }
        double power = x*x + y*y - k*x*y;
        if (power > best) best = power, hz = f;
    }
    verify(sqrt(best) / NELEM(data) > .05 * rms && fabs(hz - c4) < 2.5, "wrong or missing MIDI 60 fundamental");
    return hz;
}

/* RMS of the first difference, normalized for gain and sample rate.
 * A sine near middle C reads about 262. Tone with bright partials reads
 * higher. This catches replacing the dynamic strike with a volume knob. */
static double attack(double *brightness)
{
    static double data[((90 * FS / 1000 + CTL - 1) / CTL) * CTL];
    double rms = run_blocks(NELEM(data) / CTL, data);
    double power = 0, difference = 0;
    for (unsigned i = 1; i < NELEM(data); ++i) {
        double delta = data[i] - data[i - 1];
        power += data[i] * data[i];
        difference += delta * delta;
    }
    *brightness = power > 0 ? FS / 6.283185307179586 * sqrt(difference / power) : 0;
    return rms;
}

static void release_check(void)
{
    inject(0x80, 60, 0);
    listen_ms(1500);
    verify(!busy_now(), "voice still active after release");
}

static void test_model(void)
{
    host_preset(&inst, ENGI_EP, model);
    peak = 0;
    verify(inst.p[P_E0] == (int)model && !strcmp(EP_NAMES[model], EP_PRESETS[model].name),
           "wrong preset mapping");
    /* Compare dry strikes at equal settings, free from chorus phase.
     * The pedal, repeat and boundary checks below use full factory FX. */
    inst.p[P_DIST] = inst.p[P_CHOR] = inst.p[P_DLY] = inst.p[P_REV] = 0;
    listen_ms(50);
    const unsigned vel[] = {32, 64, 96, 127};
    double rms[NELEM(vel)], brightness[NELEM(vel)], hz = 0;
    for (unsigned v = 0; v < NELEM(vel); ++v) {
        inject(0x90, 60, vel[v]);
        rms[v] = attack(&brightness[v]);
        verify(matching(60, vel[v], 0), "MIDI velocity changed");
        if (vel[v] == 96) hz = middle_c();
        release_check();
    }
    verify(rms[0] > 5 && rms[1] > rms[0] && rms[2] > rms[1] && rms[3] > rms[2],
           "strike RMS should increase with velocity");

    if (model == 0) {
        /* First 90 ms of the stock Classic EP probe, dB relative to 127.
         * Allow 3 dB for different processing. Never normalize each hit. */
        const double target[] = {-23.2, -11.5, -5.1};
        for (unsigned i = 0; i < NELEM(target); i++)
            verify(fabs(20 * log10(rms[i] / rms[3]) - target[i]) <= 3,
                   "Classic EP strike outside reference range");
        verify(brightness[3] > brightness[0] * 1.4, "hard strikes should brighten Classic EP");
    }

    host_preset(&inst, ENGI_EP, model);
    listen_ms(50);
    /* CC64 threshold, key-up, and restriking a pedalled note. Pedal-up
     * must leave the newly depressed key sounding. */
    inject(0xb0, 64, 64);
    inject(0x90, 60, 64);
    listen_ms(80);
    inject(0x80, 60, 0);
    double held = listen_ms(125);
    verify(matching(60, 64, 1) && held > 5, "pedal failed to hold the released note");
    inject(0x90, 60, 127);
    double retrigger = listen_ms(90);
    inject(0xb0, 64, 63);
    listen_ms(20);
    verify(matching(60, 127, 0) && busy_now() == 1 && retrigger > held,
           "restrike lost, doubled or muted on pedal-up");
    inject(0xb0, 64, 127);
    inject(0x90, 60, 0);        /* note-on velocity zero is another note-off */
    listen_ms(90);
    verify(matching(60, 127, 1), "note-on zero did not defer to pedal");
    inject(0xb0, 64, 0);
    listen_ms(1500);
    verify(!busy_now(), "pedal-up left a hanging note");

    /* The lowest and highest MIDI notes must survive the pitch arithmetic
     * and return to rest, even outside the normal instrument's range. */
    for (unsigned n = 0; n <= 127; n += 127) {
        inject(0x90, n, 127);
        listen_ms(140);
        verify(matching(n, 127, 0), "MIDI note boundary not accepted");
        inject(0x80, n, 0);
        listen_ms(1500);
        verify(!busy_now(), "stuck note at MIDI boundary");
    }
    listen_ms(2000);
    double tail = listen_ms(250);
    printf("%-10s  RMS %5.0f %5.0f %5.0f %5.0f  f0 %.2f Hz  brightness %.0f..%.0f  peak %5d  tail %.2f\n",
           EP_NAMES[model], rms[0], rms[1], rms[2], rms[3], hz, brightness[0], brightness[3], peak, tail);
    verify(peak > 250 && peak < 30000, "silent or near full scale");
    verify(tail < 8, "effects did not settle");
}

/* Same isolated-note schedule as tools/ep_probe.py. Round the absolute
 * time of each MIDI event once, never the duration of successive events. */
static void until_second(unsigned second)
{
    unsigned end = (second * FS + CTL / 2) / CTL;
    run_blocks(end - written / CTL, NULL);
}

static int write_probe(const char *path)
{
    probe = fopen(path, "wb");
    if (!probe) { perror(path); return 1; }
    wav_hdr(probe, 0);
    host_preset(&inst, ENGI_EP, 0);
    const unsigned notes[] = {36, 48, 72, 84}, velocities[] = {48, 100, 127};
    unsigned time_s = 0;
    for (unsigned i = 0; i < 21; ++i) {
        unsigned note = i < 9 ? 60 : notes[(i - 9) / 3];
        unsigned vel = i < 7 ? (i + 1) * 16 : i == 7 ? 127 : i == 8 ? 96 : velocities[(i - 9) % 3];
        until_second(time_s += 2);
        inject(0x90, note, vel);
        until_second(time_s += i < 8 ? 2 : i == 8 ? 8 : 3);
        inject(0x80, note, 0);
    }
    until_second(time_s + 4);
    int failed = ferror(probe) || fseek(probe, 0, SEEK_SET);
    if (!failed) wav_hdr(probe, written);
    failed |= ferror(probe) || peak >= 30000;
    if (fclose(probe)) failed = 1;
    probe = NULL;
    printf("Classic EP probe: %u stereo frames at %d Hz, peak %d\n", written, FS, peak);
    return failed;
}

#ifndef EP_PAN_TEST
int main(int argc, char **argv)
{
    if (argc > 2) return 2;
    host_tracks_init();
    if (argc == 2 && write_probe(argv[1])) return 1;
    _Static_assert(NELEM(EP_NAMES) == 7 && NELEM(EP_PRESETS) == 7, "seven EP models");
    for (model = 0; model < NELEM(EP_PRESETS); ++model)
        test_model();
    printf("EP audio failures: %d\n", errors);
    return errors != 0;
}
#endif
