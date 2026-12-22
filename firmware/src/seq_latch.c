/* SPDX-License-Identifier: GPL-3.0-only */
/* Only panel keys latch. MIDI out still gets its ordinary release. */
static uint32_t oct_notes[NTRK][4];
static volatile uint8_t oct_count[NTRK],oct_clear;
static int oct_has(uint32_t tr,uint32_t n)
{
    return n<128 && !!(oct_notes[tr][n>>5]&(1u<<(n&31u)));
}
static void oct_capture(uint32_t tr)
{
    track_t *t=&trk[tr];
    if(t->p[P_AHOLD] || t->p[P_AMODE] || t->p[P_CHORD] || midi_local_off || is_drum(t))return;
    fm1_irq_off();
    for(uint32_t k=0;k<27;k++){
        if(!(fm1_in.notes&(1u<<k)) || kb_kind[k]!=KS_NOTE || kb_trk[k]!=tr || kb_n[k]!=1)continue;
        uint32_t n=kb_nt[k][0];
        if(n<128 && !oct_has(tr,n) && (live_held[tr][n>>5]&(1u<<(n&31u)))){
            oct_notes[tr][n>>5]|=1u<<(n&31u);oct_count[tr]++;
        }
    }
    fm1_irq_on();
}
static void oct_drop(uint32_t tr,uint32_t n)
{
    oct_notes[tr][n>>5]&=~(1u<<(n&31u));oct_count[tr]--;
    if(!(mi_trk_held[tr][n>>5]&(1u<<(n&31u))))input_off(&trk[tr],n);
}
static void oct_flush(uint32_t tr)
{
    for(uint32_t n=0;n<128;n++)if(oct_has(tr,n))oct_drop(tr,n);
}
