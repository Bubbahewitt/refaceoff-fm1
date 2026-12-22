/* SPDX-License-Identifier: GPL-3.0-only */
#if KP_KLIB_COUNT
#define KP_STOCK (NBANK-KP_IMPORTED_COUNT)
static int kp_source(void)
{
    if(TSEL->eng_req!=ENGI_HYBRID || user_of(TSEL)<UP_SLOTS)return -1;
    int slot=TSEL->p[P_E3];
    if(slot>=(int)KP_KLIB_BASE && slot<(int)KP_KLIB_BASE+400)return slot-KP_KLIB_BASE;
    return TSEL->preset==32 && slot==27?312:-1;
}
/* HOME order uses dense ranks so an empty USER never replaces a playing sound.
 * The original library, including displaced entries, stays available on KS LIB. */
static void kp_step(int32_t steps, int jump)
{
    uint32_t b[FAV_N], nf = fav_list(b), total, idx = preset_pos(&total);
    int ks = kp_source(), user = user_of(TSEL), bgk = 231 + up_count();
    int stock = bgk + 100, stars = stock + KP_STOCK, end = stars + nf;
    int cur;
    if (idx < nf && (ks < 0 || TSEL->preset == 32)) cur = stars + idx;
    else if (user < (int)UP_SLOTS) cur = 231 + up_rank(user);
    else if (ks >= 300) cur = bgk + ks - 300;
    else if (ks >= 231) {
        /* From an archive-only slot, step to the adjacent visible sound. */
        cur = 231 + up_rank(ks - 231);
        if (steps > 0) cur--;
    } else if (ks >= 0) cur = ks;
    else if (TSEL->eng_req == ENGI_HYBRID && TSEL->preset == 33) cur = bgk + 27;
    else cur = stock + (int)((idx - nf) % KP_STOCK);
    int to = (cur + steps % end + end) % end;
    if (jump) {
        int stops[] = {0, 100, 200, bgk, stock};
        to = steps > 0 ? 0 : stock;
        for (int i = 0; i < 5; i++) {
            if (steps > 0 && stops[i] > cur) { to = stops[i]; break; }
            if (steps < 0 && stops[i] < cur && (i == 4 || stops[i+1] <= cur)) to = stops[i];
        }
    }
    fav_at = -1;
    if (to >= stars) preset_go(to - stars);
    else if (to >= stock) preset_go(nf + to - stock);
    else if (to == bgk + 27) preset_go(nf + KP_STOCK + 1);
    else if (to >= 231 && to < bgk) preset_go(nf + NBANK + to - 231);
    else {
        klib_sel = (uint16_t)(to >= bgk ? 300 + to - bgk : to);
        if (klib_load()) {
            if (!klib_record(klib_sel)[125]) ui_message("OUTPUT LEVEL ZERO");
            else ui.msg_t = 0;
        }
    }
    if (TSEL->eng_req == ENGI_HYBRID && ui.home) go_home();
    ui.force = 1;
}
#endif

/* The SAVE cursor is a destination. Recall always follows the playing source. */
static int kp_revert_number(void)
{
    if (TSEL->user) return BGK_USER_FIRST - 1 + TSEL->user;
#if EP_ONLY
    int pos=face_program(TSEL);return pos<0?-1:pos+1;
#else
    int ks = kp_source();
    if (ks >= 0) return 100 + ks;
    if (TSEL->eng_req != ENGI_HYBRID) return -1;
    if (TSEL->preset == 33) return 427;
    if (!bank_ready) bank_resolve();
    for (uint32_t i = 0; i < KP_STOCK; i++)
        if (bank_pi[i] == TSEL->preset) return 500 + i;
    return -1;
#endif
}

static int kp_revert(void)
{
    track_t *t = TSEL;
    int ok = 0;
    if (is_drum(t) || t->eng_req >= NENGINES) return 0;
    kp_reverting = 1;
    if (t->user) {
        uint32_t k = user_of(t);
        ok = k < UP_SLOTS && !up_load(k);
#if KP_KLIB_COUNT
    } else if (t->eng_req == ENGI_HYBRID && t->p[P_E3] >= (int)KP_KLIB_BASE) {
        int ks = kp_source();
        if (ks >= 0) {
            uint16_t cursor = klib_sel;
            klib_sel = (uint16_t)ks;
            ok = klib_load();
            klib_sel = cursor;
        }
#endif
    } else if (t->preset < ENGINES[t->eng_req]->npresets) {
        apply_preset(t->preset);
        ok = 1;
    }
    kp_reverting = 0;
    if (ok) {
        arp_keep_req &= ~(1u << trk_index(t));
        part_ctl_cc(t, 1u, 0u);
        part_ctl_event(t, 0xE0u, 0u, 64u);
        ui.enc_t[EN_K1] = ui.enc_t[EN_K2] = 0;
    }
    return ok;
}
