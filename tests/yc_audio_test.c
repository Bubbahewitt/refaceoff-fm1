#define EP_PAN_TEST 1
#include "ep_audio_test.c"

int main(int argc, char **argv)
{
    host_tracks_init();
    if (argc != 2 || !(probe = fopen(argv[1], "wb"))) return 2;
    wav_hdr(probe, 5 * 4096 * CTL);
    for (int i = 0; i < 5; ++i) {
        host_preset(&inst, ENGI_YC, i);
        peak = 0;
        run_blocks(160, NULL);
        inject(0x90, 60, 100);
        double rms = run_blocks(2800, NULL);
        inject(0x80, 60, 0);
        run_blocks(1136, NULL);
        printf("%c RMS %.1f peak %d voices after release %d\n", "HVFAY"[i], rms, peak, busy_now());
        if (rms < 50 || peak >= 30000 || busy_now()) ++errors;
    }
    return ferror(probe) || fclose(probe) || errors;
}
