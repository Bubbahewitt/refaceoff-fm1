/* SPDX-License-Identifier: GPL-3.0-only */
/* Expand compact KS records on the UI thread only. Walking backwards
 * keeps the remaining input intact, including row 0 which aliases dst. */
static int ks_expand(uint8_t *dst,const uint8_t *r)
{
    static const uint8_t waves[]={HO_SINE,HO_TRI,HO_SAW,HO_PULSE};
    static const uint8_t modes[]={1,2,0,0};
    hy_patch_t p;memset(&p,0,sizeof p);
    uint32_t n=0,k,phase=r[80]>>3;
    for(k=0;k<130;k++)if(r[k]>127)return 0;
    if(r[130]>1 || phase>15)return 0;
#define ADD_ROUTE(S,V,D,X) do { int val=(int)(X)-64; if(val){ \
    if(n>=HY_NSLOT)return 0; p.mod[n++]=(hy_slot_t){S,V,D,val}; } } while(0)
    for(k=0;k<3;k++){
        const uint8_t *q=r+7+k*8;
        int coarse=(((r[6]>>(k*2))&3)-1)*12+q[0]-64;
        uint8_t ty=waves[(r[5]>>(k*2))&3],shape=q[5],flags=phase?(phase<<4)|HOF_RESET:0;
        if(ty==HO_PULSE)shape=clamp((shape<64?64-shape:shape-64)*2,0,127);
        else flags|=HOF_DOUBLE;
        p.osc[k]=(hy_osc_t){ty,coarse,q[1]-64,r[37+k],shape,flags};
        if(!r[130] || !k)ADD_ROUTE(HS_BEND,0,r[130]?HD_SPALL:HD_SP1+k,q[2]);
        ADD_ROUTE(HS_LFO2,0,HD_P1+k,q[3]);
        ADD_ROUTE(HS_ENV2,0,HD_P1+k,q[4]);
        ADD_ROUTE(HS_LFO3,0,HD_SH1+k,q[6]);
        ADD_ROUTE(HS_ENV2,0,HD_SH1+k,q[7]);
    }
    ADD_ROUTE(HS_LFO2,HS_MW,HD_PITCH,r[34]);
    ADD_ROUTE(HS_LFO3,0,HD_CUT,r[51]);
    ADD_ROUTE(HS_MW,0,HD_DLYSEND,r[101]);
    ADD_ROUTE(HS_MW,0,HD_REVSEND,r[108]);
    ADD_ROUTE(HS_MW,0,HD_SPALL,r[31]);
#undef ADD_ROUTE
    p.ring=r[41];p.drift=r[2];p.drive=r[43];
    p.flt[0]=(hy_flt_t){(r[0]&32)?HF_LP24:HF_LP12,r[46],r[44],r[52]-64,(r[47]*64+63)/127,0};
    memcpy(p.env2,r+67,4);p.env3[2]=127;
    for(k=0;k<2;k++){
        uint8_t flags=((r[79]>>(1+3*k))&1) | (r[73+3*k]?HL_SYNC:0) |
            (((r[79]>>(2+3*k))&1)*HL_LOCK) | (((r[78]>>k)&1)*HL_MULTI);
        p.lfo[k]=(hy_lfo_t){1+((r[78]>>(2+2*k))&3),r[128+k],flags,r[74+3*k]};
    }
    p.level=clamp(r[125],0,100);
    p.rsv=HP_FILTER_RANGE | (r[61]==64 && r[66]==64 && r[58]==64);
    if(dst!=r)memcpy(dst,r,128);
    memcpy(dst+128,&p,sizeof p);memcpy(dst+256,r+62,4);
    dst[260]=modes[(r[0]>>3)&3];dst[261]=0;
    return 1;
}
