/* SPDX-License-Identifier: GPL-3.0-only */
#define EP_PAN_TEST 1
#include "ep_audio_test.c"
#include <assert.h>

/* A sharp discontinuity creates a large second difference. Thresholds
 * cover these reference notes at velocity 96, without normalizing levels. */
static double edge(void)
{
    double x[4*CTL], peak_edge=0;
    run_blocks(4,x);
    for(unsigned i=2;i<4*CTL;i++) {
        double d=fabs(x[i]-2*x[i-1]+x[i-2]);
        if(d>peak_edge) peak_edge=d;
    }
    return peak_edge;
}

int main(int argc, char **argv)
{
    if (argc != 2 || !(probe = fopen(argv[1], "wb"))) return 2;
    host_tracks_init();
    wav_hdr(probe,0);
    const unsigned engines[] = {ENGI_YC, ENGI_YC, ENGI_FMX};
    const unsigned slots[] = {0,3,7};
    for (unsigned j=0;j<3;j++) {
        host_preset(&inst,engines[j],slots[j]);
        run_blocks(180,NULL);
        for (unsigned n=0;n<3;n++) {
            unsigned note=(j==2?36:48)+n*7;
            inject(0x90,note,96);
            double down=edge();
            double rms=run_blocks(636,NULL);
            assert(rms>30);
            inject(0x80,note,0);
            double up=edge();
            printf("contact %u note %u down %.1f up %.1f\n",j,note,down,up);
            assert(down < (j==2 ? 400 : 170));
            assert(up < 160);
            run_blocks(636,NULL);
            assert(!busy_now());
        }
    }
    rewind(probe);
    wav_hdr(probe,written);
    return ferror(probe)||fclose(probe);
}
