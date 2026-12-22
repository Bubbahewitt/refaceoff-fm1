/* SPDX-License-Identifier: GPL-3.0-only */
/* EP Station. A playable model is stored in E0, independent of the browser
 * index so that variations in USER retain the correct physical voice. */
static const char *const EP_NAMES[] = {"CLASSIC EP","TINES I","TINES II","REED","CLAVI","TOY PIANO","CP GRAND"};
#define EP_FX(trem,rate) XP(P_LD_AMP+1,trem, P_LRATE+1,rate, P_MWDST+1,MD_TREM)
static const preset_t EP_PRESETS[] = {
    /* model, bell, tone, touch, bark, hammer, damper, panel strike */
    {"CLASSIC EP", {0,64,77,64,64,0,58,88}, {0,126,0,66}, 0,0, FX(0,0,0,6), EP_FX(12,70)},
    {"TINES I",    {1,36,48,64,82,0,52,88}, {0,124,0,73}, 0,0, FX(9,0,0,17), EP_FX(35,82)},
    {"TINES II",   {2,82,89,64,47,0,42,88}, {0,126,0,71}, 0,0, FX(0,26,0,20), EP_FX(21,87)},
    {"REED",       {3,31,63,64,87,0,64,88}, {0,116,0,68}, 0,0, FX(14,0,0,15), EP_FX(27,90)},
    {"CLAVI",      {4,45,87,64,75,0,75,88}, {0,109,0,56}, 0,0, FX(10,0,0,8),  EP_FX(0,88)},
    {"TOY PIANO",  {5,86,76,64,44,0,51,88}, {0,103,0,89}, 0,0, FX(0,0,0,25),  EP_FX(0,84)},
    {"CP GRAND",   {6,55,73,64,66,0,64,88}, {0,121,0,69}, 0,0, FX(0,18,0,23), EP_FX(0,82)}
};
#undef EP_FX
#include "ep_voice.h"
static const char *const EP_SHORT[]={"CLASS","TINE1","TINE2","REED","CLAVI","TOY","GRAND"};
static const engine_t ENG_EP = {
    "EP", {"PIANO", "ACTION"},
    {
        {"MODEL", F_ENUM,0,6,0,EP_SHORT,0},
        {"BELL", F_PCT,0,127,64,0,0},
        {"TONE", F_PCT,0,127,77,0,0},
        {"TOUCH", F_INT,0,127,64,0,0},
        {"BARK", F_PCT,0,127,64,0,0},
        {"HAMR", F_PCT,0,127,0,0,0},
        {"DAMP", F_PCT,0,127,58,0,0},
        {"STRK", F_INT,1,127,88,0,0}
    },
    EP_PRESETS, NELEM(EP_PRESETS), -1, ep_on, ep_render, 0x574c,
    {P_E1,P_E2,P_LD_AMP,P_REV}
};
