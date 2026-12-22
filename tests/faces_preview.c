/* SPDX-License-Identifier: GPL-3.0-only */
#define EP_PAN_TEST 1
#include "ep_audio_test.c"
static void phrase(unsigned engine,unsigned slot){
    host_preset(&inst,engine,slot);
    listen_ms(100);
    const int notes[]={53,60,64,69,67};
    for(int j=0;j<5;j++){
        inject(0x90,notes[j],82+j*5);
        listen_ms(210);
        if(j==3)inject(0x80,notes[j],0);
    }
    listen_ms(490);
    for(int j=0;j<5;j++)inject(0x80,notes[j],0);
    listen_ms(1200);
}
static void strum(unsigned black){
    unsigned held=1u<<black;
    fm1_in.notes=held;
    listen_ms(120);
    for(unsigned i=3;i<=12;i++){
        fm1_in.notes=held|(1u<<key_of_lane(i));
        listen_ms(76);
    }
    fm1_in.notes=held;listen_ms(680);
    fm1_in.notes=0;listen_ms(440);
}
int main(void){
    host_tracks_init();
    probe=fopen("dist/DX-CS-OM.wav","wb");
    if(!probe)return 1;
    wav_hdr(probe,0);
    phrase(ENGI_FMX,0);
    unsigned j=0;
    while(j<NELEM(ANALOG_PRESETS) && strcmp(ANALOG_PRESETS[j].name,"WARM PAD"))j++;
    if(j>=NELEM(ANALOG_PRESETS))return 1;
    phrase(0,j);
    host_preset(&inst,ENGI_OM,0);
    strum(5);
    song.g[G_BPM]=120;
    inst.p[P_E4]=4;
    strum(8);strum(5);
    inst.p[P_E4]=0;
    listen_ms(1200);
    if(om_chord!=2 || fseek(probe,0,SEEK_SET))return 1;
    wav_hdr(probe,written);
    return ferror(probe)||fclose(probe);
}
