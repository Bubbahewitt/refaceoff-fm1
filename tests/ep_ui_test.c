/* SPDX-License-Identifier: GPL-3.0-only */
/* (Re)FACE OFF on the UI framebuffer, synthetic panel, MIDI and in-memory NOR.
 * From the project root after generating headers:
 * mkdir -p build/ep-ui
 * cc -O1 -DEP_ONLY=1 -DCLIPPER_SYNTH=1 -Itests -Ibuild/gen -Ifirmware/src -Ifirmware/hal tests/ep_ui_test.c -lm -o build/ep-ui/test
 * build/ep-ui/test build/ep-ui
 */
#define KP_REAL_BANK 1
#define KP_NOR_TEST 1
#define UI_PAGES_HARNESS_ONLY 1
#include "ui_pages_test.c"

static void turn(int k, int steps)
{
    encs[panel.enc[k]] = steps;
    frames(3);
}

static void snap(const char *name)
{
    ui.msg_t = ui.hot_t = 0;
    ui.force = 1;
    frame();
    ppm(name);
}

static void midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    midi_in_q[mi_w % MQ] = (st >> 4) | (st << 8) | (d1 << 16) | (d2 << 24);
    mi_w++;
    frames(3);
}

static const voice_t *gated(uint32_t note)
{
    for (unsigned i = 0; i < NVOICE; ++i)
        if (TSEL->v[i].gate && TSEL->v[i].note == note)
            return &TSEL->v[i];
    return NULL;
}

static int playing(unsigned model)
{
    return TSEL->engine == ENGI_EP && TSEL->eng_req == ENGI_EP &&
           TSEL->preset == model && TSEL->p[P_E0] == (int)model &&
           !TSEL->user && kp_revert_number() == (int)model + 1;
}

static void revert(void)
{
    tap(B_SAVE);
    press(B_HOME);
    frames(50);
    release(B_HOME);
    frames(3);
    check(ui.home && !ui.menu, "Holding HOME in USER returns to the piano");
}

int main(int argc, char **argv)
{
    outdir = argc > 1 ? argv[1] : "build/ep-ui";
    memset(nor, 0xff, sizeof nor);
    panel = PANEL_DEFAULT;
    palette_set(0);
    sloop_splash();
    ppm("ep-boot");
    host_tracks_init();
    for (unsigned p = 0; p < NPART; ++p) {
        set_engine_of(&trk[p], TRK_DEF[p][0]);
        apply_preset_to(&trk[p], TRK_DEF[p][1]);
        trk[p].engine = trk[p].eng_req;
    }
    up_boot();
    layers_init();
    bank_resolve();
    go_home();
    frames(3);
    snap("ep-home");
    check(!strcmp(STATION_VERSION, "0.5.1") && !strcmp(STATION_NAME, "(Re)FACE OFF"), "(Re)FACE OFF version");
    check(ui.home && playing(0) && TSEL->p[P_VOICE] == V_POLY, "Clean boot enters Classic EP in poly mode");
    check(TSEL->p[P_REV] > 0 && !TSEL->p[P_DLY] && !TSEL->p[P_CHOR], "Classic reverb on, delay and chorus off");
    check(!KP_KLIB_COUNT && !KP_IMPORTED_COUNT && !up_count() && NBANK == 59, "59 factory sounds and no imported banks");
    for (unsigned i = 0; i < NPAGES; ++i)
        assert(PAGES[i].scope != SC_KLIB && (PAGES[i].scope != SC_PERF || page_hidden(i)));
    check(1, "KS library and HYBRID pages absent or hidden");
    for(unsigned i=0;i<NBANK;i++){
        assert(bank_pi[i]<ENGINES[BANK[i].e]->npresets);
        assert(TSEL->eng_req==BANK[i].e && kp_revert_number()==(int)i+1);
        turn(EN_PRESET,1);
    }
    check(playing(0),"PRESETS cycles all 59 sounds");
    turn(EN_ALGO,1);frames(6);
    check(TSEL->engine==ENGI_YC && TSEL->preset==0,"Picker opens H tonewheel");
    snap("yc-home");
    turn(EN_K1,1);check(TSEL->p[P_E7]==3,"Fast rotary");
    turn(EN_K1,-2);check(TSEL->p[P_E7]==1,"Stop rotary");
    tap(B_EDIT);
    int old[9];
    for(int i=0;i<9;i++)old[i]=drw_level(TSEL->p,i);
    for(int j=0;j<9;j++){
        if(j && j%4==0)tap(B_EDIT);
        assert(cur_page()->scope==SC_YC);
        int change=old[j]? -1:1;
        turn(EN_K1+j%4,change);old[j]+=change;
        for(int i=0;i<9;i++)assert(drw_level(TSEL->p,i)==old[i]);
        if(j==3)snap("yc-bars");
    }
    check(1,"All nine stops move independently");
    tap(B_HOME);tap(B_FX);
    check(cur_page()->scope==SC_YC,"YC motion page");
    turn(EN_K1,4);turn(EN_K3,10);snap("yc-fx");
    check(TSEL->p[P_LD_PIT]==4 && TSEL->p[P_CHOR]==10,"Organ vibrato and chorus");
    tap(B_HOME);tap(B_ENV);turn(EN_K2,6);
    check(part_ctl[0].bend>0,"Organ bend");
    tap(B_HOME);check(!part_ctl[0].bend,"Organ pitch centered");
    tap(B_SAVE);turn(EN_K1,1);turn(EN_K4,1);turn(EN_K4,1);
    check(up_used(1),"Organ USER saved");
    tap(B_HOME);turn(EN_PRESET,1);frames(4);
    check(TSEL->preset==1,"Next organ");
    turn(EN_ALGO,-1);frames(4);check(playing(0),"Back to keys");
    turn(EN_ALGO,1);frames(4);check(TSEL->preset==1 && TSEL->engine==ENGI_YC,"Remember last factory wave");
    assert(!up_load(1));frames(6);
    for(int i=0;i<9;i++)assert(drw_level(TSEL->p,i)==old[i]);
    check(TSEL->engine==ENGI_YC,"Organ USER restored");
    tap(B_SAVE);turn(EN_K1,1);turn(EN_K3,1);turn(EN_K3,1);tap(B_HOME);
    check(!up_count(),"Test organ copy removed");
    midi(0xc0,11,0);frames(5);
    check(TSEL->engine==ENGI_YC && TSEL->preset==4,"MIDI program 11 loads Y");
    turn(EN_ALGO,1);frames(6);
    check(TSEL->engine==ENGI_FMX && TSEL->preset==0,"DX picker");
    snap("dx-home");
    tap(B_EDIT);tap(B_EDIT);tap(B_EDIT);snap("dx-op");
    check(cur_page()->graph==GR_FMX,"DX op editor");
    turn(EN_K1,1);turn(EN_K4,1);
    check(fmx_cur[0].op[1].coarse==15,"DX operator ratio");
    tap(B_HOME);turn(EN_ALGO,1);frames(6);
    check(face_program(TSEL)==44,"CS picker");
    snap("cs-home");
    tap(B_EDIT);tap(B_EDIT);tap(B_EDIT);
    turn(EN_K1,1);check(harp_switch==1,"CS strum mode");
    tap(B_HOME);turn(EN_ALGO,1);frames(6);
    check(!harp_switch && TSEL->engine==ENGI_OM,"OM picker");
    snap("om-home");
    tap(B_EDIT);turn(EN_K1,1);snap("om-beat");
    check(TSEL->p[P_E4]==1,"Pop accompaniment");
    turn(EN_K1,-1);tap(B_HOME);
    for(unsigned k=0;k<16;k++)assert(OM_KEYS[key_of_lane(k)]==k);
    fm1_in.notes=(1u<<8)|1u;frames(5);
    check(om_chord==3 && gated(45) && om_held,"A minor and low A together");
    snap("om-strum");
    fm1_in.notes=1;frames(4);
    check(!om_held && gated(45),"Strum rings after chord release");
    fm1_in.notes=0;frames(4);
    check(!gated(45),"Strum key releases");
    turn(EN_ALGO,1);frames(5);check(playing(0),"Wrap OM to CP");
    midi(0xc0,58,0);frames(4);
    check(face_program(TSEL)==58,"MIDI reaches last OM preset");
    midi(0xc0, 0, 0);
    check(playing(0), "Program change 0 loads Classic EP");
    int16_t defaults[P_COUNT];
    memcpy(defaults, TSEL->p, sizeof defaults);
    const uint32_t macro[] = {P_E1, P_E2, P_LD_AMP, P_REV};
    const char *label[] = {"BELL", "TONE", "TREM", "REV"};
    for (unsigned c = 0; c < 4; ++c) {
        int16_t *value;
        const param_desc_t *d = home_param(c, &value);
        assert(!strcmp(d->label, label[c]) && value == &TSEL->p[macro[c]]);
        turn(EN_K1 + c, 1);
        assert(*value > defaults[macro[c]]);
    }
    check(1, "HOME edits Bell, Tone, Tremolo and Reverb");
    revert();
    check(!memcmp(defaults, TSEL->p, sizeof defaults), "Revert restores factory settings");
    tap(B_EDIT);
    snap("ep-piano");
    check(cur_page()->scope == SC_ENGINE && cur_page()->id[0] == P_E0, "EDIT first page opens MODEL, BELL, TONE and TOUCH");
    turn(EN_K1, 1);
    check(TSEL->p[P_E0] == 1 && TSEL->p[P_E1] == defaults[P_E1], "MODEL edits the sound in place");
    tap(B_EDIT);
    snap("ep-action");
    check(cur_page()->scope == SC_ENGINE && cur_page()->id[0] == P_E4, "EDIT second page opens BARK, HAMR, DAMP and STRK");
    turn(EN_K4, -8);
    int strike = TSEL->p[P_E7];
    tap(B_HOME);
    fm1_in.notes = 1u << 7;
    frames(4);
    const voice_t *v = gated(60);
    check(v && v->vel == strike && strike < defaults[P_E7], "Panel uses edited strike velocity");
    snap("ep-key");
    fm1_in.notes = 0;
    frames(3);
    check(!gated(60), "Panel key releases cleanly");
    midi(0x90, 61, 36);
    check(gated(61) && gated(61)->vel == 36, "MIDI velocity is independent of panel strike");
    midi(0xb0, 64, 127);
    midi(0x80, 61, 0);
    check(gated(61) && gated(61)->sus, "Pedal keeps the released note sounding");
    snap("ep-pedal");
    midi(0xb0, 64, 0);
    check(!gated(61), "Pedal up lifts the sustained gate");
    press(B_ENV); frames(16);
    fm1_in.notes=1u<<7; frames(4); fm1_in.notes=0; frames(3);
    check(ui.home && gated(60) && gated(60)->sus,"ENV holds panel key");
    midi(0xb0,64,127);
    release(B_ENV); frames(2);
    check(ui.home && gated(60),"MIDI pedal survives ENV release");
    midi(0xb0,64,0);
    check(!gated(60),"Both pedals up");
    midi(0x90,60,95);
    press(B_ENV); midi(0x80,60,0); midi(0xb0,64,127); midi(0xb0,64,0);
    check(gated(60) && gated(60)->sus,"ENV survives MIDI pedal release");
    midi(0x90,62,95);
    release(B_ENV); frames(2);
    check(ui.home && !gated(60) && gated(62),"Short pedal catch preserves held key and page");
    midi(0x80,62,0);
    tap(B_ENV);
    check(cur_page()->scope==SC_CP && !ui.home,"ENV tap opens wheels");
    turn(EN_K1,10); turn(EN_K2,-9);
    check(part_ctl[0].mw>0 && part_ctl[0].bend<0,"Wheels adjust MOD and pitch");
    snap("wheels");
    turn(EN_K2,120); check(part_ctl[0].bend>0,"Positive bend");
    turn(EN_K1,-150); tap(B_HOME);
    check(ui.home && !part_ctl[0].bend && !part_ctl[0].mw,"HOME centers pitch");
    tap(B_FX);
    check(cur_page()->id[0]==CP_DRIVE && cur_page()->scope==SC_CP,"CP Drive");
    turn(EN_K1,3); turn(EN_K2,1); turn(EN_K3,12); turn(EN_K4,1);
    check(TSEL->p[P_ED_FLT]==1 && TSEL->p[P_DIST]>0,"Wah and drive");
    midi(0x90,60,100); frames(12); snap("cp-drive");
    tap(B_FX); turn(EN_K1,1); turn(EN_K2,5); turn(EN_K3,4); frames(10);
    check(TSEL->p[P_ITYPE]==IT_PHASER && !TSEL->p[P_CHOR],"Phaser enabled");
    snap("cp-mod");
    turn(EN_K1,-1);
    check(TSEL->p[P_CHOR] && !TSEL->p[P_ITYPE],"Chorus selected");
    tap(B_FX); turn(EN_K1,2); turn(EN_K2,20); turn(EN_K3,1); turn(EN_K4,1);
    check(song.g[G_DMODE]==DM_TAPE && TSEL->p[P_DLY]>0,"Tape delay");
    snap("cp-delay"); midi(0x80,60,0); frames(32);
    turn(EN_K1,-2); check(song.g[G_DMODE]==DM_MONO,"Digital delay");
    tap(B_FX);
    check(cur_page()->graph == GR_FX, "FX sends remain accessible");
    turn(EN_K4, 4);
    int rev = TSEL->p[P_REV];
    tap(B_HOME);
    tap(B_SAVE);
    snap("ep-user");
    check(cur_page()->graph == GR_USER && !ui.uslot, "SAVE opens first empty USER slot");
    turn(EN_K4, 1);
    check(!up_used(0), "Saving requires two turns");
    turn(EN_K4, 1);
    check(up_used(0) && !TSEL->user, "Save makes a copy and retains source identity");
    memset(up_bank, 0, sizeof up_bank);
    up_boot();
    turn(EN_K2, 1);
    turn(EN_K2, 1);
    check(user_of(TSEL) == 0 && TSEL->p[P_E0] == 1 && TSEL->p[P_E7] == strike && TSEL->p[P_REV] == rev,
          "USER reload restores model, strike and FX from simulated flash");
    tap(B_HOME);
    turn(EN_K4, -1);
    revert();
    check(user_of(TSEL) == 0 && TSEL->p[P_REV] == rev, "USER revert follows the playing source");
    turn(EN_ALGO, 1);
    check(TSEL->eng_req==ENGI_YC,"ALGORITHM selects YC from USER");
    midi(0xc0,2,0);frames(6);
    tap(B_SAVE);
    tap(B_SAVE);
    snap("ep-presets");
    check(cur_page()->graph == GR_BROWSE, "Second SAVE opens PRESETS");
    turn(EN_K4, 1);
    check(fav_has(2), "Favorite added");
    tap(B_HOME);
    turn(EN_PRESET, -3);
    check(playing(2) && fav_at == 0, "PRESETS reaches the favorite before Classic EP");
    turn(EN_PRESET, -1);
    check(user_of(TSEL) == 0, "PRESETS reaches USER after OM");
    turn(EN_ALGO, 1);
    check(TSEL->eng_req==ENGI_YC && fav_at < 0,"ALGORITHM from favorite list");
    midi(0xc0, 6, 0);
    check(playing(6), "Favorites do not renumber MIDI programs");
    for(unsigned f=0;f<4;f++){
        static const unsigned first[]={0,7,12,44};
        midi(0xc0,first[f],0);frames(5);
        tap(B_EDIT);
        for(int k=0;k<18 && !(cur_page()->scope==SC_YC && cur_page()->id[0]==FACE_HARP);k++)tap(B_EDIT);
        assert(cur_page()->scope==SC_YC && cur_page()->id[0]==FACE_HARP);
        turn(EN_K1,1);tap(B_HOME);
        fm1_in.notes=(1u<<5)|(1u<<11);frames(5);
        assert(harp_switch && om_chord==2 && gated(60));
        fm1_in.notes=0;frames(5);assert(!gated(60));
        tap(B_ENV);turn(EN_K2,4);assert(part_ctl[0].bend);
        tap(B_HOME);assert(!part_ctl[0].bend);
    }
    check(1,"All four main instruments support harp mode and pitch centering");
    midi(0xc0,0,0);frames(5);
    check(!TSEL->p[P_E5] && !TSEL->p[P_ATK],"Quiet hammer, instant attack");
    press(B_FX);frames(24);
    fm1_in.notes=1u<<9;frames(4);snap("tape");
    check(tape_bank && punch.req==5 && punch.cur==TP_SCATTER && ui.layer==LY_FX,"TAPE defaults to the new bank");
    int saved_filter=song.g[G_FILT],saved_dust=song.g[G_DUST];
    turn(EN_K1,-3);turn(EN_K2,3);turn(EN_K3,-3);turn(EN_K4,3);
    check(tape_knob[0]<100 && tape_knob[1]>50 && tape_knob[2]<100 && tape_knob[3]>0 &&
          song.g[G_FILT]==saved_filter && song.g[G_DUST]==saved_dust,"TAPE knobs independent of PUNCH");
    turn(EN_ALGO,-1);frames(4);snap("punch");
    check(punch.req==5 && punch.cur==5 && ui.layer==LY_FX,"FX held opens reverse");
    turn(EN_ALGO,1);frames(4);
    check(tape_bank && punch.cur==TP_SCATTER && playing(0),"FX + ALGORITHM returns to TAPE on the same instrument");
    release(B_FX);frames(4);
    check(punch.cur<0 && ui.home,"Release FX first returns dry");
    fm1_in.notes=0;frames(3);
    tap(B_FX);check(cur_page()->scope==SC_CP,"Tap FX opens CP controls");
    frames(6);tap(B_FX);frames(4);
    check(ly_lock==LY_FX && ui.layer==LY_FX && punch.hold && !fm1_in.buttons && ui.home,
          "Double tap FX stays on TAPE with both hands free");
    fm1_in.notes=1u<<7;frames(6);snap("tape-locked");
    check(punch.cur==TP_FREEZE && !gated(60),"Locked FX routes white keys to effects");
    fm1_in.notes=0;frames(6);
    check(punch.cur<0 && ly_lock==LY_FX,"Releasing a key ends only its effect");
    turn(EN_ALGO,-1);frames(4);
    check(!tape_bank && ly_lock==LY_FX && playing(0),"Banks switch while locked");
    fm1_in.notes=1u<<9;frames(4);
    check(punch.cur==PX_REV,"Original effects also available without holding FX");
    tap(B_FX);frames(4);
    check(ly_lock==LY_PLAY && ui.layer==LY_PLAY && ui.home && punch.cur<0 && !punch.hold,
          "Single FX tap exits and clears a held effect");
    fm1_in.notes=0;frames(3);
    tap(B_FX);frames(23);tap(B_FX);frames(3);
    check(ly_lock==LY_PLAY && cur_fam()==FAM_FX && cur_page()->id[0]!=CP_DRIVE,"Spaced taps still page through instrument FX");
    turn(EN_K2,1);
    tap(B_HOME);tap(B_EDIT);
    uint8_t was_page=ui.page;
    tap(B_FX);frames(7);tap(B_FX);frames(6);
    check(ly_lock==LY_FX && !tape_bank,"Double tap also locks PUNCH");
    tap(B_HOME);frames(3);
    check(ly_lock==LY_PLAY && !ui.home && ui.page==was_page,"HOME unlocks to the original editor");
    tap(B_HOME);tap(B_FX);turn(EN_K1,1);tap(B_FX);
    check(ly_lock==LY_PLAY && cur_fam()==FAM_FX,"Changing a knob between taps cancels double tap");
    tap(B_HOME);press(B_FX);frames(4);tap(B_HOME);release(B_FX);frames(3);
    check(ly_lock==LY_FX && ui.layer==LY_FX,"FX plus HOME shortcut still locks");
    tap(B_FX);frames(2);check(ly_lock==LY_PLAY && ui.home,"FX tap unlocks either shortcut");
    tap(B_FX);frames(5);tap(B_FX);frames(3);
    tap(B_PLAY);frames(3);
    check(song.playing && ly_lock==LY_FX,"PLAY works with FX locked");
    tap(B_REC);frames(3);
    check(song.rec && ly_lock==LY_FX,"REC works with FX locked");
    fm1_in.notes=1u<<7;frames(4);
    check(punch.req==4 && !TSEL->step[0].n && !TSEL->step[1].n,
          "Hands-free effect keys stay out of the recorded pattern");
    fm1_in.notes=0;frames(3);tap(B_REC);tap(B_PLAY);frames(3);
    check(!song.playing && !song.rec && ly_lock==LY_FX,"Stopping returns to the locked grid");
    tap(B_FX);frames(3);
    tap(B_FX);frames(4);tap(B_FX);frames(4);
    /* A scan interrupt can change the button level just after the UI
     * collected edges. The unlock event then arrives a frame later. */
    fm1_in.buttons |= BT(B_FX);frame();
    edges_btn |= BT(B_FX);frame();
    release(B_FX);frames(3);
    check(ui.home && ly_lock==LY_PLAY,"A late FX edge unlocks without reopening the FX editor");
    tap(B_GLO);frames(4);
    check(!peach_on && cur_fam()==FAM_GLO,"Single GLO keeps global settings");
    tap(B_GLO);frames(5);snap("peach");
    check(ui.home && peach_on && punch.cur==TP_PEACH && peach_frames,"Double GLO toggles Peach and shows quote");
    tap(B_GLO);frames(4);tap(B_GLO);frames(5);
    check(!peach_on && punch.cur<0 && ui.home,"Double GLO returns to dry");
    tape_bank=1;
    tap(B_FX);frames(4);tap(B_FX);frames(4);
    for(int i=0;i<4;i++){
        fm1_in.notes=1u<<key_of_white(i);frames(5);
        check(punch.req==i && punch.cur==16+i && punch.g==32767 && tape.mix>0,"First row locked TAPE key reaches full wet gain");
        fm1_in.notes=0;frames(6);
    }
    printf("Failures %d\n", fails);
    return fails != 0;
}
