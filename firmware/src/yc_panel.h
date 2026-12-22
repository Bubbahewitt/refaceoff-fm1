/* SPDX-License-Identifier: GPL-3.0-only */
/* Drawbars are stored in pairs. Expose the nine independent stops to UI. */
enum { YC_MOD=9,YC_BEND,YC_SPEED,YC_PERC,YC_MODEL,YC_DRIVE,YC_REV,YC_VIB,YC_RATE,YC_CHOR,YC_CSPEED,FACE_HARP,OM_BEAT,OM_BPM,OM_DRUM,OM_BASS,OM_TONE,OM_SHINE,OM_PAD,OM_REL };
static const param_desc_t yc_stops[]={
    PD("16'",F_INT,0,8,0), PD("5 1/3",F_INT,0,8,0), PD("8'",F_INT,0,8,0),
    PD("4'",F_INT,0,8,0), PD("2 2/3",F_INT,0,8,0), PD("2'",F_INT,0,8,0),
    PD("1 3/5",F_INT,0,8,0), PD("1 1/3",F_INT,0,8,0), PD("1'",F_INT,0,8,0)
};
static const param_desc_t *yc_desc(unsigned id,int16_t **vp)
{
    static int16_t bars[9];
    static const param_desc_t vib=PD("VIB",F_INT,0,24,0);
    static const param_desc_t chorus=PD("CHOR",F_PCT,0,127,0);
    unsigned target;
    if(id<9){
        bars[id]=drw_level(TSEL->p,id);
        *vp=&bars[id];
        return yc_stops+id;
    }
    static const param_desc_t harp=PD("HARP",F_INT,0,1,0);
    switch(id){
    case FACE_HARP:*vp=&harp_switch;return &harp;
    case OM_BEAT:target=P_E4;break;
    case OM_BPM:*vp=song.g+G_BPM;return &GP[G_BPM];
    case OM_DRUM:target=P_E5;break;
    case OM_BASS:target=P_E6;break;
    case OM_TONE:target=P_E0;break;
    case OM_SHINE:target=P_E1;break;
    case OM_PAD:target=P_E2;break;
    case OM_REL:target=P_REL;break;
    case YC_MOD: case YC_BEND: return perf_desc(id-YC_MOD,vp);
    case YC_SPEED: target=P_E7; break;
    case YC_PERC: target=P_E4; break;
    case YC_MODEL: target=P_E0; break;
    case YC_DRIVE: target=P_DIST; break;
    case YC_REV: target=P_REV; break;
    case YC_VIB: *vp=TSEL->p+P_LD_PIT; return &vib;
    case YC_RATE: target=P_LRATE; break;
    case YC_CHOR: *vp=TSEL->p+P_CHOR; return &chorus;
    case YC_CSPEED: *vp=song.g+G_CRATE; return &GP[G_CRATE];
    default: *vp=0; return 0;
    }
    *vp=TSEL->p+target;
    return track_desc(TSEL,target);
}
