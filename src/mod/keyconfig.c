/* KFIV Enhanced: native Key Config screen, no runtime hooks.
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
/* Bounded ASCII, no sprintf or floating-point formatting. */
static void analog_value(int row,char *s) {
    int v=analog_staged[row];
    if(row==5) {
        if(v) { s[0]='O';s[1]='n';s[2]=0; }
        else { s[0]='O';s[1]='f';s[2]='f';s[3]=0; }
    } else if(row==2 || row==3) {
        if(v>=10) *s++=(char)('0'+v/10);
        *s++=(char)('0'+v%10); *s++='%'; *s=0;
    } else {
        if(row<2) *s++='x';
        *s++=(char)('0'+v/100); *s++='.';
        *s++=(char)('0'+v/10%10); *s++=(char)('0'+v%10); *s=0;
    }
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
static void rect(int x,int y,int w,int h,int alpha,int selected) {
    union { MenuCursorBar bar; FlatRectDef rect; } u;
    memset(&u,0,sizeof(u));
    u.bar.first.f.lo16=0x6c00+x*16; u.bar.first.f.mid16=0x7900+y*16; u.bar.first.f.mid24=0x493e0;
    u.bar.second.f.lo16=0x6c00+(x+w)*16; u.bar.second.f.mid16=0x7900+(y+h)*16; u.bar.second.f.mid24=0x493e0;
    u.bar.red=selected?0x48:0x10; u.bar.green=selected?0x40:0x18; u.bar.blue=selected?0x20:0x20;
    u.bar.alpha=alpha; u.rect.scale=1.0f;
    MenuDraw_Bar(&u.bar);
}

/* Return true to skip only the retail Key Config content. Its native fade
 * state machine still runs after this function, including both exit paths. */
int KF4KeyConfig_Frame(void) {
    GsPackedWord glyph_size;
    int i,alpha,index,duplicate,rows;
    char value[8];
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
    rect(80,16,480,190,alpha,0);
    line(100,24,"KEY CONFIG",alpha,1);
    line(250,24,"L1 Buttons",alpha,tab==TAB_BUTTONS);
    line(400,24,"R1 Analog",alpha,tab==TAB_ANALOG);
    if(tab==TAB_ANALOG) {
        for(i=0;i<ANALOG_COUNT;++i) {
            if(button_line==i) rect(94,44+i*15,452,14,alpha,1);
            line(104,45+i*15,analog_names[i],alpha,button_line==i);
            analog_value(i,value);
            line(370,45+i*15,value,alpha,button_line==i);
        }
    } else for(i=0;i<ACTION_COUNT;++i) {
        if(button_line==i) rect(94,44+i*15,452,14,alpha,1);
        duplicate=conflict(i);
        line(104,45+i*15,action_names[i],alpha,duplicate?2:button_line==i);
        index=choice_index(staged[i]);
        if(duplicate) line(350,45+i*15,"!",alpha,2);
        line(370,45+i*15,index>=0?choice_names[index]:"Invalid",alpha,duplicate?2:button_line==i);
    }
    if(button_line==rows-1) rect(94,134,452,14,alpha,1);
    line(104,135,"Restore defaults (Cross)",alpha,button_line==rows-1);
    line(104,153,"Left / Right: change   Up / Down: select",alpha,0);
    line(104,166,"Circle: apply   Triangle: cancel",alpha,0);
    if(tab==TAB_ANALOG) line(104,179,"Analog settings: session only",alpha,0);
    else line(104,179,"START: Pause   D-pad: reserved",alpha,0);
    if(!valid(staged)) line(104,192,"Duplicate buttons - resolve before apply",alpha,2);
    else if(repaired) line(104,192,"Old or invalid layout - defaults loaded",alpha,1);
    MenuText_SetColor(menu_draw_color);
    Menu_SetBlendMode(0);
    return 1;
}
