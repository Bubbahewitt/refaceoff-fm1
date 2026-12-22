/* SPDX-License-Identifier: GPL-3.0-only */
#if EP_ONLY
#include "reface_logo.h"
static void sloop_splash(void)
{
    const uint16_t red = RGB(255,80,54);
    cv_oy = 0;
    for (unsigned band=0; band<2; ++band) {
        cv_begin(240,120,C_BLACK);
        unsigned start = band*120*120;
        unsigned count = band ? 15*120 : 120*120;
        for (unsigned i=0;i<count;++i) {
            uint8_t pair=logo_data[start+i];
            cv_px[2*i]=swap16(logo_pal[pair>>4]);
            cv_px[2*i+1]=swap16(logo_pal[pair&15]);
        }
        if (band && peach_frames) {
            const char *line = peach_on ? "I can eat a peach for hours" : "Back to the original mix";
            const char *label = peach_on ? "PEACH ON" : "PEACH OFF";
            cv_rect(0,15,240,3,red);
            cv_text((240-text_w(&FONT_L,label))/2,33,&FONT_L,label,EP_GOLD);
            cv_text((240-text_w(&FONT_S,line))/2,79,&FONT_S,line,C_WHITE);
        } else if (band) {
            cv_rect(0,15,120,3,EP_MINT);
            cv_rect(120,15,120,3,red);
            int x=(240-text_w(&FONT_L,STATION_NAME))/2;
            x=cv_text(x,27,&FONT_L,"(Re)",EP_MINT);
            x=cv_text(x,27,&FONT_L,"FACE ",C_WHITE);
            cv_text(x,27,&FONT_L,"OFF",red);
            cv_text(12,65,&FONT_S,"CP YC DX",EP_MINT);
            cv_text(228-text_w(&FONT_S,"CS OM"),65,&FONT_S,"CS OM",red);
            cv_text((240-text_w(&FONT_S,STATION_VERSION))/2,65,&FONT_S,STATION_VERSION,C_GRAY);
            cv_text(8,94,&FONT_S,"BOB GENGHIS KHAN",C_GRAY);
            cv_text(232-text_w(&FONT_S,"FELUCCA") ,94,&FONT_S,"FELUCCA",C_GRAY);
        }
        cv_blit(0,120*band);
    }
}
#else
/* SLOOP boot splash: the logo (tools/gen_logo.py -> sloop_logo.h: 16 colours, RLE runs of
 * (run - 1) << 4 | colour), drawn into the canvas in bands of at most 120 rows. */
#include "sloop_logo.h"
static void sloop_logo_draw(uint32_t y0)
{
    uint32_t r0;
    for (r0 = 0; r0 < SLOOP_SPLASH_H; r0 += 120u) {
        uint32_t rows = SLOOP_SPLASH_H - r0 > 120u ? 120u : SLOOP_SPLASH_H - r0;
        uint32_t lo = r0 * SLOOP_SPLASH_W, hi = (r0 + rows) * SLOOP_SPLASH_W, pos = 0, i;
        cv_begin(SLOOP_SPLASH_W, rows, 0);
        for (i = 0; i < sizeof SLOOP_SPLASH_RLE && pos < hi; i++) {
            uint32_t run = (SLOOP_SPLASH_RLE[i] >> 4) + 1u, c = SLOOP_SPLASH_RLE[i] & 15u, p;
            if (c && pos + run > lo)
                for (p = pos < lo ? lo : pos; p < pos + run && p < hi; p++)
                    cv_px[p - lo] = swap16(SLOOP_SPLASH_PAL[c]);
            pos += run;
        }
        cv_blit((240u - SLOOP_SPLASH_W) / 2u, y0 + r0);
    }
}

/* the boot screen: the logo, the version, where it comes from */
static void sloop_splash(void)
{
    lcd_fill(0,0,240,6,0);
    sloop_logo_draw(6);
    cv_begin(240,44,0);
    const char *band="BOB GENGHIS KHAN";
    cv_rect(12,0,216,22,RGB(255,44,18));
    cv_text(120-text_w(&FONT_S,band)/2,3,&FONT_S,band,0);
    const char *ver=STATION_VERSION;
    cv_text(12,25,&FONT_S,ver,RGB(200,200,200));
    cv_text(228-text_w(&FONT_S,"CLIPPER / FELUCCA"),25,&FONT_S,"CLIPPER / FELUCCA",RGB(160,160,160));
    cv_blit(0,196);
}
#endif
