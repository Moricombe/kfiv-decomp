#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
typedef uint16_t u16;
typedef float f32;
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
typedef struct {uint16_t X,Y;uint32_t Z;} XYZ;
typedef struct {XYZ xyz0,xyz1;float first_s,second_s;unsigned char kind,handler_index,blend_mode,word_index,red,green,blue,alpha; signed char slot;} SpritePacket;
static SpritePacket *option_parts,*keyconf_parts;
static unsigned int option_part_count,keyconf_part_count;
static int native_draws,system_labels,fill_draws,marks,pulse_draws,header_draws,cursor_draws,last_handler,last_param;
static SpritePacket last_native;
static void MenuSprite_Draw(long owner,int entry,int param,int alpha) {
    const SpritePacket *p=(const SpritePacket *)owner;
    last_handler=entry;last_param=param;assert(alpha>=0&&alpha<=128);last_native=*p;native_draws++; if(entry==1004){assert(param==0);cursor_draws++;}
    if(p->handler_index==22 && p->slot==1) {assert(p->xyz1.X>p->xyz0.X);assert(p->xyz1.X-p->xyz0.X<=127*16);fill_draws++;}
}
static int lines, last_sound, red_lines, markers, warning_lines, sounds; static ColorBytes current_ink;
static void Menu_SetBlendMode(int m){(void)m;}
static GsPackedWord current_pen;
static void MenuText_SetPen(GsPackedWord p){current_pen=p;assert(p.f.lo16>=0x6c00 && p.f.lo16<0x9400);assert(p.f.mid16>=0x7900 && p.f.mid16<0x8700);}
static void MenuText_SetColor(ColorBytes c){assert(c.alpha<=128);current_ink=c;}
static void MenuText_SetGlyphSize(GsPackedWord p){assert(p.f.lo16>0&&p.f.lo16<=0x140&&p.f.mid16>0&&p.f.mid16<=32*16);}
static void MenuText_DrawLine(u16 *g,int limit){int i;for(i=0;i<=limit&&g[i]!=0xffff;i++)assert((g[i]>=0x800&&g[i]<=0x85e)||(g[i]>=0x14&&g[i]<=0x48));assert(i<=limit);lines++;
    if(limit==8 && g[0]==0x30 && g[7]==0x26) {system_labels++; if(current_pen.f.mid16<0x7b00)header_draws++;}
    if(current_ink.red==255 && current_ink.green==80 && current_ink.blue==80) {
        red_lines++;
        if(i==1 && g[0]==0x801) markers++;
        if(i>10 && g[0]==0x824 && g[1]==0x855) warning_lines++;
    }
}
static void MenuDraw_Bar(MenuCursorBar *b){assert(b->second.f.lo16>b->first.f.lo16);assert(b->second.f.mid16>b->first.f.mid16); if(b->first.f.mid24==0x493e6) marks++; if(b->first.f.mid24==0x493e2) {pulse_draws++;assert(b->alpha<=32);}}
static void Sound_PlayMenu(int v){last_sound=v; sounds++;}
#define KF4_KEYCONFIG_HOST_TEST
#include "keyconfig.c"
static void set_defaults(void){int i;for(i=0;i<ACTION_COUNT;i++)*bindings[i]=defaults[i];}
static void frame(u16 b){menu_buttons=b;assert(KF4KeyConfig_Frame()==1);}
static void begin(void){system_screen_state=1;menu_input_enabled=1;screen_part_alphas[255]=128;screen_part_alphas[253]=16;KF4KeyConfig_Begin();}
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
 /* Run Mode row has its own setting; apply, cancel, reset and geometry. */
 assert(ACTION_COUNT==7 && bindings[3]==&kf4_run_button && defaults[3]==PAD_L3);
 set_defaults();begin();for(i=0;i<3;i++)frame(PAD_DOWN);
 assert(button_line==3);frame(PAD_RIGHT);assert(staged[3]==PAD_R3);
 frame(PAD_TRIANGLE);assert(kf4_run_button==PAD_L3);
 begin();for(i=0;i<3;i++)frame(PAD_DOWN);frame(PAD_RIGHT);frame(PAD_CIRCLE);
 assert(kf4_run_button==PAD_R3);
 begin();frame(PAD_UP);assert(button_line==RESET_ROW && row_y(RESET_ROW)<164);
 frame(PAD_CROSS);frame(PAD_CIRCLE);assert(kf4_run_button==PAD_L3);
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
 /* Full slider range, monotonic endpoints and exact default markers. */
 {int lo[5]={50,50,0,0,50},hi[5]={500,500,30,30,300};
  for(row=0;row<5;row++) {assert(bar_level(row,lo[row])==0);assert(bar_level(row,hi[row])==127);
    for(i=lo[row];i<hi[row];i++) assert(bar_level(row,i)<=bar_level(row,i+1));
    assert(bar_level(row,lo[row]-1)==0&&bar_level(row,hi[row]+1)==127);}
  assert(bar_level(0,200)==42&&bar_level(2,15)==64&&bar_level(4,135)==43);}
 /* Two independent new sliders; same staged transaction and defaults. */
 assert(ANALOG_COUNT==8 && KF4Analog_GetSetting(6)==200 && KF4Analog_GetSetting(7)==200);
 for(row=6;row<8;row++) {
   assert(bar_level(row,50)==0 && bar_level(row,400)==127 && bar_level(row,200)==54);
   for(i=50;i<400;i++) assert(bar_level(row,i)<=bar_level(row,i+1));
 }
 begin();frame(PAD_R1);for(i=0;i<6;i++)frame(PAD_DOWN);
 assert(button_line==6);frame(PAD_RIGHT);assert(analog_staged[6]==225&&analog_staged[7]==200);
 frame(PAD_DOWN);frame(PAD_LEFT);assert(analog_staged[7]==175);
 frame(PAD_CIRCLE);assert(KF4Analog_GetSetting(6)==225&&KF4Analog_GetSetting(7)==175);
 begin();frame(PAD_R1);frame(PAD_UP);assert(button_line==8 && row_y(button_line)==149);
 frame(PAD_CROSS);assert(analog_staged[6]==200&&analog_staged[7]==200);
 frame(PAD_TRIANGLE);assert(KF4Analog_GetSetting(6)==225&&KF4Analog_GetSetting(7)==175);
 begin();frame(PAD_R1);frame(PAD_UP);frame(PAD_CROSS);frame(PAD_CIRCLE);
 assert(KF4Analog_GetSetting(6)==200&&KF4Analog_GetSetting(7)==200);
 /* Exact indices from retail para metadata. No substitute graphics. */
 {SpritePacket opt[35],key[53],o[35],k[53]; memset(opt,0,sizeof(opt));memset(key,0,sizeof(key));
#define GEOM(p,x,y,w,h) do {(p).xyz0.X=0x6c00+(x)*16;(p).xyz0.Y=0x7900+(y)*16;(p).xyz1.X=0x6c00+((x)+(w))*16;(p).xyz1.Y=0x7900+((y)+(h))*16;(p).alpha=128;}while(0)
  for(i=0;i<35;i++) GEOM(opt[i],40,40,24,10);
  for(i=0;i<53;i++) GEOM(key[i],40,40,20,10);
  GEOM(opt[27],362,89,128,10);opt[27].handler_index=22;opt[27].slot=1;
  GEOM(opt[30],75,59,24,10);opt[30].handler_index=4;opt[30].first_s=-0.244140625f;
  GEOM(key[9],40,2,224,32);key[9].blend_mode=1;
  option_parts=opt;option_part_count=35;keyconf_parts=key;keyconf_part_count=53;
  memcpy(o,opt,sizeof(opt));memcpy(k,key,sizeof(key));
  assert(volume_template()==&opt[27]);
  native_draws=cursor_draws=0;cursor(87,128);assert(native_draws==1&&cursor_draws==1&&last_native.first_s<0&&last_native.xyz0.Y==0x7900+89*16);
  native_draws=0;title(128);assert(native_draws==1&&last_native.xyz0.X==key[9].xyz0.X&&last_native.blend_mode==1);
  native_draws=0;panel(128);assert(native_draws==5);
  native_draws=0;footer(128);assert(native_draws==4);
  native_draws=0;KF4Controls_DrawSystemPart(&key[9],1,2,128);assert(native_draws==1&&last_handler==1&&last_param==2);
  begin();frame(PAD_R1);assert(fill_draws>0&&marks>0);
  assert(!memcmp(opt,o,sizeof(opt))&&!memcmp(key,k,sizeof(key)));
  option_part_count=0;keyconf_part_count=0;native_draws=0;cursor(57,128);title(128);panel(128);footer(128);assert(native_draws==0);
  option_parts=NULL;keyconf_parts=NULL;
 }
 assert(lines>0);puts("Controls UI v4: seven actions, mapping, analog tabs, exact sprite indices, stock System passthrough OK");return 0;}
