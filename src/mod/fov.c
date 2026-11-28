/* KFIV Enhanced: horizontal FOV in Settings. No retail resource changes. */
#ifndef KF4_FOV_HOST_TEST
#include "common.h"
#include "input/pad.h"
#include "ui/menu_screens.h"
#include "ui/menu_draw.h"
#include "sound/sound_game.h"
#endif

#define FOV_MIN 60
#define FOV_MAX 90
#define FOV_DEFAULT 64
#define FOV_ROW 7
#define FOV_Y 159
#ifdef KF4_FOV_HOST_TEST
#define OWNER(p) ((long)(p))
#else
#define OWNER(p) ((int)(p))
#endif

static int fov_degrees = FOV_DEFAULT;
/* 320 / (512 * tan(degrees/2)), rounded to binary32 by EE GCC.
 * The 64-degree position is exactly retail (actual angle ~64.01 deg).
 * No double-precision operations or trig on EE. */
static const f32 fov_scale[31] = {
    1.0825317547f, /* 60 */
    1.0610394496f, /* 61 */
    1.0401746765f, /* 62 */
    1.0199073045f, /* 63 */
    1.0f, /* 64 */
    0.9810534857f, /* 65 */
    0.9624156024f, /* 66 */
    0.9442719960f, /* 67 */
    0.9266006053f, /* 68 */
    0.9093806429f, /* 69 */
    0.8925925042f, /* 70 */
    0.8762176840f, /* 71 */
    0.8602387003f, /* 72 */
    0.8446390237f, /* 73 */
    0.8294030135f, /* 74 */
    0.8145158580f, /* 75 */
    0.7999635201f, /* 76 */
    0.7857326868f, /* 77 */
    0.7718107228f, /* 78 */
    0.7581856276f, /* 79 */
    0.7448459954f, /* 80 */
    0.7317809788f, /* 81 */
    0.7189802545f, /* 82 */
    0.7064339915f, /* 83 */
    0.6941328218f, /* 84 */
    0.6820678132f, /* 85 */
    0.6702304438f, /* 86 */
    0.6586125783f, /* 87 */
    0.6472064461f, /* 88 */
    0.6360046206f, /* 89 */
    0.6250000000f, /* 90 */
};

int KF4Fov_Get(void) { return fov_degrees; }
void KF4Fov_Set(int degrees) {
    if (degrees < FOV_MIN) degrees = FOV_MIN;
    if (degrees > FOV_MAX) degrees = FOV_MAX;
    fov_degrees = degrees;
}

/* Called immediately after stock sceVu0ViewScreenMatrix, before the world
 * or mirror matrix multiplication. The view-space weapon pass is untouched.
 * Preserve the original matrix bit-for-bit at default; do not touch depth,
 * center, near/far, aspect or offscreen target scaling. */
void KF4Fov_Apply(f32 *matrix, int mode) {
    f32 scale;
    if (mode != 0 && mode != 1) return;
    if (fov_degrees == FOV_DEFAULT) return;
    scale = fov_scale[fov_degrees-FOV_MIN];
    matrix[0] *= scale;
    matrix[5] *= scale;
}

void KF4Fov_UpdateOption(int selected, int buttons, int enabled) {
    int before = fov_degrees;
    if (!enabled || selected != FOV_ROW) return;
    if ((buttons & (PAD_LEFT | PAD_RIGHT)) == PAD_LEFT) KF4Fov_Set(before-1);
    else if ((buttons & (PAD_LEFT | PAD_RIGHT)) == PAD_RIGHT) KF4Fov_Set(before+1);
    if (before != fov_degrees) Sound_PlayMenu(1);
}

/* Stock USA option_para.dat: rows are parts 4..30, at y=59..149.
 * Lift them 5 pixels so the new eighth row fits above bottom frame y=171.
 * Keep every original handler, selection, alpha, and texture; only use
 * a synchronous local copy. Background, title, lightning, footer unchanged. */
void KF4Fov_DrawOptionPart(SpritePacket *part,int index,int entry,int selected,int alpha) {
    SpritePacket copy;
    if (option_part_count == 35 && index >= 4 && index <= 30) {
        copy = *part;
        copy.xyz0.Y -= 5*16;
        copy.xyz1.Y -= 5*16;
        MenuSprite_Draw(OWNER(&copy),entry,selected,alpha);
    } else MenuSprite_Draw(OWNER(part),entry,selected,alpha);
}

/* Same glyph page, cell and horizontal UV inset as retail MenuDraw_Word.
 * Use its underlying native textured-quad renderer, without modifying the
 * retail word table or the global text pen. */
static void text(int x, int y, const char *s, int alpha) {
    TexturedRectDef rect;
    int i, code, column, row;
    const f32 cell = 5.0f / 128.0f;
    const f32 inset = (5.0f / 128.0f) / 4.0f;
    if (!menu_font_page_tex0[0]) return;
    rect.first.pos_y = 0x7900+y*16;
    rect.second.pos_y = rect.first.pos_y+160;
    rect.first.depth = rect.second.depth = 700000;
    rect.first.top_byte = rect.second.top_byte = 0;
    rect.red = rect.green = rect.blue = 128;
    rect.alpha = alpha;
    rect.scale = 1.0f;
    rect.tex0 = *menu_font_page_tex0[0];
    for (i=0; i<23 && s[i]; ++i) {
        int c=(unsigned char)s[i];
        if (c >= 'A' && c <= 'Z') code=0x2e + c-'A';
        else if (c >= 'a' && c <= 'z') code=0x14+c-'a';
        else if (c >= '0' && c <= '9') code=c-'0';
        else if (c == ' ') continue; /* keep the original 10px advance */
        else code=0x48;
        column=code%25;
        row=code/25;
        rect.first.pos_x=0x6c00+(x+i*10)*16;
        rect.second.pos_x=rect.first.pos_x+160;
        rect.first_s=(f32)column*cell+inset;
        rect.second_s=(f32)(column+1)*cell-inset;
        rect.first_t=(f32)row*cell;
        rect.second_t=(f32)(row+1)*cell;
        MenuDraw_Sprite((KindObject *)&rect);
    }
}

void KF4Fov_DrawOption(int selected) {
    SpritePacket copy;
    int alpha, level;
    char value[7];
    if (!option_parts || option_part_count != 35) return;
    if (option_parts[30].kind != 0 || option_parts[30].handler_index != 4 || option_parts[30].slot != 0 ||
        option_parts[27].kind != 0 || option_parts[27].handler_index != 22 || option_parts[27].slot != 1) return;
    alpha = (int)screen_part_alphas[16];
    if (alpha <= 0) return;
    if (alpha > 128) alpha=128;
    if (selected == FOV_ROW) {
        copy=option_parts[30];
        copy.slot=FOV_ROW;
        copy.xyz0.Y += (FOV_Y-59)*16;
        copy.xyz1.Y += (FOV_Y-59)*16;
        Menu_SetBlendMode(copy.blend_mode);
        MenuSprite_Draw(OWNER(&copy),1004,FOV_ROW,alpha);
    }
    /* Exact retail SE-volume texture and size-to-level formula; do not
     * write the sound volume byte or modify the stock sprite. */
    level=((fov_degrees-FOV_MIN)*127+15)/30;
    if (level > 0) {
        copy=option_parts[27];
        copy.xyz0.Y += (FOV_Y-89)*16;
        copy.xyz1.Y += (FOV_Y-89)*16;
        copy.xyz1.X=copy.xyz0.X+level*16;
        copy.second_s=(f32)(level*2)/255.0f;
        Menu_SetBlendMode(copy.blend_mode);
        MenuSprite_Draw(OWNER(&copy),1000,selected,alpha);
    }
    Menu_SetBlendMode(0);
    text(117,FOV_Y,"Field of View",alpha);
    value[0]='0'+fov_degrees/10; value[1]='0'+fov_degrees%10;
    value[2]=' '; value[3]='d'; value[4]='e'; value[5]='g'; value[6]=0;
    text(500,FOV_Y,value,alpha);
}

/* Keep the Settings render sequence in extension code so the retail
 * Menu_UpdateOptions function fits its original slot. */
void KF4Fov_DrawOptions(int selected) {
    unsigned int i;
    unsigned char kind;
    for (i = 0; i < option_part_count; ++i) {
        kind = option_parts[i].handler_index;
        Menu_SetBlendMode(option_parts[i].blend_mode);
        KF4Fov_DrawOptionPart(&option_parts[i], i, kind + 1000, selected, (int)screen_part_alphas[i]);
        Menu_SetBlendMode(0);
    }
    KF4Fov_DrawOption(selected);
}
