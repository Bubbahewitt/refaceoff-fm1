/* SPDX-License-Identifier: GPL-3.0-only */
#define EP_PAN_TEST 1
#include "ep_audio_test.c"
int main(int argc,char **argv){
    if(argc!=2)return 2;
    host_tracks_init();
    /* Different noise seeds must give identical audio on both sides of key-up. */
    for(unsigned i=0;i<7;i++){
        host_preset(&inst,ENGI_EP,i);
        voice_t a={0},b;
        a.note=60;a.vel=88;a.stage=2;
        ep_on(&inst,&a);
        b=a;b.s[5]^=0x55aa55aa;
        vmod_t m={0};
        m.amp0=m.amp1=m.envq15=20000;
        m.pitch16=60*16;m.inc=pitch_inc(m.pitch16);
        /* Compare to an already-open strike window at the same phase.
         * The start must be gentle and the signal fully restored by 128. */
        voice_t reference=a;
        reference.s[2]=128;
        for(int j=0;j<12;j++){
            int32_t x[CTL]={0},y[CTL]={0};
            if(j==6)a.stage=b.stage=3;
            ep_render(&inst,&a,x,CTL,&m);
            ep_render(&inst,&b,y,CTL,&m);
            if(memcmp(x,y,sizeof x))return 3;
            int32_t raw[CTL]={0};
            if(j==6)reference.stage=3;
            ep_render(&inst,&reference,raw,CTL,&m);
            if(j==0) for(unsigned k=0;k<CTL;k++)
                if(abs(x[k])>abs(raw[k])/5+2)return 4;
            if(j*CTL>=128 && memcmp(raw,x,sizeof x))return 5;
        }
    }
    probe=fopen(argv[1],"wb");
    if(!probe)return 1;
    wav_hdr(probe,0);
    const int notes[]={48,55,60,67,72};
    for(int i=0;i<7;i++){
        host_preset(&inst,ENGI_EP,i);
        for(int j=0;j<5;j++){
            run_blocks(160,NULL);
            inject(0x90,notes[j],88);
            run_blocks(360,NULL);
            inject(0x80,notes[j],0);
            run_blocks(860,NULL);
        }
    }
    if(fseek(probe,0,SEEK_SET))return 1;
    wav_hdr(probe,written);
    return ferror(probe)||fclose(probe);
}
