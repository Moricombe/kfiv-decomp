/* KFIV Enhanced: native Controls screen, no runtime hooks.
 * Six actions use existing saved u16 fields. START and D-pad are reserved.
 * The stock menu owns screen transitions, DMA, font and framebuffer state.
 */
#ifndef KF4_KEYCONFIG_HOST_TEST
#include <string.h>
#include "common.h"
#include "input/pad.h"
#include "ui/menu_screens.h"
#include "ui/menu_draw.h"
#include "sound/sound_game.h"
#endif

#define ACTION_COUNT 6
#define CHOICE_COUNT 11
#define RESET_ROW ACTION_COUNT
#define ROW_COUNT (ACTION_COUNT + 1)
#define ANALOG_COUNT 6
#define ANALOG_RESET_ROW ANALOG_COUNT
#define TAB_BUTTONS 0
#define TAB_ANALOG 1

extern int KF4Analog_DefaultSetting(int row);
extern int KF4Analog_GetSetting(int row);
extern int KF4Analog_AdjustSetting(int row,int value,int direction);
extern void KF4Analog_SetSetting(int row,int value);

static const char *const analog_names[ANALOG_COUNT] = {
    "Camera X Speed", "Camera Y Speed", "Left Stick Deadzone",
    "Right Stick Deadzone", "Camera Response Curve", "Invert Y Axis"
};
static int analog_staged[ANALOG_COUNT];
static int tab, tab_rows[2];
static int cursor_falling;
/* UI coordinates are the stock 640 x 224 field, not emulator pixels. */
#define ROW_Y 57
#define ROW_STEP 15
#define ROW_X 116
#define VALUE_X 362
#define FOOT_Y 202
#define COUNT_LIMIT 106
#ifdef KF4_KEYCONFIG_HOST_TEST
#define SPRITE_OWNER(p) ((long)(p))
#else
#define SPRITE_OWNER(p) ((int)(p))
#endif

static void reset_analog(void) {
    int i;
    for(i=0;i<ANALOG_COUNT;++i) analog_staged[i]=KF4Analog_DefaultSetting(i);
}
static void select_tab(int next) {
    tab_rows[tab]=button_line;
    tab=next;
    button_line=tab_rows[tab];
    Sound_PlayMenu(1);
}
static u16 *const bindings[ACTION_COUNT] = {
    &attack_button, &magic_button, &step_left_button,
    &action_button, &shortcut_button, &menu_button
};
static const u16 defaults[ACTION_COUNT] = {
    PAD_R1, PAD_R2, PAD_L1, PAD_CROSS, PAD_SQUARE, PAD_CIRCLE
};
static const u16 choices[CHOICE_COUNT] = {
    PAD_L1, PAD_L2, PAD_R1, PAD_R2, PAD_CROSS, PAD_SQUARE,
    PAD_TRIANGLE, PAD_CIRCLE, PAD_SELECT, PAD_L3, PAD_R3
};
static const char *const choice_names[CHOICE_COUNT] = {
    "L1", "L2", "R1", "R2", "Cross", "Square", "Triangle", "Circle", "Select", "L3", "R3"
};
static const char *const action_names[ACTION_COUNT] = {
    "Attack", "Magic", "Run", "Interact", "Item use", "Inventory"
};
static u16 staged[ACTION_COUNT];
static int repaired;

static int choice_index(u16 mask) {
    int i;
    for (i=0; i<CHOICE_COUNT; ++i) if (choices[i]==mask) return i;
    return -1;
}
/* Conflicts are staged only: never alter any other row to resolve one. */
static int conflict(int row) {
    int i;
    for(i=0;i<ACTION_COUNT;++i)
        if(i!=row && staged[i]==staged[row]) return 1;
    return 0;
}
static int valid(const u16 *p) {
    int i,j;
    for(i=0;i<ACTION_COUNT;++i) {
        if(choice_index(p[i])<0) return 0;
        for(j=0;j<i;++j) if(p[j]==p[i]) return 0;
    }
    return 1;
}
static void reset_staged(void) {
    int i;
    for(i=0;i<ACTION_COUNT;++i) staged[i]=defaults[i];
}
static void cycle(int row,int direction) {
    int index;
    if(row<0 || row>=ACTION_COUNT) return;
    index=choice_index(staged[row]);
    if(index<0) return;
    index=(index+direction+CHOICE_COUNT)%CHOICE_COUNT;
    staged[row]=choices[index];
}
void KF4KeyConfig_Begin(void) {
    int i;
    for(i=0;i<ACTION_COUNT;++i) staged[i]=*bindings[i];
    repaired=!valid(staged);
    if(repaired) reset_staged();
    for(i=0;i<ANALOG_COUNT;++i) analog_staged[i]=KF4Analog_GetSetting(i);
    tab=TAB_BUTTONS; tab_rows[0]=tab_rows[1]=0; cursor_falling=0;
    button_line=0;
}

/* Keep the global consumers of attack/action (effect 80, dialog, gold etc.)
 * from interpreting a synthetic right-stick shoulder as a physical action.
 * Do not change left-stick navigation, pad_states[] or menu_buttons. */
void KF4KeyConfig_ProtectPhysicalActions(void) {
    PadReport *p;
    u16 mask;
    if(pad_state.type!=PAD_MODE_ANALOG) return;
    mask=(attack_button | action_button) & (PAD_L2 | PAD_R2);
    if(!mask) return;
    p=Pad_GetReport(0,0);
    pad_state.held=(pad_state.held & (u16)~mask) | (p->held & mask);
    pad_state.pressed=(pad_state.pressed & (u16)~mask) | (p->pressed & mask);
}

static void commit_staged(void) {
    int i;
    if(!valid(staged)) return;
    for(i=0;i<ACTION_COUNT;++i) *bindings[i]=staged[i];
    for(i=0;i<ANALOG_COUNT;++i) KF4Analog_SetSetting(i,analog_staged[i]);
}

/* Native menu font: half-width glyph code = 0x800 + ASCII - 0x20.
 * Bounded one-line packets, no printf or message command parsing. */
static void line(int x,int y,const char *str,int alpha,int selected) {
    GsPackedWord pen;
    ColorBytes ink;
    u16 glyphs[49];
    int i;
    for(i=0;i<48 && str[i];++i) {
        unsigned char c=(unsigned char)str[i];
        glyphs[i]=(u16)(0x800 + ((c>=32 && c<=126)?c:32)-32);
    }
    glyphs[i]=0xffff;
    pen.raw=0;
    pen.f.lo16=0x6c00+x*16; pen.f.mid16=0x7900+y*16; pen.f.mid24=0x0a8750;
    memset(&ink,0,sizeof(ink));
    ink.red=selected?0xff:0xc0;
    ink.green=selected==2?0x50:(selected?0xe0:0xc0);
    ink.blue=selected==2?0x50:(selected?0x80:0xc0);
    ink.alpha=alpha;
    MenuText_SetPen(pen); MenuText_SetColor(ink); MenuText_DrawLine(glyphs,48);
}
/* GS flat rectangle for unobtrusive tracks, fallback glyphs and markers. */
static void rect(int x,int y,int w,int h,int alpha,int r,int g,int b,int depth) {
    union { MenuCursorBar bar; FlatRectDef rect; } u;
    if(w<=0 || h<=0 || alpha<=0) return;
    memset(&u,0,sizeof(u));
    u.bar.first.f.lo16=0x6c00+x*16; u.bar.first.f.mid16=0x7900+y*16; u.bar.first.f.mid24=depth;
    u.bar.second.f.lo16=0x6c00+(x+w)*16; u.bar.second.f.mid16=0x7900+(y+h)*16; u.bar.second.f.mid24=depth;
    u.bar.red=r; u.bar.green=g; u.bar.blue=b;
    u.bar.alpha=alpha; u.rect.scale=1.0f;
    MenuDraw_Bar(&u.bar);
}
static int scaled_alpha(int base,int alpha) {
    int a=(base*alpha+64)/128;
    return a>128?128:a;
}
/* Geometry checks use signed, normalised bounds: some native lightning
 * pieces have reversed corners. Never change the loaded resource. */
static int min_i(int a,int b) { return a<b?a:b; }
static int max_i(int a,int b) { return a>b?a:b; }
static int sx0(const SpritePacket *p) { return (min_i(p->xyz0.X,p->xyz1.X)-0x6c00)/16; }
static int sx1(const SpritePacket *p) { return (max_i(p->xyz0.X,p->xyz1.X)-0x6c00)/16; }
static int sy0(const SpritePacket *p) { return (min_i(p->xyz0.Y,p->xyz1.Y)-0x7900)/16; }
static int sy1(const SpritePacket *p) { return (max_i(p->xyz0.Y,p->xyz1.Y)-0x7900)/16; }
static int sw(const SpritePacket *p) { return sx1(p)-sx0(p); }
static int sh(const SpritePacket *p) { return sy1(p)-sy0(p); }
static int static_sprite(const SpritePacket *p) {
    return p->kind==0 && (p->handler_index==0 || p->handler_index==30) && p->blend_mode<=3;
}
static int decoration(const SpritePacket *p) {
    int w=sw(p),h=sh(p);
    if(p->kind!=0 || p->blend_mode>3 || w<=0 || h<=0) return 0;
    /* Native Settings title is above this band; footer is below it. */
    if(sx0(p)<-24 || sx1(p)>664 || sy0(p)<26 || sy1(p)>194) return 0;
    return (w>=240 && h>=64) || (w>=200 && h<=40) || (w<=48 && h>=100);
}
static const SpritePacket *cursor_template(void) {
    unsigned int i;
    if(!option_parts || option_part_count>COUNT_LIMIT) return NULL;
    for(i=0;i<option_part_count;i++) {
        const SpritePacket *p=&option_parts[i];
        if(p->kind==0 && p->alpha>0 && p->blend_mode<=3 && sx0(p)>=40 && sx1(p)<=100 &&
           sy0(p)>=49 && sy1(p)<=81 && sw(p)>=8 && sw(p)<=36 && sh(p)>=5 && sh(p)<=18 &&
           (p->handler_index==2 || p->handler_index==3 || p->handler_index==33 || p->handler_index==28 || p->handler_index==29 || p->handler_index==0)) return p;
    }
    return NULL;
}
static const SpritePacket *volume_template(void) {
    unsigned int i;
    if(!option_parts || option_part_count>106) return NULL;
    for(i=0;i<option_part_count;++i) {
        const SpritePacket *p=&option_parts[i];
        if(p->kind==0 && p->handler_index==22 && p->slot==1 && p->blend_mode<=3 &&
           p->xyz1.Y>p->xyz0.Y && p->xyz1.Y-p->xyz0.Y<=24*16) return p;
    }
    return NULL;
}
static void native_sprite(const SpritePacket *p,int alpha) {
    Menu_SetBlendMode(p->blend_mode);
    /* The handler 0 keeps the copy as-is. MenuSprite_Draw then sets alpha. */
    MenuSprite_Draw(SPRITE_OWNER(p),1000,0,scaled_alpha(p->alpha,alpha));
    Menu_SetBlendMode(0);
}
static void place_sprite(const SpritePacket *p,int x,int y,int w,int h,int alpha) {
    SpritePacket copy=*p;
    copy.xyz0.X=0x6c00+(p->xyz0.X<=p->xyz1.X?x:x+w)*16;
    copy.xyz1.X=0x6c00+(p->xyz0.X<=p->xyz1.X?x+w:x)*16;
    copy.xyz0.Y=0x7900+(p->xyz0.Y<=p->xyz1.Y?y:y+h)*16;
    copy.xyz1.Y=0x7900+(p->xyz0.Y<=p->xyz1.Y?y+h:y)*16;
    native_sprite(&copy,alpha);
}
static void cursor(int y,int alpha) {
    const SpritePacket *p=cursor_template();
    if(p) place_sprite(p,72-sw(p)/2,y+1,sw(p),sh(p),alpha);
    else {
        int a=scaled_alpha((int)screen_part_alphas[0xfd],alpha);
        if(system_screen_state==SYSTEM_SCREEN_STATE_OPEN) {
            f32 v=screen_part_alphas[0xfd];
            if(!cursor_falling) { v+=0.8f; if(v>32.0f) {v=32.0f; cursor_falling=1;} }
            else {v-=0.8f; if(v<16.0f) {v=16.0f; cursor_falling=0;} }
            screen_part_alphas[0xfd]=v;
        }
        rect(66,y+4,12,6,a,255,190,70,0x493e2);
    }
}
static void panel(int alpha) {
    unsigned int i;
    int found=0;
    if(option_parts && option_part_count<=COUNT_LIMIT) {
        for(i=0;i<option_part_count;i++) if(decoration(&option_parts[i])) {
            native_sprite(&option_parts[i],alpha); found=1;
        }
    }
    /* No opaque debug rectangle over the game image. Fallback only if
     * no native panel parts exist at all. */
    if(!found) rect(52,42,536,136,scaled_alpha(92,alpha),0,0,0,0x493e0);
}
/* Match the retail full-width Latin glyph table (not ASCII half-width). */
static void native_text(int x,int y,int w,int h,int depth,const char *str,int alpha,int selected) {
    u16 glyphs[49]; GsPackedWord pen,size; ColorBytes ink; int i,c;
    for(i=0;i<48 && str[i];i++) {
        c=(unsigned char)str[i];
        glyphs[i]=(c>='A' && c<='Z')?0x2e + c-'A':(c>='a' && c<='z')?0x14+c-'a':0x48;
    }
    glyphs[i]=0xffff;
    pen.raw=size.raw=0; pen.f.lo16=0x6c00+x*16; pen.f.mid16=0x7900+y*16; pen.f.mid24=depth;
    size.f.lo16=w; size.f.mid16=h*16;
    memset(&ink,0,sizeof(ink)); ink.red=selected?255:192; ink.green=selected?224:192; ink.blue=selected?128:192; ink.alpha=alpha;
    MenuText_SetGlyphSize(size); MenuText_SetPen(pen); MenuText_SetColor(ink); MenuText_DrawLine(glyphs,i);
    size.raw=0; size.f.lo16=0x140; size.f.mid16=0xb0; MenuText_SetGlyphSize(size);
    MenuText_SetColor(menu_draw_color);
}
/* Reconstruct glow separately; never submit the complete stock header. */
static const SpritePacket *header_template(void) {
    unsigned int i; const SpritePacket *best=NULL;
    if(!option_parts || option_part_count>COUNT_LIMIT) return NULL;
    for(i=0;i<option_part_count;i++) {
        const SpritePacket *p=&option_parts[i];
        if(static_sprite(p) && sy0(p)>=0 && sy1(p)<=31 && sx0(p)>=20 && sx1(p)<=300 && sw(p)>=150 && sh(p)>=5 && sh(p)<=28 &&
           (!best || sw(p)>sw(best))) best=p;
    }
    return best;
}
static void glow(const SpritePacket *source,int x,int y,int w,int h,int alpha,int selected,int depth) {
    int i;
    if(source && sw(source)>=150) {
        SpritePacket copy=*source;
        f32 first,edge;
#ifdef KF4_KEYCONFIG_HOST_TEST
        first=copy.first_s;
#else
        memcpy(&first,(char *)&copy+8,sizeof(first));
#endif
        /* The leftmost 1/8 of a wide stock title contains the glow tail,
         * outside the centred word. Stretch and mirror it, never draw the word. */
        edge=first+(copy.second_s-first)*0.125f;
        if(edge!=first) {
            copy.second_s=edge;
            copy.xyz0.Z=copy.xyz1.Z=depth;
            if(selected) {copy.red=0xa0;copy.green=0xe0;copy.blue=0x80;}
            place_sprite(&copy,x,y,w/2,h,alpha);
            copy.second_s=first;
#ifdef KF4_KEYCONFIG_HOST_TEST
            copy.first_s=edge;
#else
            memcpy((char *)&copy+8,&edge,sizeof(edge));
#endif
            place_sprite(&copy,x+w/2,y,w-w/2,h,alpha);
            return;
        }
    }
    /* A separate glow, independent of a possibly baked-in word texture.
     * Low-alpha overlapping bands keep the backdrop visible. */
    for(i=0;i<5;i++) {
        int dx=i*w/12,dy=i*h/12;
        rect(x+dx,y+dy,w-2*dx,h-2*dy,scaled_alpha(7+i*3,alpha),
             selected?100:82,selected?150:132,selected?80:202,depth);
    }
}
static void title(int alpha) {
    glow(header_template(),65,10,180,15,alpha,0,0x493e0);
    native_text(108,10,176,15,0x0a8750,"Controls",alpha,0);
}
/* Identify footer artwork by the stock Settings/System geometry. Use the
 * known icon positions, not a guessed word index. */
static const SpritePacket *footer_icon(const SpritePacket *parts,unsigned int count,int cx) {
    unsigned int i; const SpritePacket *best=NULL; int best_dist=999;
    if(!parts || count>COUNT_LIMIT) return NULL;
    for(i=0;i<count;i++) {
        const SpritePacket *p=&parts[i]; int dist;
        if(!static_sprite(p) || sy0(p)<192 || sy1(p)>224 || sh(p)<5 || sh(p)>19 || sw(p)<7 || sw(p)>36) continue;
        dist=(sx0(p)+sx1(p))/2-cx; if(dist<0) dist=-dist;
        if(dist<best_dist && dist<=16) {best=p; best_dist=dist;}
    }
    return best;
}
static void hint_icon(const SpritePacket *p,int x,int y,int type,int alpha) {
    int i;
    if(p) {
        int w=min_i(sw(p),24);
        int h=max_i(1,sh(p)*w/sw(p));
        place_sprite(p,x,y,w,h,alpha); return;
    }
    /* Small primitive pictograms, only if an original icon is unavailable.
     * Triangle is deliberately drawn instead of guessing a texture slot. */
    if(type==3) {
        for(i=0;i<9;i++) {
            rect(x+9-i,y+i,2,1,alpha,110,205,150,0x0a874f);
            rect(x+9+i,y+i,2,1,alpha,110,205,150,0x0a874f);
        }
        rect(x,y+9,20,1,alpha,110,205,150,0x0a874f);
    } else if(type==2) {
        for(i=0;i<9;i++) {
            rect(x+4+i,y+i,2,1,alpha,140,180,220,0x0a874f);
            rect(x+12-i,y+i,2,1,alpha,140,180,220,0x0a874f);
        }
    } else if(type==1) {
        rect(x+4,y,10,2,alpha,220,132,120,0x0a874f);
        rect(x+4,y+8,10,2,alpha,220,132,120,0x0a874f);
        rect(x+2,y+2,2,6,alpha,220,132,120,0x0a874f);
        rect(x+14,y+2,2,6,alpha,220,132,120,0x0a874f);
    } else {
        rect(x+2,y+4,16,2,alpha,192,192,192,0x0a874f);
        rect(x+9,y,2,10,alpha,192,192,192,0x0a874f);
    }
}
static void footer(int alpha) {
    hint_icon(footer_icon(option_parts,option_part_count,120),70,FOOT_Y,0,alpha);
    line(98,FOOT_Y,"Select/Adjust",alpha,0);
    hint_icon(footer_icon(option_parts,option_part_count,250),263,FOOT_Y,1,alpha);
    line(286,FOOT_Y,"Apply",alpha,0);
    hint_icon(NULL,359,FOOT_Y,3,alpha);
    line(385,FOOT_Y,"Cancel",alpha,0);
    hint_icon(footer_icon(system_parts,system_part_count,120),465,FOOT_Y,2,alpha);
    line(491,FOOT_Y,"Reset",alpha,button_line==6);
}
/* 0..127 follows MenuSprite_SizeToLevel exactly (one pixel per unit).
 * Normalise each setting across its own range, including nonzero minima. */
static int bar_level(int row,int value) {
    int lo,hi;
    if(row<0 || row>=5) return 0;
    lo=(row==2 || row==3)?0:50;
    hi=row<2?500:(row<4?30:300);
    if(value<lo) value=lo;
    if(value>hi) value=hi;
    return ((value-lo)*127+(hi-lo)/2)/(hi-lo);
}
static void slider_bar(int row,int y,int alpha,const SpritePacket *source) {
    int level=bar_level(row,analog_staged[row]);
    int mark=bar_level(row,KF4Analog_DefaultSetting(row));
    SpritePacket copy;
    rect(VALUE_X,y+2,127,10,scaled_alpha(28,alpha),10,12,20,0x493e4);
    if(level>0) {
        if(source) {
            copy=*source;
            copy.xyz0.X=0x6c00+VALUE_X*16; copy.xyz1.X=copy.xyz0.X+level*16;
            copy.xyz0.Y=0x7900+(y+2)*16; copy.xyz1.Y=copy.xyz0.Y+10*16;
            copy.xyz0.Z=copy.xyz1.Z=0x493e5;
            copy.second_s=(f32)(level*2)/255.0f;
            native_sprite(&copy,alpha);
        } else rect(VALUE_X,y+2,level,10,alpha,0xa8,0x98,0x61,0x493e5);
    }
    /* At max, put the mark on the last visible pixel, not outside the track. */
    if(mark==127) mark=126;
    rect(VALUE_X+mark,y,1,12,alpha,0xe0,0xd9,0xb5,0x493e6);
}

/* The in-game label is not the title-screen KEY/ASSIGN word pair.
 * Replace the left-column row (slot 2), allowing both baked texture and
 * word packets. Geometry prevents touching the right-side status panel. */
static int controls_label(const SpritePacket *p) {
    int cy=(sy0(p)+sy1(p))/2;
    if(p->kind>1 || sx0(p)<24 || sx1(p)>290 || sw(p)<=0 || sh(p)<=0 || sh(p)>30) return 0;
    if(cy<91 || cy>116) return 0;
    return p->handler_index==0 || (p->handler_index==1 && p->slot==2) ||
           (p->handler_index==31 && p->slot==2);
}
void KF4Controls_DrawSystemPart(SpritePacket *p,int entry,int selected,int alpha) {
    unsigned int i; const SpritePacket *first=NULL,*art=NULL; int left=640,right=0,y=224,bottom=0;
    if(!controls_label(p) || !system_parts || system_part_count>COUNT_LIMIT) goto stock;
    for(i=0;i<system_part_count;i++) {
        const SpritePacket *q=&system_parts[i];
        if(!controls_label(q)) continue;
        if(!first) first=q;
        if(q->kind==0 && sw(q)>=150 && (!art || sw(q)>sw(art))) art=q;
        left=min_i(left,sx0(q)); right=max_i(right,sx1(q)); y=min_i(y,sy0(q)); bottom=max_i(bottom,sy1(q));
    }
    if(!first || right-left<25 || bottom-y>34) goto stock;
    if(p!=first) return;
    if(entry<1000) alpha=p->alpha;
    if(alpha<0) alpha=0;
    if(alpha>128) alpha=128;
    if(entry<1000 && selected==2) {
        if(!pulse_sprite_falling) {pulse_sprite_alpha+=0.8f; if(pulse_sprite_alpha>128.0f){pulse_sprite_alpha=128.0f; pulse_sprite_falling=1;}}
        else {pulse_sprite_alpha-=0.8f; if(pulse_sprite_alpha<80.0f){pulse_sprite_alpha=80.0f; pulse_sprite_falling=0;}}
        alpha=(int)pulse_sprite_alpha;
    }
    Menu_SetBlendMode(0);
    glow(art,(left+right)/2-82,(y+bottom)/2-5,164,10,alpha,selected==2,(p->xyz0.Z & 0xffffff)>0?(p->xyz0.Z & 0xffffff)-1:0);
    native_text((left+right)/2-44,(y+bottom)/2-6,176,12,p->xyz0.Z & 0xffffff,"Controls",alpha,selected==2);
    return;
stock:
    MenuSprite_Draw(SPRITE_OWNER(p),entry,selected,alpha);
}
/* Return true to skip only the retail Key Config content. Its native fade
 * state machine still runs after this function, including both exit paths. */
int KF4KeyConfig_Frame(void) {
    GsPackedWord glyph_size;
    int i,alpha,index,duplicate,rows;
    const SpritePacket *volume;
    rows=(tab==TAB_ANALOG ? ANALOG_COUNT+1 : ROW_COUNT);
    if(system_screen_state==SYSTEM_SCREEN_STATE_OPEN && menu_input_enabled) {
        if(menu_buttons & PAD_CIRCLE) {
            if(valid(staged)) {
                commit_staged(); Sound_PlayMenu(2); menu_input_enabled=0; system_screen_state=2;
            } else {
                Sound_PlayMenu(3);
            }
        } else if(menu_buttons & PAD_TRIANGLE) {
            Sound_PlayMenu(2); menu_input_enabled=0; system_screen_state=2;
        } else if((menu_buttons & (PAD_L1|PAD_R1))==PAD_L1 && tab!=TAB_BUTTONS) {
            select_tab(TAB_BUTTONS);
        } else if((menu_buttons & (PAD_L1|PAD_R1))==PAD_R1 && tab!=TAB_ANALOG) {
            select_tab(TAB_ANALOG);
        } else if(menu_buttons & PAD_UP) {
            button_line=(button_line+rows-1)%rows; Sound_PlayMenu(1);
        } else if(menu_buttons & PAD_DOWN) {
            button_line=(button_line+1)%rows; Sound_PlayMenu(1);
        } else if((menu_buttons & (PAD_LEFT|PAD_RIGHT)) && button_line<rows-1) {
            int direction=(menu_buttons & PAD_LEFT)?-1:1;
            if(tab==TAB_ANALOG) {
                int next=KF4Analog_AdjustSetting(button_line,analog_staged[button_line],direction);
                if(next!=analog_staged[button_line]) {
                    analog_staged[button_line]=next; Sound_PlayMenu(1);
                }
            } else { cycle(button_line,direction); Sound_PlayMenu(1); }
        } else if((menu_buttons & PAD_CROSS) && button_line==rows-1) {
            if(tab==TAB_ANALOG) reset_analog();
            else { reset_staged(); repaired=0; }
            Sound_PlayMenu(0);
        }
    }
    alpha=(int)screen_part_alphas[0xff];
    if(alpha<0) alpha=0;
    if(alpha>128) alpha=128;
    if(alpha==0) return 1;
    Menu_SetBlendMode(0);
    glyph_size.raw=0; glyph_size.f.lo16=0x140; glyph_size.f.mid16=0xb0;
    MenuText_SetGlyphSize(glyph_size);
    panel(alpha);
    title(alpha);
    line(266,12,"L1 Buttons",alpha,tab==TAB_BUTTONS);
    line(422,12,"Analog R1",alpha,tab==TAB_ANALOG);
    cursor(ROW_Y+button_line*ROW_STEP,alpha);
    if(tab==TAB_ANALOG) {
        volume=volume_template();
        for(i=0;i<ANALOG_COUNT;++i) {
            line(ROW_X,ROW_Y+i*ROW_STEP,analog_names[i],alpha,0);
            if(i<5) slider_bar(i,ROW_Y+i*ROW_STEP,alpha,volume);
            else line(VALUE_X,ROW_Y+i*ROW_STEP,analog_staged[i]?"ON":"OFF",alpha,0);
        }
    } else for(i=0;i<ACTION_COUNT;++i) {
        duplicate=conflict(i);
        line(ROW_X,ROW_Y+i*ROW_STEP,action_names[i],alpha,duplicate?2:0);
        index=choice_index(staged[i]);
        if(duplicate) line(VALUE_X-20,ROW_Y+i*ROW_STEP,"!",alpha,2);
        line(VALUE_X,ROW_Y+i*ROW_STEP,index>=0?choice_names[index]:"Invalid",alpha,duplicate?2:0);
    }
    line(ROW_X,ROW_Y+6*ROW_STEP,"Restore defaults",alpha,0);
    if(!valid(staged)) line(ROW_X,164,"Duplicate buttons - resolve before apply",alpha,2);
    else if(repaired) line(ROW_X,164,"Old or invalid layout - defaults loaded",alpha,1);
    else if(tab==TAB_ANALOG) line(ROW_X,164,"Session only   Marker = default",alpha,0);
    else line(ROW_X,164,"START: Pause   D-pad: reserved",alpha,0);
    footer(alpha);
    MenuText_SetColor(menu_draw_color);
    Menu_SetBlendMode(0);
    return 1;
}
