#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
typedef uint16_t u16;
#define PAD_SELECT 1
#define PAD_L3 2
#define PAD_R3 4
#define PAD_START 8
#define PAD_UP 16
#define PAD_RIGHT 32
#define PAD_DOWN 64
#define PAD_LEFT 128
#define PAD_L2 256
#define PAD_R2 512
#define PAD_L1 1024
#define PAD_R1 2048
#define PAD_TRIANGLE 4096
#define PAD_CIRCLE 8192
#define PAD_CROSS 16384
#define PAD_SQUARE 32768
#define PAD_MODE_ANALOG 1
#define SYSTEM_SCREEN_STATE_OPEN 1
static u16 attack_button,magic_button,step_left_button,action_button,shortcut_button,menu_button;
static int button_line,system_screen_state,menu_input_enabled;
static u16 menu_buttons;
static float screen_part_alphas[256];
typedef struct {u16 held,pressed;int type;} PadState;
typedef struct {u16 held,pressed;} PadReport;
static PadState pad_state;
static PadReport report;
static PadReport *Pad_GetReport(int p,int s){(void)p;(void)s;return &report;}
typedef union {int64_t raw;struct {uint64_t lo16:16,mid16:16,mid24:24,hi8:8;} f;} GsPackedWord;
typedef struct {unsigned char red,green,blue,alpha;char pad[4];} ColorBytes;
typedef struct {GsPackedWord first; char pad08[8]; GsPackedWord second; char pad18[8]; unsigned char red,green,blue,alpha; char pad24[60];} MenuCursorBar;
typedef struct {char pad[36]; float scale;} FlatRectDef;
static ColorBytes menu_draw_color;
static int lines, last_sound, red_lines, markers, warning_lines, sounds; static ColorBytes current_ink;
static void Menu_SetBlendMode(int m){(void)m;}
static void MenuText_SetPen(GsPackedWord p){assert(p.f.lo16>=0x6c00 && p.f.lo16<0x9400);assert(p.f.mid16>=0x7900 && p.f.mid16<0x8700);}
static void MenuText_SetColor(ColorBytes c){assert(c.alpha<=128);current_ink=c;}
static void MenuText_SetGlyphSize(GsPackedWord p){assert(p.f.lo16==0x140&&p.f.mid16==0xb0);}
static void MenuText_DrawLine(u16 *g,int limit){int i;for(i=0;i<=limit&&g[i]!=0xffff;i++)assert(g[i]>=0x800&&g[i]<=0x85e);assert(i<=limit);lines++;
    if(current_ink.red==255 && current_ink.green==80 && current_ink.blue==80) {
        red_lines++;
        if(i==1 && g[0]==0x801) markers++;
        if(i>10 && g[0]==0x824 && g[1]==0x855) warning_lines++;
    }
}
static void MenuDraw_Bar(MenuCursorBar *b){assert(b->second.f.lo16>b->first.f.lo16);assert(b->second.f.mid16>b->first.f.mid16);}
static void Sound_PlayMenu(int v){last_sound=v; sounds++;}
#define KF4_KEYCONFIG_HOST_TEST
#include "keyconfig.c"
static void set_defaults(void){int i;for(i=0;i<ACTION_COUNT;i++)*bindings[i]=defaults[i];}
static void frame(u16 b){menu_buttons=b;assert(KF4KeyConfig_Frame()==1);}
static void begin(void){system_screen_state=1;menu_input_enabled=1;screen_part_alphas[255]=128;KF4KeyConfig_Begin();}
int main(void){int row,i,j,dir;u16 before[ACTION_COUNT];
 set_defaults();begin();assert(!repaired&&valid(staged));
 for(row=0;row<ACTION_COUNT;row++) {
    set_defaults();begin();
    for(i=0;i<CHOICE_COUNT;i++) {
        for(dir=-1;dir<=1;dir+=2) {
            memcpy(before,staged,sizeof(before));cycle(row,dir);
            for(j=0;j<ACTION_COUNT;j++) if(j!=row) assert(staged[j]==before[j]);
            assert(staged[row]==choices[(choice_index(before[row])+dir+CHOICE_COUNT)%CHOICE_COUNT]);
            cycle(row,-dir);assert(memcmp(staged,before,sizeof(before))==0);
        }
        cycle(row,1);
    }
    assert(valid(staged));
 }
 set_defaults();begin();for(i=0;i<ACTION_COUNT;i++)before[i]=*bindings[i];
 frame(PAD_RIGHT);assert(staged[0]==PAD_R2&&staged[1]==PAD_R2);assert(!valid(staged));
 assert(conflict(0)&&conflict(1)&&!conflict(2));assert(markers==2&&red_lines>=7&&warning_lines==1);
 frame(PAD_CIRCLE);assert(system_screen_state==1&&menu_input_enabled&&last_sound==3);
 for(i=0;i<ACTION_COUNT;i++)assert(*bindings[i]==before[i]);
 frame(PAD_TRIANGLE);assert(system_screen_state==2&&last_sound==2);for(i=0;i<ACTION_COUNT;i++)assert(*bindings[i]==before[i]);
 begin();frame(PAD_RIGHT);frame(PAD_DOWN);frame(PAD_LEFT);assert(valid(staged));
 frame(PAD_CIRCLE);assert(attack_button==PAD_R2&&magic_button==PAD_R1);assert(system_screen_state==2&&!menu_input_enabled&&last_sound==2);
 begin();for(i=0;i<ACTION_COUNT;i++)frame(PAD_DOWN);assert(button_line==RESET_ROW);frame(PAD_CROSS);assert(valid(staged));for(i=0;i<ACTION_COUNT;i++)assert(staged[i]==defaults[i]);frame(PAD_CIRCLE);assert(attack_button==PAD_R1&&magic_button==PAD_R2);
 set_defaults();begin();staged[0]=staged[1]=staged[2]=PAD_R2;assert(conflict(0)&&conflict(1)&&conflict(2)&&!conflict(3));
 for(i=0;i<ACTION_COUNT;i++)for(j=0;j<ACTION_COUNT;j++)if(i!=j){set_defaults();*bindings[i]=*bindings[j];begin();assert(repaired&&valid(staged));}
 set_defaults();attack_button=PAD_START;begin();assert(repaired&&valid(staged));
 set_defaults();attack_button=PAD_R2;action_button=PAD_L2;pad_state.type=1;pad_state.held=PAD_R2|PAD_L2|PAD_UP;pad_state.pressed=PAD_R2|PAD_L2|PAD_UP;report.held=PAD_L2;report.pressed=0;KF4KeyConfig_ProtectPhysicalActions();assert(pad_state.held==(PAD_UP|PAD_L2));assert(pad_state.pressed==PAD_UP);
 /* Tabs use held shoulder input; no repeated sound on the current tab. */
 set_defaults();begin();assert(tab==TAB_BUTTONS);
 frame(PAD_DOWN);frame(PAD_R1);assert(tab==TAB_ANALOG&&button_line==0);
 i=sounds;frame(PAD_R1);assert(sounds==i);
 frame(PAD_RIGHT);assert(analog_staged[0]==225&&KF4Analog_GetSetting(0)==200);
 frame(PAD_DOWN);frame(PAD_LEFT);assert(analog_staged[1]==175);
 frame(PAD_L1);assert(tab==TAB_BUTTONS&&button_line==1);
 frame(PAD_R1);assert(button_line==1&&analog_staged[0]==225);
 frame(PAD_TRIANGLE);assert(KF4Analog_GetSetting(0)==200);
 begin();frame(PAD_R1);assert(analog_staged[0]==200);
 frame(PAD_RIGHT);frame(PAD_L1);frame(PAD_RIGHT); /* duplicate Attack/Magic */
 frame(PAD_R1);frame(PAD_CIRCLE);assert(last_sound==3&&system_screen_state==1);
 assert(KF4Analog_GetSetting(0)==200);
 frame(PAD_L1);frame(PAD_LEFT);frame(PAD_R1);frame(PAD_CIRCLE);
 assert(KF4Analog_GetSetting(0)==225&&system_screen_state==2);
 begin();frame(PAD_R1);assert(analog_staged[0]==225);
 frame(PAD_UP);assert(button_line==ANALOG_RESET_ROW);frame(PAD_CROSS);
 assert(analog_staged[0]==200&&KF4Analog_GetSetting(0)==225);
 frame(PAD_CIRCLE);assert(KF4Analog_GetSetting(0)==200);
 begin();frame(PAD_RIGHT);frame(PAD_R1);frame(PAD_UP);frame(PAD_CROSS);
 assert(conflict(0)&&conflict(1));frame(PAD_TRIANGLE);
 {char buf[8];begin();analog_value(0,buf);assert(!strcmp(buf,"x2.00"));
 analog_value(2,buf);assert(!strcmp(buf,"15%"));analog_value(4,buf);assert(!strcmp(buf,"1.35"));
 analog_value(5,buf);assert(!strcmp(buf,"Off"));}
 assert(lines>0);puts("Analog Settings UI: v3 regressions + tabs, cross-tab conflict rejection, independent staging/reset, apply/cancel, formatting OK");return 0;}
