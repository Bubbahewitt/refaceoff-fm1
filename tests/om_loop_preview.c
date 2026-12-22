/* SPDX-License-Identifier: GPL-3.0-only
 * Record the black keys, play the loop, then overdub white keys and replay.
 * Only playback goes to disk, with all physical keys released. */
#define EP_PAN_TEST 1
#include "ep_audio_test.c"
#include <assert.h>
static void keys(unsigned mask,unsigned blocks){
    fm1_in.notes=mask;
    run_blocks(blocks,NULL);
}
int main(void){
    host_tracks_init();
    for(int i=0;i<NTRK;i++)steps_clear(trk+i);
    host_preset(trk,ENGI_OM,0);
    song.g[G_BPM]=120;trk->p[P_SLEN]=16;
    rec_tempo=1;rec_wait=1;rec_count=0;
    unsigned half=FS/CTL;
    keys(1u<<8,half-115);keys(0,115);
    keys(1u<<5,half-115);keys(0,115);
    song.rec=0;
    assert(om_lane[0]==4 && om_lane[8]==3);
    probe=fopen("dist/OM-loop.wav","wb");assert(probe);
    wav_hdr(probe,half*4*CTL);
    assert(run_blocks(2*half,NULL)>50);
    assert(!fclose(probe));probe=NULL;
    rec_begin();
    for(unsigned chord=0;chord<2;chord++){
        for(unsigned i=0;i<6;i++)keys(1u<<key_of_lane(i+3),half/8);
        keys(0,half-6*(half/8));
    }
    song.rec=0;
    assert(om_lane[0]==4 && om_lane[8]==3 && !fm1_in.notes);
    probe=fopen("dist/OM-loop.wav","ab");assert(probe);
    assert(run_blocks(2*half,NULL)>50);
    assert(!fclose(probe));
    puts("OM pad and overdub replayed from the transport");
}
