/* SPDX-License-Identifier: GPL-3.0-only
 * Chord harp. The panel selects harmony, MIDI remains chromatic. */
static const char *const OM_NAMES[]={"F","G","C","AM","DM","EM","A","D","E","G7","A7"};
static const uint8_t OM_ROOT[]={5,7,0,9,2,4,9,2,4,7,9};
/* Negative entries encode the black keys. */
static const int8_t OM_KEYS[]={0,-1,1,-2,2,-3,3,4,-4,5,-5,6,7,-6,8,-7,9,-8,10,11,-9,12,-10,13,14,-11,15};
static volatile uint8_t om_chord=2;
static uint32_t om_held;
/* Independent backing gate per grid step. Zero is silent, 1..11 select a chord.
 * Strums retain all four note slots. A live key takes priority over playback. */
static uint8_t om_lane[NSTEP], om_play;
static unsigned om_current(void){
    return !om_held && song.playing && om_play ? om_play-1u : om_chord;
}
static int16_t harp_switch;
static int harp_mode(const track_t *t){
    return t==trk && (t->eng_req==ENGI_OM || harp_switch);
}
static unsigned om_pitch(unsigned chord,int string,int oct){
    int pos=string%3;
    int pitch=36+OM_ROOT[chord]+12*(oct+string/3)+(pos==2?7:pos==1?(chord>=3 && chord<=5?3:4):0);
    while(pitch>127)pitch-=12;
    return clamp(pitch,0,127);
}
static void om_on(track_t *t,voice_t *v){
    (void)t;
    v->ph[0]=0;
    v->s[0]=32767;
}
static void om_render(track_t *t,voice_t *v,int32_t *out,uint32_t n,const vmod_t *m){
    uint32_t ph=v->ph[0];
    int env=v->s[0], tone=t->p[P_E0],bright=t->p[P_E1];
    for(unsigned i=0;i<n;i++){
        int x=osc_sine(ph), upper=osc_sine(ph*(tone==1?5u:tone==2?3u:2u));
        x+=mulq15(upper,(bright*(env+8192))>>8);
        out[i]+=mulq15(x,amp_at(m,i));
        ph+=m->inc;
        env-=(env+2047)>>12;
    }
    v->ph[0]=ph;v->s[0]=env;
}
static const char *const OM_RHY[]={"OFF","POP","ROCK","DISCO","BOSSA","SWING","WALTZ","FUNK","MARCH","LATIN","SOUL"};
/* Kick, snare and hat masks, low bit first. Continuous local clock so
 * accompaniment can run without starting Clipper's sequencer. */
static int om_backing(track_t *t,int32_t *out,unsigned n){
    static const uint16_t beats[][3]={
        {0,0,0},{0x0101,0x1010,0x5555},{0x0501,0x1010,0x5555},
        {0x1111,0x1010,0x4444},{0x4141,0x2412,0x5555},{0x0141,0x1010,0x9999},
        {1,0x110,0x555},{0x0941,0x1090,0xdddd},{0x1111,0x4444,0x5555},
        {0x4909,0x2492,0xaaaa},{0x0181,0x1010,0x7575}
    };
    static unsigned phase[4],bp,kp,tick,step,prev;
    static int kick,sn,hat,bass,pad,seed=47;
    if(t!=trk)return 0;
    if(t->engine!=ENGI_OM || t->eng_req!=ENGI_OM){
        prev=pad=kick=sn=hat=bass=0;return 0;
    }
    const int16_t *p=t->p+P_E0;
    unsigned rhythm=clamp(p[4],0,10),ch=om_current(),inc[4];
    if(prev!=rhythm){
        prev=rhythm;step=tick=kick=sn=hat=bass=0;
    }
    int gate=om_held || (song.playing && om_play);
    if(!rhythm && !gate && !pad)return 0;
    for(int j=0;j<4;j++)inc[j]=pitch_inc(16*(j==3?46+OM_ROOT[ch]:om_pitch(ch,j,1)));
    unsigned bi=pitch_inc(16*(36+OM_ROOT[ch]));
    int target=gate?p[2]*32:0;
    for(unsigned i=0;i<n;i++){
        if(rhythm && !tick){
            unsigned mask=1u<<step;
            if(beats[rhythm][0]&mask)kick=bass=32767;
            if(beats[rhythm][1]&mask)sn=32767;
            if(beats[rhythm][2]&mask)hat=32767;
            step=(step+1)%(rhythm==6?12:16);
            tick=FS*15u/clamp(song.g[G_BPM],40,240);
        }
        if(tick)tick--;
        int sum=0;
        pad+=clamp(target-pad,-6,6);
        if(pad)for(unsigned j=0;j<(ch>=9?4:3);j++)sum+=mulq15(osc_sine(phase[j]+=inc[j]),pad);
        if(rhythm){
            int noise=(int)(noise32(&seed)>>16)-32768;
            kp+=5200000u+kick*390u;bp+=bi;
            int drum=mulq15(osc_sine(kp),kick)+mulq15(noise,sn/2+hat/4);
            sum+=mulq15(drum,p[5]*80)+mulq15(mulq15(osc_sine(bp),bass),p[6]*78);
            kick-=(kick+1023)>>11;sn-=(sn+511)>>10;hat-=(hat+255)>>9;bass-=(bass+4095)>>13;
        }
        out[i]+=sum;
    }
    return 1;
}
static const preset_t OM_PRESETS[]={
    {"CHORD HARP",{0,83,64,0,0,74,70,0},{0,78,0,77},0,0,FX(0,24,8,42)},
    {"MOON BELLS",{1,98,56,0,0,65,65,0},{0,85,0,84},0,0,FX(0,19,23,54)},
    {"SOFT WIRE",{2,56,69,0,0,66,78,0},{1,70,0,66},0,0,FX(0,38,0,27)}
};
static const char *const OM_TONES[]={"HARP","BELL","WIRE"};
static const engine_t ENG_OM={
    "OM",{"STRINGS","RHYTHM"},
    {{"TONE",F_ENUM,0,2,0,OM_TONES,0},{"SHINE",F_PCT,0,127,83},
     {"CHORD",F_PCT,0,127,64},{"",F_INT,0,0,0},
     {"BEAT",F_ENUM,0,10,0,OM_RHY,0},{"DRUM",F_PCT,0,127,74},
     {"BASS",F_PCT,0,127,70},{"",F_INT,0,0,0}},
    OM_PRESETS,3,-1,om_on,om_render,0xbadf,{P_E0,P_E2,P_REL,P_REV}
};
