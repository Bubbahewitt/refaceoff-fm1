/* SPDX-License-Identifier: GPL-3.0-only */
#define EP_PAN_TEST 1
#include "ep_audio_test.c"
#undef main
/* Measure stereo energy in 23 ms windows on one held middle C. */
static double width(int wheel)
{
    inject(0xb0,1,wheel);
    double lo=1,hi=-1;
    for(int w=0;w<52;w++){
        double l=0,r=0;
        for(int j=0;j<32;j++){
            int32_t buf[2*CTL];
            mix_block(buf,CTL);
            for(int i=0;i<2*CTL;i+=2){
                l+=(double)buf[i]*buf[i]; r+=(double)buf[i+1]*buf[i+1];
                if(probe) wav_put(probe,buf[i],buf[i+1]);
            }
        }
        if(w<5)continue;
        double x=(l-r)/(l+r+1);
        if(x<lo)lo=x;
        if(x>hi)hi=x;
    }
    printf("CC1 %d: stereo energy balance %.3f to %.3f\n",wheel,lo,hi);
    verify(hi>0 && lo<0,"one-sided sweep");
    return fmin(-lo,hi);
}
int main(int argc,char **argv)
{
    host_tracks_init();
    host_preset(&inst,ENGI_EP,0);
    int base=inst.p[P_LD_AMP];
    if(argc==2){
        probe=fopen(argv[1],"wb");
        if(!probe)return 2;
        wav_hdr(probe,4*52*32*CTL+FS/CTL*CTL);
    }
    inject(0x90,60,110);
    double low=width(0);
    double mid=width(64);
    double high=width(127);
    double back=width(0);
    verify(low<.2 && mid>.4 && mid<.9 && high>.95 && back<.2,"stereo depth and reset");
    verify(base==inst.p[P_LD_AMP],"wheel changed TREM setting");
    inject(0x80,60,0);
    run_blocks(FS/CTL,NULL);
    if(probe)fclose(probe);
    return errors!=0;
}
