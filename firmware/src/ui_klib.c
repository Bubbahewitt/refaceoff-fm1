/* SPDX-License-Identifier: GPL-3.0-only */
/* Numbered original library. Decode only on the main loop, never an audio ISR.
 * P_E3 remains int16 in existing stores; factory preset indices stay uint8. */
static uint8_t klib_cache[KP_KLIB_BANK_BYTES] __attribute__((section(".pool")));
static uint16_t klib_cached=0xFFFF;
static int16_t klib_seen[NPART],klib_rate[NPART];
static int16_t klib_v[4];
static const char *const KL_MODE[]={"PART","WAIT"};
static const char *const KL_GO[]={"TURN","GO"};
static const param_desc_t KL_DESC[4]={
    {"BANK",F_INT,1,4,1,0,0},{"PROG",F_INT,0,99,0,0,0},
    {"MODE",F_ENUM,0,1,0,KL_MODE,0},{"LOAD",F_ENUM,0,1,0,KL_GO,0}
};
/* LZ4 block with strict input/output and match-distance bounds. */
UI_SMALL static int klib_unpack(const uint8_t *src,uint32_t size,uint8_t *dst,uint32_t want)
{
    uint32_t i=0,n=0,l,m,off,q,t;
    while(i<size){
        t=src[i++];l=t>>4;
        if(l==15) do{if(i>=size)return 0;q=src[i++];if(l>want || q>want-l)return 0;l+=q;}while(q==255);
        if(l>size-i || l>want-n)return 0;
        memcpy(dst+n,src+i,l);n+=l;i+=l;
        if(i==size)return n==want;
        if(size-i<2)return 0;
        off=(uint32_t)src[i]|(uint32_t)src[i+1]<<8;i+=2;
        if(!off || off>n)return 0;
        m=t&15;
        if(m==15)do{if(i>=size)return 0;q=src[i++];if(m>want || q>want-m)return 0;m+=q;}while(q==255);
        if(m>want-n || 4u>want-n-m)return 0;m+=4;
        while(m--){dst[n]=dst[n-off];n++;}
    }
    return n==want;
}
#include "ui_ks_unpack.c"
UI_SMALL static const uint8_t *klib_record(uint32_t index)
{
    uint32_t unique,block,first,count,a,b;
    if(index>=KP_KLIB_COUNT)return 0;
    unique=KP_KLIB_INDEX[index];
    if(unique>=KP_KLIB_UNIQUE)return 0;
    block=unique/KP_KLIB_BLOCK_ROWS;
    if(klib_cached!=block){
        klib_cached=0xFFFF;
        first=block*KP_KLIB_BLOCK_ROWS;
        count=KP_KLIB_UNIQUE-first;if(count>KP_KLIB_BLOCK_ROWS)count=KP_KLIB_BLOCK_ROWS;
        a=KP_KLIB_OFF[block];b=KP_KLIB_OFF[block+1];
        if(b<a || b>sizeof KP_KLIB_BLOB || !klib_unpack(KP_KLIB_BLOB+a,b-a,klib_cache,count*KP_PACKED_BYTES))return 0;
        while(count){
            --count;
            if(!ks_expand(klib_cache+count*KP_KLIB_REC_BYTES,klib_cache+count*KP_PACKED_BYTES))return 0;
        }
        klib_cached=(uint16_t)block;
    }
    return klib_cache+(unique%KP_KLIB_BLOCK_ROWS)*KP_KLIB_REC_BYTES;
}
UI_SMALL static int klib_decode(int16_t slot,int16_t rate,hy_patch_t *patch_out,hy_wheel_t *wheel_out)
{
    uint32_t index;
    const uint8_t *r;
    hy_patch_t patch;
    if(slot<(int16_t)KP_KLIB_BASE || slot>=(int16_t)(KP_KLIB_BASE+KP_KLIB_COUNT))return 0;
    index=(uint32_t)slot-KP_KLIB_BASE;r=klib_record(index);
    if(!r || r[261])return 0;
    memcpy(&patch,r+128,sizeof patch);
    str_cpy(patch.name,"KS",sizeof patch.name);fmt_int(patch.name+2,(int32_t)index+100);
    patch.lfo[1].rate=(uint8_t)clamp(rate,0,127);
    hy_wheel_t wheel={r[48]-64,r[53]-64,r[81]-64,r[98]-64,r[111]-64,r[61]-64,r[66]-64,1};
    wheel.noise=r[40];wheel.sync=(r[6]>>6)&1;wheel.fm=r[56];
    wheel.depth=r[57]-64;wheel.velocity=r[58]-64;wheel.attack=r[59];wheel.decay=r[60];
    for(uint32_t k=0;k<3;k++)wheel.octave[k]=(int8_t)(((r[6]>>(2*k))&3)-1);
    /* K FX owns the buses on part 1 only. Keep sends and wheel routes independent. */
    uint8_t seed[]={1,r[102],r[103]<=19?r[103]:0,r[104],r[105],r[105] && r[106]?1:0,
        (r[121]&7)>=2?2:0,r[109],r[112],r[115],r[114],64,
        64+(r[99]>>1),r[92],r[93],r[94],r[96],r[117],r[118],r[120]};
    memcpy(wheel.fxk,seed,sizeof seed);
    *patch_out=patch;*wheel_out=wheel;return 1;
}
UI_SMALL static int klib_stage_values(track_t *t,int16_t slot,int16_t rate)
{
    uint32_t p=(uint32_t)(t-trk);
    hy_patch_t patch;hy_wheel_t wheel;
    if(p>=NPART || !klib_decode(slot,rate,&patch,&wheel))return 0;
    hy_set_patch_for_slot(p,&patch,slot,wheel);klib_seen[p]=slot;klib_rate[p]=rate;
    return 1;
}
UI_SMALL static void klib_poll(void)
{
    uint32_t p;
    for(p=0;p<NPART;p++){
        track_t *t=&trk[p];int16_t slot=t->p[P_E3],rate=t->p[P_E4];
        if(t->eng_req!=ENGI_HYBRID || slot<(int16_t)HY_NFACTORY){klib_seen[p]=0;continue;}
        int pending=hy_gen[p]!=hy_gen_seen[p] && hy_in_slot[p]==slot;
        if(klib_seen[p]==slot && (hy_slot_seen[p]==slot+1 || pending)){
            if(klib_rate[p]!=rate){
                hy_patch_t next=pending?hy_in[p]:hy_cur[p];
                next.lfo[1].rate=(uint8_t)clamp(rate,0,127);
                hy_set_patch_for_slot(p,&next,slot,pending?hy_wheel_in[p]:hy_wheel[p]);
                klib_rate[p]=rate;
            }
            continue;
        }
        if(!klib_stage_values(t,slot,rate)){
            t->p[P_E3]=HY_INIT;klib_seen[p]=0;ui_message("KS PROGRAM PENDING");
        }
    }
}
UI_SMALL static const param_desc_t *klib_desc(uint32_t slot,int16_t **vp)
{
    const uint8_t *r=klib_record(klib_sel);
    klib_v[0]=(int16_t)(klib_sel/100u+1u);klib_v[1]=(int16_t)(klib_sel%100u);
    klib_v[2]=(int16_t)(!r || r[261]!=0);klib_v[3]=0;
    *vp=&klib_v[slot&3u];return &KL_DESC[slot&3u];
}
UI_SMALL static int klib_load(void)
{
    const uint8_t *r=klib_record(klib_sel);
    uint8_t env[4],voice;int16_t rate,slot=(int16_t)(KP_KLIB_BASE+klib_sel);
    if(!r){ui_message("LIBRARY READ ERROR");return 0;}
    if(r[261]){ui_message("FEATURES PENDING");return 0;}
    memcpy(env,r+256,4);voice=r[260];rate=r[128+__builtin_offsetof(hy_patch_t,lfo)+sizeof(hy_lfo_t)+1];
    int keep=arp_user_on(TSEL),hold=!TSEL->p[P_AMODE] && TSEL->p[P_AHOLD];
    if(kp_reverting)keep=hold=0;
    set_engine_of(TSEL,ENGI_HYBRID);
    if(!klib_stage_values(TSEL,slot,rate))return 0;
    fm1_irq_off();
    for(uint32_t k=0;k<8u;k++)TSEL->p[P_E0+k]=0;
    TSEL->p[P_E3]=slot;TSEL->p[P_E4]=rate;
    for(uint32_t k=0;k<4u;k++)TSEL->p[P_ATK+k]=env[k];
    TSEL->p[P_VOICE]=voice;TSEL->p[P_ED_FX]=0;
    /* K-Station appendix A-10. Preserve a manual arp and the running transport. */
    if(!keep){
        static const uint8_t modes[]={AM_UP,AM_DN,AM_UPDN,AM_UD2,AM_ORD,AM_RND};
        static const uint8_t rates[]={6,3,5,2,4,7,1,8,9,0,10,11,12,13,14,15};
        int flags=r[88],mode=(flags&4) && r[87]<6 ? modes[r[87]] : 0;
        TSEL->p[P_AMODE]=mode;
        TSEL->p[P_ARATE]=r[85]<16 ? rates[r[85]] : 2;
        TSEL->p[P_AOCT]=1+(flags&3);
        TSEL->p[P_AGATE]=r[86] ? r[86] : 1;
        TSEL->p[P_AORDER]=(flags&8)?2:0;
        TSEL->p[P_AHOLD]=mode ? !!(flags&16) : hold;
        arp_snd[trk_index(TSEL)%NTRK]=mode;
        if(!kp_reverting && mode && !song.playing && !song.g[G_SYNC])song.g[G_BPM]=64+r[84];
    }
    /* Seed editable track controls on explicit load only. Saved edits survive staging. */
    TSEL->p[P_DIST]=r[97];TSEL->p[P_CHOR]=r[110];
    TSEL->p[P_DLY]=r[100];TSEL->p[P_REV]=r[107];
    fm1_irq_on();sync_reload=1;ui.force=1;ui_message("PARTIAL KS PREVIEW");return 1;
}
UI_SMALL static void klib_edit(uint32_t slot,int32_t steps)
{
    if(slot==0u)klib_sel=(uint16_t)((clamp((int32_t)klib_sel/100+steps,0,3))*100+klib_sel%100u);
    if(slot==1u)klib_sel=(uint16_t)(klib_sel/100u*100u+clamp((int32_t)(klib_sel%100u)+steps,0,99));
    ui.force=1;
}
/* Display only. K-Station manual p.40, numbered by column, not row.
 * Keep raw source identities and saved names independent of panel labels. */
UI_SMALL static void klib_label(char name[16], uint32_t program)
{
    static const char *const family[] = {
        "Bass", "Hard Lead", "Arpeggio", "Dance", "Pad",
        "Keyboard", "Strings", "Brass", "Organ", "Soft Lead"
    };
    uint32_t row = program % 10u, col = (program % 100u) / 10u;
    const char *label = family[row];
    uint32_t n = (program - 100u) / 10u + 1u;
    if (program >= 400u) {
        str_cpy(name, "KS", 16);
        fmt_int(name + 2, program);
        return;
    }
    if (program >= 300u) {
        label = "USER";
        n = program - 300u;
    } else if (program >= 200u) {
        if (row == 6u) { label = "Trance"; n = col + 1u; }
        if (row == 8u) { label = col < 5u ? "Motion" : "SFX"; n = col % 5u + 1u; }
        if (row == 9u) {
            if (col >= 8u) {
                str_cpy(name, col == 8u ? "Ex Aud Trig" : "Ex Aud to FX", 16);
                return;
            }
            label = col < 5u ? "FM" : "Vocoder";
            n = col % 5u + 1u;
        }
    }
    str_cpy(name, label, 13);
    uint32_t i = str_len(name);
    name[i++] = ' ';
    name[i++] = '0' + n / 10u;
    name[i++] = '0' + n % 10u;
    name[i] = 0;
}

UI_SMALL static void klib_draw(void)
{
    const uint8_t *r=klib_record(klib_sel);uint32_t flags=r?r[261]:15u;char b[12];
    uint32_t sig=klib_sel+((uint32_t)TSEL->p[P_E3]<<10);
    if(!ui.force && ui.graph_sig==sig)return;
    ui.graph_sig=sig;cv_begin(240,H_GRAPH,C_BLACK);cv_oy=0;
    char name[16];
    fmt_int(b,klib_sel+100);
    klib_label(name,klib_sel+100);
    cv_text(4,2,&FONT_L,b,C_HI);
    cv_text(62,10,&FONT_S,name,C_AMB);
    cv_text(4,42,&FONT_S,flags?"PREVIEW PENDING":"ORIGINAL - LOCKED",C_GRAY);
    if(flags){
        if(flags&1u)cv_text(4,64,&FONT_S,"FM",C_AMB);
        if(flags&2u)cv_text(36,64,&FONT_S,"NOISE",C_AMB);
        if(flags&4u)cv_text(90,64,&FONT_S,"SYNC",C_AMB);
        if(flags&8u)cv_text(144,64,&FONT_S,"ROUTES",C_AMB);
        cv_text(4,100,&FONT_S,"ORIGINAL PRESERVED",C_DIM);
    }else cv_text(4,100,&FONT_S,TSEL->eng_req==ENGI_HYBRID && TSEL->p[P_E3]==(int16_t)(KP_KLIB_BASE+klib_sel)?"PLAYING - HOME: PERF":"HOLD HOME: LOAD",C_AMB);
    if(r && !r[125])cv_text(4,82,&FONT_S,"OUTPUT LEVEL ZERO",C_GRAY);
    cv_blit(0,Y_GRAPH);
}
