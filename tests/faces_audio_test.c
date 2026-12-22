#define EP_PAN_TEST 1
#include "ep_audio_test.c"
int main(void){
    host_tracks_init();
    const unsigned engines[]={ENGI_FMX,0,ENGI_OM};
    for(unsigned e=0;e<3;e++)for(unsigned j=0;j<ENGINES[engines[e]]->npresets;j++){
        host_preset(&inst,engines[e],j);
        run_blocks(70,NULL);
        peak=0;
        inject(0x90,60,105);
        double r=run_blocks(1350,NULL);
        inject(0x80,60,0);
        run_blocks(5800,NULL);
        printf("%s %.1f %d %d\n",ENGINES[engines[e]]->presets[j].name,r,peak,busy_now());
        if(r<15 || peak>=32500 || busy_now())errors++;
    }
    host_preset(&inst,ENGI_OM,0);
    for(int beat=1;beat<=10;beat++){
        inst.p[P_E4]=beat;
        if(run_blocks(1024,NULL)<50)errors++;
    }
    printf("Additional audio failures %d\n",errors);
    return !!errors;
}
