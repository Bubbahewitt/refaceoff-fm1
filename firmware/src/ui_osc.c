/* SPDX-License-Identifier: GPL-3.0-only */
/* Live HYBRID oscillator pages. The source bank is immutable. */
static uint8_t osc_sel;
static int16_t osc_val[18];
static const char *const ks_sync_names[]={"OFF","1>2"};
static const char *const osc_oct_names[]={"-1","0","+1","+2"};
static const char *const osc_names[]={"OFF","SINE","TRI","SAW","PULSE","NOISE","MORPH","SUPER","FM","SYNC","FOLD"};
static const uint8_t osc_types[]={HO_OFF,HO_SINE,HO_TRI,HO_SAW,HO_PULSE,HO_NOISE,HO_MORPH,HO_SUPER,HO_FM,HO_SYNC,HO_FOLD};
static const param_desc_t osc_descs[]={
    {"OSC",F_INT,1,3,1,0,0},{"OCT",F_ENUM,0,3,1,osc_oct_names,0},
    {"WAVE",F_ENUM,0,HO_N-1,3,osc_names,0},{"LEVEL",F_INT,0,127,100,0,0},
    {"SEMI",F_INT,-48,48,0,0,0},{"FINE",F_INT,-64,63,0,0,0},{"SHAPE",F_INT,0,127,0,0,0},
    {"OSC1",F_INT,0,127,0,0,0},{"OSC2",F_INT,0,127,0,0,0},{"OSC3",F_INT,0,127,0,0,0},
    {"NOISE",F_INT,0,127,0,0,0},{"RING",F_INT,0,127,0,0,0},
    {"SYNC",F_ENUM,0,1,0,ks_sync_names,0},{"FM2>3",F_INT,0,127,0,0,0},
    {"ENV",F_INT,-64,63,0,0,0},{"VEL",F_INT,-64,63,0,0,0},
    {"ATK",F_INT,0,127,0,0,0},{"DEC",F_INT,0,127,0,0,0}
};
UI_SMALL static hy_wheel_t osc_state(void)
{
    uint32_t p=(uint32_t)(TSEL-trk)%NPART;
    const hy_patch_t *a=perf_patch();
    if(a==&hy_in[p])return hy_wheel_in[p];
    if(a==&hy_cur[p])return hy_wheel[p];
    return (hy_wheel_t){0};
}
UI_SMALL static const param_desc_t *osc_desc(uint32_t id,int16_t **vp)
{
    const hy_osc_t *o=&perf_patch()->osc[osc_sel];
    int oct=osc_state().octave[osc_sel];
    int wave=0;
    while(wave<HO_N-1 && osc_types[wave]!=o->type)wave++;
    osc_val[0]=osc_sel+1;osc_val[1]=oct+1;osc_val[2]=wave;osc_val[3]=o->level;
    osc_val[4]=o->coarse-12*oct;osc_val[5]=o->fine;osc_val[6]=o->shape;
    if(id>=7){
        const hy_patch_t *a=perf_patch();
        for(int j=0;j<3;j++)osc_val[7+j]=a->osc[j].level;
        hy_wheel_t w=osc_state();
        osc_val[10]=w.noise;osc_val[11]=a->ring;
        osc_val[12]=w.sync;osc_val[13]=w.fm;osc_val[14]=w.depth;
        osc_val[15]=w.velocity;osc_val[16]=w.attack;osc_val[17]=w.decay;
    }
    *vp=&osc_val[id];return &osc_descs[id];
}
UI_SMALL static void osc_edit(uint32_t id,int32_t steps)
{
    uint32_t p=(uint32_t)(TSEL-trk);
    if(p>=NPART || id>=18)return;
    int16_t *vp,slot=TSEL->p[P_E3];
    const param_desc_t *d=osc_desc(id,&vp);
    int32_t v=clamp(*vp+steps,d->min,d->max);
    if(v==*vp)return;
    if(!id){osc_sel=(uint8_t)(v-1);ui.force=1;return;}
    hy_patch_t patch=*perf_patch();
    hy_wheel_t w=osc_state();
    hy_osc_t *o=&patch.osc[osc_sel];
    if(slot>=(int16_t)HY_NFACTORY && !w.ks)return;
    if(id>=7){
        if(id<10)patch.osc[id-7].level=(uint8_t)v;
        else if(id==10)w.noise=(uint8_t)v;
        else if(id==11)patch.ring=(uint8_t)v;
        else if(id==12)w.sync=(uint8_t)v;
        else if(id==13)w.fm=(uint8_t)v;
        else if(id==14)w.depth=(int8_t)v;
        else if(id==15)w.velocity=(int8_t)v;
        else if(id==16)w.attack=(uint8_t)v;
        else w.decay=(uint8_t)v;
    }else if(id==1 || id==4){
        int oct=id==1?v-1:w.octave[osc_sel];
        int semi=id==4?v:osc_val[4];
        if(id==4 && w.ks)semi=clamp(semi,-12,12);
        if(12*oct+semi < -48 || 12*oct+semi > 48)return;
        w.octave[osc_sel]=(int8_t)oct;
        o->coarse=(int8_t)(12*oct+semi);
    }else if(id==2){
        hy_osc_t orig=*o;
#if KP_KLIB_COUNT
        if(w.ks){
            const uint8_t *r=klib_record((uint32_t)slot-KP_KLIB_BASE);
            if(!r || r[261])return;
            memcpy(&orig,r+128+sizeof(orig)*osc_sel,sizeof orig);
        }else
#endif
        if((uint32_t)slot<HY_NFACTORY)orig=HY_FACTORY[slot].osc[osc_sel];
        o->type=osc_types[v];
        o->flags &= ~HOF_DOUBLE;
        o->shape=0;
        if(o->type==orig.type){
            o->shape=orig.shape;o->flags|=orig.flags&HOF_DOUBLE;
        }else if(o->type==HO_SINE || o->type==HO_TRI || o->type==HO_SAW){
            o->flags|=HOF_DOUBLE;o->shape=(orig.flags&HOF_DOUBLE)?orig.shape:64;
        }
    }else if(id==3)o->level=(uint8_t)v;
    else if(id==5)o->fine=(int8_t)v;
    else o->shape=(uint8_t)v;
    hy_set_patch_for_slot(p,&patch,slot,w);ui.force=1;
}
