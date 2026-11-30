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
static SpritePacket *option_parts,*system_parts;
static unsigned int option_part_count,system_part_count;
static float pulse_sprite_alpha=128.0f;
static signed char pulse_sprite_falling;
static int native_draws,system_labels,fill_draws,marks,pulse_draws,header_draws;
static SpritePacket last_native;
static void MenuSprite_Draw(long owner,int entry,int param,int alpha) {
    const SpritePacket *p=(const SpritePacket *)owner;
    (void)entry;(void)param;assert(alpha>=0&&alpha<=128);last_native=*p;native_draws++;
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
 /* Geometry derived from reference screenshots, not actual retail files.
    A flipped bottom frame must survive; header/footer must not become decor. */
 {SpritePacket parts[9],original[9]; memset(parts,0,sizeof(parts));
#define GEOM(p,x,y,w,h) do {(p).xyz0.X=0x6c00+(x)*16;(p).xyz0.Y=0x7900+(y)*16;(p).xyz1.X=0x6c00+((x)+(w))*16;(p).xyz1.Y=0x7900+((y)+(h))*16;(p).alpha=128;}while(0)
  GEOM(parts[0],22,28,596,162);
  GEOM(parts[1],50,181,540,-9); parts[1].handler_index=30;
  GEOM(parts[2],60,7,192,18);parts[2].second_s=1.0f;
  GEOM(parts[3],60,60,24,10);parts[3].handler_index=2;
  GEOM(parts[4],362,90,127,10);parts[4].handler_index=22;parts[4].slot=1;
  GEOM(parts[5],109,202,22,10);
  GEOM(parts[6],240,202,20,10);
  GEOM(parts[7],90,60,125,12);parts[7].kind=1;
  GEOM(parts[8],50,0,540,224);
  assert(decoration(&parts[0])&&decoration(&parts[1]));for(i=2;i<9;i++)assert(!decoration(&parts[i]));
  option_parts=parts;option_part_count=9;memcpy(original,parts,sizeof(parts));
  assert(volume_template()==&parts[4]);assert(header_template()==&parts[2]);assert(cursor_template()==&parts[3]);
  assert(footer_icon(parts,9,120)==&parts[5]&&footer_icon(parts,9,250)==&parts[6]);
  native_draws=fill_draws=marks=header_draws=0;begin();frame(PAD_R1);
  assert(fill_draws==5&&marks==5&&header_draws==1);assert(native_draws==12);assert(!memcmp(parts,original,sizeof(parts)));
  analog_staged[0]=50;native_draws=fill_draws=marks=0;slider_bar(0,ROW_Y,128,&parts[4]);assert(fill_draws==0&&marks==1);
  analog_staged[0]=500;slider_bar(0,ROW_Y,128,&parts[4]);assert(fill_draws==1&&last_native.xyz1.X-last_native.xyz0.X==127*16);assert(last_native.second_s>0.99f);
  option_part_count=107;assert(!volume_template()&&!header_template()&&!cursor_template());option_parts=NULL;option_part_count=0;
  begin();frame(PAD_R1);assert(pulse_draws>0);}
 /* Replace baked texture row and word row, regardless of word index;
    other System options/status sprites must remain untouched. */
 {SpritePacket parts[5],original[5];memset(parts,0,sizeof(parts));
  GEOM(parts[0],52,96,172,16);parts[0].handler_index=1;parts[0].slot=2;parts[0].second_s=1.0f;
  GEOM(parts[1],82,98,112,12);parts[1].handler_index=0;parts[1].kind=1;parts[1].word_index=70;
  GEOM(parts[2],52,72,172,16);parts[2].handler_index=1;parts[2].slot=1;
  GEOM(parts[3],350,99,100,12);parts[3].kind=1;
  GEOM(parts[4],108,202,24,10);
  system_parts=parts;system_part_count=5;memcpy(original,parts,sizeof(parts));
  assert(controls_label(&parts[0])&&controls_label(&parts[1]));for(i=2;i<5;i++)assert(!controls_label(&parts[i]));
  system_labels=native_draws=0;
  for(i=0;i<5;i++)KF4Controls_DrawSystemPart(&parts[i],1001,2,100);
  assert(system_labels==1&&native_draws==5&&!memcmp(parts,original,sizeof(parts)));
  system_parts=NULL;system_part_count=0;}
 assert(lines>0);puts("Controls UI v2: logic, layout, flipped frame, footer, immutable sprites and System label OK");return 0;}
