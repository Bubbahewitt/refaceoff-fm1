/* SPDX-License-Identifier: GPL-3.0-only */
#define LIVE_TAKE_TEST 1
#include "hold_rec_test.c"
#undef main
#include <assert.h>
static void play(unsigned keys,unsigned blocks){
    fm1_in.notes=keys;
    for(unsigned i=0;i<blocks;i++)block();
}
int main(void){
    reset(0,V_POLY);
    host_preset(trk,ENGI_OM,0);
    rec_wait=1;rec_tempo=rec_count=0;
    play(1u<<8,300);
    assert(ft_on && !song.playing && ft_n==1);
    play((1u<<8)|1u,180);play(1u<<8,200);
    play(0,600);play(1u<<5,640);play(0,840);
    ft_close();
    assert(song.playing && !ft_on && om_lane[0]==4 && !track_empty(trk));
    play(0,20);
    assert(om_play==4 && om_current()==3);
    unsigned hit=0,c=0;
    for(int i=0;i<16;i++){
        hit+=trk->step[i].n && trk->step[i].note[0]==45;
        c+=om_lane[i]==3;
    }
    assert(hit && c);
    uint8_t saved[NSTEP];
    memcpy(saved,om_lane,NSTEP);
    rec_begin();play(1u<<9,110);play(0,440);song.rec=0;
    assert(!memcmp(saved,om_lane,NSTEP));
    seq_stop();assert(!om_play);
    static project_t proj;
    proj_capture(&proj);
    steps_clear(trk);assert(track_empty(trk));
    proj_apply(&proj,1);
    assert(!memcmp(saved,om_lane,NSTEP));
    puts("Free chord take, strum overdub, stop and project roundtrip passed");
    steps_clear(trk);
    rec_wait=1;rec_tempo=1;
    play(1u<<8,600);play(0,160);song.rec=0;
    assert(song.playing && om_lane[0]==4 && om_lane[2]==4 && !om_lane[4]);
    seq_stop();steps_clear(trk);
    host_preset(trk,ENGI_EP,0);
    seq_start();rec_begin();block();
    unsigned later,idx=rec_target(trk,&later)%trk_len(trk);
    for(int i=0;i<4;i++)step_add(trk,idx,60+i,80,0,0);
    step_t full=trk->step[idx];
    rec_note(trk,72,110,0,1);
    assert(!memcmp(&full,trk->step+idx,sizeof full));
    steps_clear(trk);
    trk->p[P_SLEN]=4;
    input_on(trk,60,99);
    int gate;unsigned age=voice_of(trk,60,&gate);
    for(int i=0;i<1500;i++){
        block();
        assert(age==voice_of(trk,60,&gate) && gate);
    }
    input_off(trk,60);
    puts("Tempo chord take, full-step preservation and live pitch ownership passed");
}
