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
/* Same GS flat rectangle and yellow pulse as the native menu. */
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
static void cursor(int y,int alpha) {
    f32 v=screen_part_alphas[0xfd];
    if(system_screen_state==SYSTEM_SCREEN_STATE_OPEN) {
        if(!cursor_falling) { v+=16.0f/60.0f; if(v>32.0f) { v=32.0f; cursor_falling=1; } }
        else { v-=16.0f/60.0f; if(v<16.0f) { v=16.0f; cursor_falling=0; } }
        screen_part_alphas[0xfd]=v;
    }
    if(v<0.0f) v=0.0f;
    if(v>32.0f) v=32.0f;
    rect(94,y,452,14,scaled_alpha((int)v,alpha),0xff,0xff,0x78,0x493e2);
}

/* Only static textured parts of Settings, never its words, numbers,
 * option-dependent icons or cursor. Geometry filters are deliberately
 * conservative until the original part file can be inspected in-game. */
static int decoration(const SpritePacket *p) {
    int w,h;
    if(p->kind!=0 || p->handler_index!=0 || p->blend_mode>3) return 0;
    if(p->xyz0.X<0x6c00 || p->xyz1.X>0x9400 || p->xyz0.Y<0x7900 || p->xyz1.Y>0x8700) return 0;
    w=(int)p->xyz1.X-(int)p->xyz0.X;
    h=(int)p->xyz1.Y-(int)p->xyz0.Y;
    if(w<=0 || h<=0) return 0;
    return (w>=240*16 && h>=64*16) ||
           (w>=200*16 && h<=40*16) || (w<=48*16 && h>=100*16);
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
    MenuSprite_Draw((long)p,1000,0,scaled_alpha(p->alpha,alpha));
    Menu_SetBlendMode(0);
}
static void panel(int alpha) {
    int i,shade;
    unsigned int j;
    /* A reliable dark fallback, underneath the actual Settings textures. */
    rect(78,14,484,194,alpha,0x46,0x43,0x54,0x493e0);
    for(i=0;i<12;++i) {
        shade=12+(i<6?i:11-i)*3;
        rect(80,16+i*16,480,i==11?14:16,alpha,shade,shade+2,shade+9,0x493e1);
    }
    if(!option_parts || option_part_count>106) return;
    for(j=0;j<option_part_count;++j) {
        if(decoration(&option_parts[j])) native_sprite(&option_parts[j],alpha);
    }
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
    rect(369,y+1,129,10,alpha,0x66,0x64,0x70,0x493e3);
    rect(370,y+2,127,8,alpha,0x0c,0x0d,0x14,0x493e4);
    if(level>0) {
        if(source) {
            copy=*source;
            copy.xyz0.X=0x6c00+370*16; copy.xyz1.X=copy.xyz0.X+level*16;
            copy.xyz0.Y=0x7900+(y+2)*16; copy.xyz1.Y=copy.xyz0.Y+8*16;
            copy.xyz0.Z=copy.xyz1.Z=0x493e5;
            copy.second_s=(f32)(level*2)/255.0f;
            native_sprite(&copy,alpha);
        } else rect(370,y+2,level,8,alpha,0xa8,0x98,0x61,0x493e5);
    }
    /* At max, put the mark on the last visible pixel, not outside the track. */
    if(mark==127) mark=126;
    rect(370+mark,y,1,12,alpha,0xe0,0xd9,0xb5,0x493e6);
}

/* In-game System Config uses the native word sprites KEY / ASSIGN (word
 * indices 122/123). The title screen uses separate texture sprites and is
 * intentionally not changed here. Keep all nonmatching parts on stock draw. */
static int controls_label(const SpritePacket *p) {
    return p->kind==1 && p->handler_index==1 && p->slot==2 &&
           (p->word_index==122 || p->word_index==123);
}
void KF4Controls_DrawSystemPart(SpritePacket *p,int entry,int selected,int alpha) {
    /* Native full-width glyph codes: C O N T R O L S. */
    u16 glyphs[9]={0x30,0x3c,0x3b,0x41,0x3f,0x3c,0x39,0x40,0xffff};
    GsPackedWord pen,size;
    ColorBytes ink;
    unsigned int i;
    int x,y,end,h,w,n=0,seen=0;
    const SpritePacket *first=NULL,*q;
    if(!controls_label(p) || !system_parts || system_part_count>106) goto stock;
    x=p->xyz0.X; y=p->xyz0.Y; end=p->xyz1.X; h=(int)p->xyz1.Y-y;
    for(i=0;i<system_part_count;++i) {
        q=&system_parts[i];
        if(!controls_label(q)) continue;
        if(!first) first=q;
        if(q->xyz0.X<x) x=q->xyz0.X;
        if(q->xyz1.X>end) end=q->xyz1.X;
        if(q->xyz0.Y<y) y=q->xyz0.Y;
        if((int)q->xyz1.Y-(int)q->xyz0.Y>h) h=(int)q->xyz1.Y-(int)q->xyz0.Y;
        seen|=1<<(q->word_index-122); n++;
    }
    /* If the part file is not the expected two-word label, do not hide it. */
    if(n!=2 || seen!=3 || !first || end<=x || h<=0 || h>32*16 || end-x>320*16 ||
       x<0x6c00 || end>0x9400 || y<0x7900 || y+h>0x8700) goto stock;
    w=(end-x)/8;
    if(w>20*16) w=20*16;
    if(w<4*16) goto stock;
    if(p!=first) return;
    pen.raw=size.raw=0;
    pen.f.lo16=x; pen.f.mid16=y; pen.f.mid24=p->xyz0.Z & 0xffffff;
    size.f.lo16=w; size.f.mid16=h;
    memset(&ink,0,sizeof(ink));
    ink.red=p->red; ink.green=p->green; ink.blue=p->blue; ink.alpha=p->alpha;
    if(selected==2) {
        if(!pulse_sprite_falling) { pulse_sprite_alpha+=0.8f; if(pulse_sprite_alpha>128.0f) { pulse_sprite_alpha=128.0f; pulse_sprite_falling=1; } }
        else { pulse_sprite_alpha-=0.8f; if(pulse_sprite_alpha<80.0f) { pulse_sprite_alpha=80.0f; pulse_sprite_falling=0; } }
        ink.red=ink.green=0xff; ink.blue=0x78; ink.alpha=(int)pulse_sprite_alpha;
    }
    if(entry>=1000) ink.alpha=alpha<0?0:(alpha>128?128:alpha);
    MenuText_SetPen(pen); MenuText_SetGlyphSize(size); MenuText_SetColor(ink); MenuText_DrawLine(glyphs,8);
    size.raw=0; size.f.lo16=0x140; size.f.mid16=0xb0;
    MenuText_SetGlyphSize(size); MenuText_SetColor(menu_draw_color);
    return;
stock:
    MenuSprite_Draw((long)p,entry,selected,alpha);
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
    cursor(button_line==rows-1?134:44+button_line*15,alpha);
    line(100,24,"CONTROLS",alpha,1);
    line(250,24,"L1 Buttons",alpha,tab==TAB_BUTTONS);
    line(400,24,"R1 Analog",alpha,tab==TAB_ANALOG);
    if(tab==TAB_ANALOG) {
        volume=volume_template();
        for(i=0;i<ANALOG_COUNT;++i) {
            line(104,45+i*15,analog_names[i],alpha,button_line==i);
            if(i<5) slider_bar(i,45+i*15,alpha,volume);
            else line(370,45+i*15,analog_staged[i]?"ON":"OFF",alpha,button_line==i);
        }
    } else for(i=0;i<ACTION_COUNT;++i) {
        duplicate=conflict(i);
        line(104,45+i*15,action_names[i],alpha,duplicate?2:button_line==i);
        index=choice_index(staged[i]);
        if(duplicate) line(350,45+i*15,"!",alpha,2);
        line(370,45+i*15,index>=0?choice_names[index]:"Invalid",alpha,duplicate?2:button_line==i);
    }
    line(104,135,"Restore defaults (Cross)",alpha,button_line==rows-1);
    line(104,153,"Left / Right: change   Up / Down: select",alpha,0);
    line(104,166,"Circle: apply   Triangle: cancel",alpha,0);
    if(tab==TAB_ANALOG) line(104,179,"Analog: session only  | = default",alpha,0);
    else line(104,179,"START: Pause   D-pad: reserved",alpha,0);
    if(!valid(staged)) line(104,192,"Duplicate buttons - resolve before apply",alpha,2);
    else if(repaired) line(104,192,"Old or invalid layout - defaults loaded",alpha,1);
    MenuText_SetColor(menu_draw_color);
    Menu_SetBlendMode(0);
    return 1;
}
