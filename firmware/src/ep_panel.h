/* SPDX-License-Identifier: GPL-3.0-only */
/* Small mixed-scope performance pages. Keep a single source for the
 * displayed value, including changes from MIDI and the regular FX pages. */
enum { CP_MOD, CP_PITCH, CP_STRIKE, CP_TREM, CP_DRIVE, CP_WAH, CP_RATE,
       CP_SWIRL, CP_DEPTH, CP_SPEED, CP_REV, CP_DELAY, CP_SEND, CP_TIME, CP_FB };
static const char *const cp_motion[]={"TREM","WAH"};
static const char *const cp_modfx[]={"CHOR","PHASE"};
static const char *const cp_delay[]={"DIGI","PING","TAPE"};
static const param_desc_t cp_params[]={
    PD("MOD",F_INT,0,127,0), PD("PITCH",F_INT,-100,100,0),
    PD("STRK",F_INT,1,127,88), PD("DEPTH",F_PCT,0,127,0),
    PD("DRIVE",F_PCT,0,127,0), PE("MODE",cp_motion,0), PD("RATE",F_LFOHZ,0,127,70),
    PE("MODE",cp_modfx,0), PD("DEPTH",F_PCT,0,127,0), PD("SPEED",F_LFOHZ,0,127,40),
    PD("REV",F_PCT,0,127,0), PE("MODE",cp_delay,0), PD("DEPTH",F_PCT,0,127,0),
    PE("TIME",N_DLY,1), PD("FDBK",F_PCT,0,120,60)
};
static const param_desc_t *cp_desc(unsigned id,int16_t **vp)
{
    static int16_t switches[2];
    int16_t *p=TSEL->p;
    int ph=p[P_ITYPE]==CP_PHASER_ID;
    switch(id){
    case CP_MOD: case CP_PITCH: return perf_desc(id,vp);
    case CP_STRIKE: *vp=p+P_E7; break;
    case CP_TREM: *vp=p+P_LD_AMP; break;
    case CP_DRIVE: *vp=p+P_DIST; break;
    case CP_WAH: switches[0]=p[P_ED_FLT]==1; *vp=switches; break;
    case CP_RATE: *vp=p+P_LRATE; break;
    case CP_SWIRL: switches[1]=ph; *vp=switches+1; break;
    case CP_DEPTH: *vp=p+(ph?P_IB:P_CHOR); break;
    case CP_SPEED: *vp=ph?p+P_IA:song.g+G_CRATE; break;
    case CP_REV: *vp=p+P_REV; break;
    case CP_DELAY: *vp=song.g+G_DMODE; break;
    case CP_SEND: *vp=p+P_DLY; break;
    case CP_TIME: *vp=song.g+G_DTIME; break;
    case CP_FB: *vp=song.g+G_DFDBK; break;
    default: *vp=0; return 0;
    }
    return cp_params+id;
}
