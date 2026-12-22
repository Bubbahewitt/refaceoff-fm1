/* SPDX-License-Identifier: GPL-3.0-only */
/* The patch owns the two KS LFOs and modulation envelope. The Clipper
 * track LFO and main amplitude ADSR remain independent. */
enum {
    KT_CUT=24,KT_RES,KT_ENV,KT_LFO,KT_TYPE,KT_KEY,KT_DRIVE,KT_WHEEL,
    KT_RATE1,KT_WAVE1,KT_FADE1,KT_CLOCK1,KT_RATE2,KT_WAVE2,KT_FADE2,KT_CLOCK2,
    KT_A,KT_D,KT_S,KT_R,KT_AMPVEL,KT_MODVEL,
    KT_KEY1,KT_LOCK1,KT_MULTI1,KT_KEY2,KT_LOCK2,KT_MULTI2,
    KT_P1,KT_P2,KT_P3,KT_VIB,KT_PW1,KT_PW2,KT_PW3,
    KT_EP1,KT_EP2,KT_EP3,KT_EW1,KT_EW2,KT_EW3,KT_END
};
static const char *const kt_bool[]={"OFF","ON"};
static const char *const kt_clock[]={"FREE","SYNC"};
/* HY_SYNC_DIV in 96 ticks per quarter. */
static const char *const kt_div[]={"1/32","16T","1/16","8T","1/8","4T","1/4","2T","1/2","1/2D","1 BAR","1.5B","2 BAR","4 BAR","8 BAR"};
static const param_desc_t kt_div_desc={"DIV",F_ENUM,0,14,6,kt_div,0};
#define KV(name) {name,F_INT,0,127,0,0,0}
#define KD(name) {name,F_INT,-64,63,0,0,0}
#define KB(name) {name,F_ENUM,0,1,0,kt_bool,0}
#define KLO KV("SPEED"),{"WAVE",F_ENUM,0,HW_N-1,0,N_HY_LFOW,0},KV("DELAY"),{"CLOCK",F_ENUM,0,1,0,kt_clock,0}
static const param_desc_t kt_fmvel=KD("FM"),kt_strike={"KEY",F_INT,1,127,100,0,0};
static const param_desc_t kt_filter_amt=KD("FILT");
static const param_desc_t kt_param[]={
    KV("CUT"),KV("RES"),KD("ENV"),KD("LFO2"),
    {"TYPE",F_ENUM,0,HF_N-1,1,N_HY_FLT,0},{"KEY",F_INT,-64,64,0,0,0},KV("DRIVE"),KD("WHEEL"),
    KLO,KLO,KV("ATK"),KV("DEC"),KV("SUS"),KV("REL"),KD("AMP"),KD("MOD"),
    KB("KEY"),KB("LOCK"),KB("MULTI"),KB("KEY"),KB("LOCK"),KB("MULTI"),
    KD("OSC1"),KD("OSC2"),KD("OSC3"),KD("MW"),
    KD("PW1"),KD("PW2"),KD("PW3"),KD("OSC1"),KD("OSC2"),KD("OSC3"),KD("PW1"),KD("PW2"),KD("PW3")
};
#undef KV
#undef KD
#undef KB
#undef KLO
_Static_assert(NELEM(kt_param)==KT_END-KT_CUT,"top panel descriptors");
static int16_t kt_v[KT_END-KT_CUT];
/* First reuse the original direct route. Additional live rows leave all
 * sixteen original destinations available, including on dense patches. */
static const hy_slot_t kt_routes[]={
    {HS_LFO3,0,HD_CUT,0},
    {HS_LFO2,0,HD_P1,0},{HS_LFO2,0,HD_P2,0},{HS_LFO2,0,HD_P3,0},{HS_LFO2,HS_MW,HD_PITCH,0},
    {HS_LFO3,0,HD_SH1,0},{HS_LFO3,0,HD_SH2,0},{HS_LFO3,0,HD_SH3,0},
    {HS_ENV2,0,HD_P1,0},{HS_ENV2,0,HD_P2,0},{HS_ENV2,0,HD_P3,0},
    {HS_ENV2,0,HD_SH1,0},{HS_ENV2,0,HD_SH2,0},{HS_ENV2,0,HD_SH3,0}
};
_Static_assert(NELEM(kt_routes)==HY_EXTRA,"live routes");
static int kt_index(const hy_patch_t *p,uint32_t r)
{
    const hy_slot_t *s=&kt_routes[r];
    for(int k=0;k<HY_NSLOT;k++)
        if(p->mod[k].src==s->src && p->mod[k].via==s->via && p->mod[k].dst==s->dst)return k;
    return -1;
}
static int kt_amp(const hy_patch_t *p,const hy_wheel_t *w)
{
    return w->ks || w->vel_live ? w->amp_vel : (p->rsv&HP_FLAT_VELOCITY)?0:63;
}
UI_SMALL static const param_desc_t *kt_desc(uint32_t id,int16_t **vp)
{
    const hy_patch_t *p=perf_patch();
    const hy_flt_t *f=p->flt;
    hy_wheel_t w=osc_state();
    const param_desc_t *d=&kt_param[id-KT_CUT];
    if((id==KT_ENV || id==KT_LFO) && cur_page()->fam!=FAM_EDIT)d=&kt_filter_amt;
    int v=0;
    if(id==KT_LFO || id>=KT_P1){
        uint32_t r=id==KT_LFO?0:id-KT_P1+1;
        int i=kt_index(p,r);
        v=i<0?w.extra[r].amt:p->mod[i].amt;
    }else if(id>=KT_KEY1){
        uint32_t j=id-KT_KEY1;
        v=!!(p->lfo[j/3].flags & (j%3==0?HL_KEY:j%3==1?HL_LOCK:HL_MULTI));
    }else if(id==KT_AMPVEL)v=kt_amp(p,&w);
    else if(id==KT_MODVEL)v=w.mod_vel;
    else if(id>=KT_A)v=p->env2[id-KT_A];
    else if(id>=KT_RATE1){
        const hy_lfo_t *l=&p->lfo[(id-KT_RATE1)/4];
        switch((id-KT_RATE1)%4){
        case 0:v=l->rate;if(l->flags&HL_SYNC){v=v*HY_NSYNC/128;d=&kt_div_desc;}break;
        case 1:v=l->wave;break;
        case 2:v=l->fade;break;
        default:v=!!(l->flags&HL_SYNC);break;
        }
    }else switch(id){
    case KT_CUT:v=f->cut;break;
    case KT_RES:v=f->res;break;
    case KT_ENV:v=f->env;break;
    case KT_TYPE:v=f->type;break;
    case KT_KEY:v=f->key;break;
    case KT_DRIVE:v=p->drive;break;
    case KT_WHEEL:v=w.cut;break;
    }
    *vp=&kt_v[id-KT_CUT];**vp=v;return d;
}
UI_SMALL static void kt_edit(uint32_t id,int32_t steps)
{
    uint32_t part=(uint32_t)(TSEL-trk);
    if(part>=NPART || id>=KT_END)return;
    int16_t *vp,slot=TSEL->p[P_E3];
    const param_desc_t *d=kt_desc(id,&vp);
    int v=clamp(*vp+steps,d->min,d->max);
    if(v==*vp)return;
    hy_patch_t p=*perf_patch();hy_wheel_t w=osc_state();
    if(slot>=(int16_t)HY_NFACTORY && !w.ks)return;
    if(id==KT_LFO || id>=KT_P1){
        uint32_t r=id==KT_LFO?0:id-KT_P1+1;
        int i=kt_index(&p,r);
        if(i>=0)p.mod[i].amt=v;
        else{w.extra[r]=kt_routes[r];w.extra[r].amt=v;}
    }else if(id>=KT_KEY1){
        uint32_t j=id-KT_KEY1;
        uint8_t mask=j%3==0?HL_KEY:j%3==1?HL_LOCK:HL_MULTI;
        p.lfo[j/3].flags=(p.lfo[j/3].flags&~mask)|(v?mask:0);
    }else if(id==KT_AMPVEL){w.amp_vel=v;w.vel_live=1;}
    else if(id==KT_MODVEL)w.mod_vel=v;
    else if(id>=KT_A)p.env2[id-KT_A]=v;
    else if(id>=KT_RATE1){
        hy_lfo_t *l=&p.lfo[(id-KT_RATE1)/4];
        switch((id-KT_RATE1)%4){
        case 0:
            l->rate=(l->flags&HL_SYNC)?(v*128+HY_NSYNC-1)/HY_NSYNC:v;
            if(id==KT_RATE2 && w.ks)TSEL->p[P_E4]=l->rate;
            break;
        case 1:l->wave=v;break;
        case 2:l->fade=v;break;
        default:l->flags=(l->flags&~HL_SYNC)|(v?HL_SYNC:0);break;
        }
    }else switch(id){
    case KT_CUT:p.flt[0].cut=v;break;
    case KT_RES:p.flt[0].res=v;break;
    case KT_ENV:p.flt[0].env=v;break;
    case KT_TYPE:p.flt[0].type=v;break;
    case KT_KEY:p.flt[0].key=v;break;
    case KT_DRIVE:p.drive=v;break;
    case KT_WHEEL:w.cut=v;break;
    }
    hy_set_patch_for_slot(part,&p,slot,w);ui.force=1;
}
