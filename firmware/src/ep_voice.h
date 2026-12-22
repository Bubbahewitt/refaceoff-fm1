/* SPDX-License-Identifier: GPL-3.0-only
 * Modal electric keys. All oscillators run from the FM-1 sine table. The pickup
 * spectrum moves down the strike curve as the vibrating tine loses energy.
 * Rows are register anchors, columns are harmonic weights in percent. */
static const int8_t ep_pickup[5][5][9] = {
 {{100},{99,2,9},{78,16,49,25,21,4,9},{14,44,38,36,50,9,41,7,24},{6,32,17,43,35,35,44,21,43}},
 {{100},{97,24,6},{61,69,33,13,9,1,3},{17,74,36,40,29,14,16,4,8},{6,56,21,54,28,37,27,19,19}},
 {{100},{100,5},{97,21,8},{80,52,31,1,4},{44,73,48,12,16,1,4,1,1}},
 {{100},{100,1},{100,4,1},{99,12,6},{95,25,19,-2,1}},
 {{100},{100},{100},{100,0,2},{100,0,5,1}}
};
static int ep_touch(int vel,int touch)
{
    /* 64 is neutral. Higher settings need a lighter touch. */
    return clamp(vel + ((touch-64)*vel*(127-vel))/8192,1,127);
}
static int ep_level(int vel,int touch)
{
    int v=ep_touch(vel,touch);
    return clamp(v*v*2+v*5,32,32767);
}
static void ep_on(track_t *t,voice_t *v)
{
    (void)t;
    v->ph[0]=v->ph[1]=v->ph[2]=0;
    v->s[0]=v->s[1]=1<<23; /* bell, hammer */
    v->s[3]=0;
    v->s[2]=0; /* strike age in samples */
    v->s[5]=v->note*17777+v->vel*123;
}
static int ep_weight(int row,int k,int power)
{
    int j=power>>5, b=power&31;
    const int8_t (*p)[9]=ep_pickup[row];
    return p[j][k]*(32-b)+p[j+1][k]*b;
}
static void ep_render(track_t *t,voice_t *v,int32_t *out,uint32_t n,const vmod_t *m)
{
    static const int8_t other[4][9]={
        {92,45,22,18,11,6,3,2,1}, /* reed */
        {76,37,42,9,33,14,19,4,11}, /* struck string */
        {74,6,8,0,4}, /* toy bars */
        {79,49,25,21,12,9,8,4,5} /* grand */
    };
    static const int ratio[7]={1990,1740,2320,1430,1050,686,513}; /* Q8 */
    static const int bell[7]={1,6,16,4,10,54,18};
    static const int tail[7]={101,107,110,95,84,117,116};
    static const int phase[9]={0,483,956,932,915,887,860,843,825};
    const int16_t *p=t->p;
    int model=clamp(p[P_E0],0,6), key=clamp(m->pitch16/16,24,108);
    int reg=clamp(key-36,0,47), r=reg/12, frac=reg%12;
    int vel=ep_touch(v->vel,p[P_E3]), a[9]={0}, count=1;
    int tone=p[P_E2], strike=vel+(p[P_E4]-64)/2;
    /* Held energy in Q15, freeze the pickup spectrum at key up. */
    if (v->stage==2 || v->stage==1) v->s[3]=m->envq15;
    /* On the fast factory attack the first control tick used to jump
     * between two pickup spectra, even with the hammer completely off.
     * Start with the struck spectrum and leave the amplitude envelope alone. */
    int energy = v->stage==1 && !p[P_ATK] ? 32768 : v->s[3];
    int power=clamp(strike*(8500+(energy*24268>>15))>>15,0,127);
    if(model==1) power=power*7/8;
    if(model==2) power=power*3/4;
    int brightness=clamp(128+tone-77,42,182);
    for(int k=0;k<9;k++){
        if(k && m->inc>0x68000000u/(unsigned)(k+1))break;
        int w;
        if(model<3){
            w=((12-frac)*ep_weight(r,k,power)+frac*ep_weight(r+1,k,power))/12;
        }else{
            w=other[model-3][k]*32;
            if(k) w=w*(35+power)/140;
            if(k>2) w=w*(v->s[0]>>8)/32768;
        }
        if(k) w=w*brightness/128;
        if(k>0 && model<3) w=w*(96+p[P_E1]/2)/128;
        a[k]=w;
        if(w) count=k+1;
    }
    int gain=model==0? 93+clamp(key-60,-24,14)*4 : 98;
    if(gain<81)gain=81;
    if(model==0 && key>60)gain+=clamp(key-60,0,18)*2;
    int ba=bell[model]*p[P_E1]*(v->s[0]>>8)>>15;
    int ha=p[P_E5]*(v->s[1]>>8)>>15;
    uint32_t ph=v->ph[0], bp=v->ph[1], dp=v->ph[2], seed=(uint32_t)v->s[5];
    uint32_t bi=(m->inc>>8)*ratio[model];
    if(m->inc>0x68000000u/(unsigned)ratio[model]*256u) ba=0;
    uint32_t di=model==5?(m->inc>>8)*1090u:m->inc+(m->inc>>13);
    if(model==5 && m->inc>0x18000000u)di=m->inc;
    for(unsigned i=0;i<n;i++){
        int s=0;
        for(int k=0;k<count;k++){
            uint32_t pos=ph*(unsigned)(k+1);
            if(model<3) pos+=(uint32_t)phase[k]<<22;
            else if(model==6) pos+=(dp-ph)*(unsigned)(k*k);
            s+=mulq15(sine_i(pos),a[k]);
        }
        s+=mulq15(sine_i(bp),ba/2);
        if(model==5 || model==6) s+=mulq15(sine_i(dp),ba/3);
        if(ha && v->stage<=2){
            seed=seed*1664525u+1013904223u;
            s+=mulq15((int32_t)seed>>16,ha*3);
        }
        s=clamp(s*gain/25,-30000,30000);
        /* Smooth only the first 2.9 ms. Both ends have zero slope. */
        if(v->s[2]<128) {
            int q=v->s[2]++ * 128; /* Q14 */
            int weight=((q*q>>14)*(49152-2*q))>>14;
            s=(s*weight)>>14;
        }
        out[i]+=voice_amp(s,m,i);
        ph+=m->inc; bp+=bi; dp+=di;
    }
    v->ph[0]=ph; v->ph[1]=bp; v->ph[2]=dp; v->s[5]=(int32_t)seed;
    v->s[0]-=mulq16(v->s[0],ENV_EXP[tail[model]]);
    v->s[1]-=mulq16(v->s[1],ENV_EXP[43]);
}
