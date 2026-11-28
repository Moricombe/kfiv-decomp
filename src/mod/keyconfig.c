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
#define ANALOG_COUNT 8
#define ANALOG_INVERT_ROW 5
#define ANALOG_RESET_ROW ANALOG_COUNT
#define TAB_BUTTONS 0
#define TAB_ANALOG 1

extern int KF4Analog_DefaultSetting(int row);
extern int KF4Analog_GetSetting(int row);
extern int KF4Analog_AdjustSetting(int row,int value,int direction);
extern void KF4Analog_SetSetting(int row,int value);

static const char *const analog_names[ANALOG_COUNT] = {
    "Camera X Speed", "Camera Y Speed", "Left Stick Deadzone",
    "Right Stick Deadzone", "Camera Response Curve", "Invert Y Axis",
    "Movement Acceleration", "Movement Deceleration"
};
static int analog_staged[ANALOG_COUNT];
static int tab, tab_rows[2];
/* UI coordinates are the stock 640 x 224 field, not emulator pixels. */
#define ROW_Y 57
#define ROW_STEP 15
#define ROW_X 116
#define VALUE_X 362
#define FOOT_Y 202
/* Two extra rows; retain the stock panel and Buttons layout. */
static int row_y(int row) {
    return tab==TAB_ANALOG ? 53+row*12 : ROW_Y+row*ROW_STEP;
}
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
    "Attack", "Magic", "Dash", "Interact", "Item use", "Inventory"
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
    tab=TAB_BUTTONS; tab_rows[0]=tab_rows[1]=0;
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
/* GS flat rectangle only for the new default-value marker. */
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
/* Exact retail USA part indices, checked against the original para files.
 * Never search by geometry and never invent missing artwork. */
static const SpritePacket *option_part(int index) {
    if(!option_parts || option_part_count!=35 || index<0 || index>=35) return NULL;
    return &option_parts[index];
}
static const SpritePacket *key_part(int index) {
    if(!keyconf_parts || keyconf_part_count!=53 || index<0 || index>=53) return NULL;
    return &keyconf_parts[index];
}
static void draw_part(const SpritePacket *p,int handler,int param,int alpha) {
    if(!p || p->kind!=0) return;
    Menu_SetBlendMode(p->blend_mode);
    MenuSprite_Draw(SPRITE_OWNER(p),1000+handler,param,scaled_alpha(p->alpha,alpha));
    Menu_SetBlendMode(0);
}
static void native_sprite(const SpritePacket *p,int alpha) { draw_part(p,0,0,alpha); }
static void place_sprite(const SpritePacket *p,int x,int y,int alpha) {
    SpritePacket copy;
    int dx,dy;
    if(!p) return;
    copy=*p;
    dx=0x6c00+x*16-p->xyz0.X; dy=0x7900+y*16-p->xyz0.Y;
    copy.xyz0.X+=dx; copy.xyz1.X+=dx; copy.xyz0.Y+=dy; copy.xyz1.Y+=dy;
    native_sprite(&copy,alpha);
}
static const SpritePacket *volume_template(void) {
    const SpritePacket *p=option_part(27);
    if(p && p->kind==0 && p->handler_index==22 && p->slot==1) return p;
    return NULL;
}
static void cursor(int y,int alpha) {
    const SpritePacket *p=option_part(30);
    SpritePacket copy;
    int dy;
    if(!p || p->kind!=0 || p->handler_index!=4 || p->slot!=0) return;
    copy=*p; dy=0x7900+(y+2)*16-p->xyz0.Y;
    copy.xyz0.Y+=dy; copy.xyz1.Y+=dy;
    /* Retail handler 4 moves the cursor 15 pixels left. Preserve negative UV. */
    draw_part(&copy,4,0,alpha);
}
static void panel(int alpha) {
    int i;
    native_sprite(option_part(0),alpha);
    for(i=31;i<=34;i++) native_sprite(option_part(i),alpha);
}
static void title(int alpha) {
    /* Same original texture as System slot 2. TMX replacement is external. */
    native_sprite(key_part(9),alpha);
}
static void footer(int alpha) {
    place_sprite(option_part(2),70,198,alpha);
    place_sprite(key_part(14),263,FOOT_Y,alpha);
    line(286,FOOT_Y,"Apply",alpha,0);
    place_sprite(key_part(16),359,FOOT_Y,alpha);
    line(385,FOOT_Y,"Cancel",alpha,0);
    place_sprite(key_part(15),465,FOOT_Y,alpha);
    line(491,FOOT_Y,"Reset",alpha,button_line==(tab==TAB_ANALOG ? ANALOG_RESET_ROW : RESET_ROW));
}
/* 0..127 follows MenuSprite_SizeToLevel exactly (one pixel per unit).
 * Normalise each setting across its own range, including nonzero minima. */
static int bar_level(int row,int value) {
    int lo,hi;
    if(row<0 || row>=ANALOG_COUNT || row==ANALOG_INVERT_ROW) return 0;
    lo=(row==2 || row==3)?0:50;
    hi=row<2?500:(row<4?30:(row==4?300:400));
    if(value<lo) value=lo;
    if(value>hi) value=hi;
    return ((value-lo)*127+(hi-lo)/2)/(hi-lo);
}
static void slider_bar(int row,int y,int alpha,const SpritePacket *source) {
    int level=bar_level(row,analog_staged[row]);
    int mark=bar_level(row,KF4Analog_DefaultSetting(row));
    SpritePacket copy;
    if(level>0) {
        if(source) {
            copy=*source;
            copy.xyz0.X=0x6c00+VALUE_X*16; copy.xyz1.X=copy.xyz0.X+level*16;
            copy.xyz0.Y=0x7900+(y+2)*16; copy.xyz1.Y=copy.xyz0.Y+10*16;
            copy.xyz0.Z=copy.xyz1.Z=0x493e5;
            copy.second_s=(f32)(level*2)/255.0f;
            native_sprite(&copy,alpha);
        }
    }
    /* At max, put the mark on the last visible pixel, not outside the track. */
    if(mark==127) mark=126;
    rect(VALUE_X+mark,y,1,12,alpha,0xe0,0xd9,0xb5,0x493e6);
}

/* Keep the original System sprite and PulseYellow handler completely intact.
 * The title replacement happens in menu.tmx, not in the renderer. */
void KF4Controls_DrawSystemPart(SpritePacket *p,int entry,int selected,int alpha) {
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
    cursor(row_y(button_line),alpha);
    if(tab==TAB_ANALOG) {
        volume=volume_template();
        for(i=0;i<ANALOG_COUNT;++i) {
            line(ROW_X,row_y(i),analog_names[i],alpha,0);
            if(i!=ANALOG_INVERT_ROW) slider_bar(i,row_y(i),alpha,volume);
            else line(VALUE_X,row_y(i),analog_staged[i]?"ON":"OFF",alpha,0);
        }
    } else for(i=0;i<ACTION_COUNT;++i) {
        duplicate=conflict(i);
        line(ROW_X,ROW_Y+i*ROW_STEP,action_names[i],alpha,duplicate?2:0);
        index=choice_index(staged[i]);
        if(duplicate) line(VALUE_X-20,ROW_Y+i*ROW_STEP,"!",alpha,2);
        line(VALUE_X,ROW_Y+i*ROW_STEP,index>=0?choice_names[index]:"Invalid",alpha,duplicate?2:0);
    }
    line(ROW_X,row_y(rows-1),"Restore defaults",alpha,0);
    if(!valid(staged)) line(ROW_X,164,"Duplicate buttons - resolve before apply",alpha,2);
    else if(repaired) line(ROW_X,164,"Old or invalid layout - defaults loaded",alpha,1);
    else if(tab==TAB_ANALOG) line(ROW_X,164,"Marker = default",alpha,0);
    else {
        int i;
        for(i=0;i<ACTION_COUNT;++i) if(staged[i]==PAD_L3) break;
        if(i<ACTION_COUNT) line(ROW_X,164,"L3 assigned - Run Mode disabled",alpha,2);
        else line(ROW_X,164,"L3: Run Mode   START: Pause",alpha,0);
    }
    footer(alpha);
    MenuText_SetColor(menu_draw_color);
    Menu_SetBlendMode(0);
    return 1;
}
