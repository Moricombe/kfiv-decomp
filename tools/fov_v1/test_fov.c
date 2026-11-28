#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef float f32;
typedef uint16_t u16;
#define PAD_LEFT 128
#define PAD_RIGHT 32
typedef union { uint64_t raw; struct {uint64_t lo16:16,mid16:16,mid24:24,hi8:8;} f; } GsPackedWord;
typedef struct {unsigned char red,green,blue,alpha;} ColorBytes;
typedef struct {unsigned int X,Y,Z;} XYZ;
typedef struct {XYZ xyz0,xyz1; float second_s; unsigned char kind,handler_index,blend_mode,alpha; signed char slot;} SpritePacket;
static SpritePacket parts[35], *option_parts=parts, last[8];
static unsigned int option_part_count=35;
static f32 screen_part_alphas[256];
static ColorBytes menu_draw_color;
static int calls, sounds, entry[8], selection[8], opacity[8], text_calls, blend;
static GsPackedWord pen,size;
static ColorBytes ink;
static u16 text_glyphs[2][24];
static void MenuSprite_Draw(long owner,int id,int selected,int alpha){assert(calls<8);last[calls]=*(SpritePacket*)owner;entry[calls]=id;selection[calls]=selected;opacity[calls++]=alpha;}
static void Menu_SetBlendMode(int v){blend=v;}
static void MenuText_SetPen(GsPackedWord w){pen=w;}
static void MenuText_SetGlyphSize(GsPackedWord w){size=w;}
static void MenuText_SetColor(ColorBytes c){ink=c;}
static void MenuText_DrawLine(u16 *g,int n){int i;assert(text_calls<2);assert(size.f.lo16==160&&size.f.mid16==160);assert(pen.f.mid16==0x7900+159*16);assert(ink.alpha==64);for(i=0;i<n&&g[i]!=0xffff;++i)text_glyphs[text_calls][i]=g[i];assert(i<n);text_glyphs[text_calls++][i]=0xffff;}
static void Sound_PlayMenu(int s){assert(s==1);sounds++;}
#define KF4_FOV_HOST_TEST
#include "fov.c"
static void reset_calls(void){calls=text_calls=0;}
int main(void){
    int i,d,mode,projection,j;
    f32 a[16],b[16]; double angle,prev; SpritePacket original[35];
    const double pi=3.14159265358979323846;
    const u16 label[]={0x33,0x1c,0x18,0x1f,0x17,0x48,0x22,0x19,0x48,0x43,0x1c,0x18,0x2a,0xffff};
    assert(KF4Fov_Get()==64);
    for(projection=0;projection<2;projection++){
      prev=0;
      for(d=60;d<=90;d++){
        KF4Fov_Set(d);
        for(mode=0;mode<3;mode++){
          for(i=0;i<16;i++)a[i]=(f32)(i+1)*1.125f;
          a[0]=projection?512.0f*0.4f:512.0f; a[5]=projection?512.0f*0.5714286f:512.0f;
          memcpy(b,a,sizeof(a));KF4Fov_Apply(b,mode);
          if(d==64||mode==2)assert(!memcmp(a,b,sizeof(a)));
          else {for(i=0;i<16;i++)if(i!=0&&i!=5)assert(a[i]==b[i]);assert(fabs((double)b[0]/a[0]-(double)b[5]/a[5])<1e-6);}
          if(mode==0){angle=2*atan(320.0/(512.0*((double)b[0]/a[0])))*180/pi;assert(fabs(angle-d)<0.02);assert(angle>prev);prev=angle;}
        }
      }
    }
    KF4Fov_Set(-1); assert(KF4Fov_Get()==60); KF4Fov_Set(100);assert(KF4Fov_Get()==90);
    KF4Fov_Set(64);KF4Fov_UpdateOption(6,PAD_RIGHT,1);KF4Fov_UpdateOption(7,PAD_RIGHT,0);KF4Fov_UpdateOption(7,PAD_LEFT|PAD_RIGHT,1);assert(KF4Fov_Get()==64&&sounds==0);
    for(i=0;i<40;i++)KF4Fov_UpdateOption(7,PAD_RIGHT,1);
    assert(KF4Fov_Get()==90&&sounds==26);
    for(i=0;i<40;i++)KF4Fov_UpdateOption(7,PAD_LEFT,1);
    assert(KF4Fov_Get()==60&&sounds==56);
    for(i=0;i<35;i++){parts[i].xyz0.Y=0x7900+60*16;parts[i].xyz1.Y=parts[i].xyz0.Y+160;}
    parts[30].handler_index=4;parts[30].slot=0;parts[30].xyz0.Y=0x7900+59*16;parts[30].xyz1.Y=parts[30].xyz0.Y+160;
    parts[27].handler_index=22;parts[27].slot=1;parts[27].xyz0.X=0x6c00+362*16;parts[27].xyz1.X=parts[27].xyz0.X+128*16;parts[27].xyz0.Y=0x7900+89*16;parts[27].xyz1.Y=parts[27].xyz0.Y+160;
    memcpy(original,parts,sizeof(parts));
    for(i=0;i<35;i++){reset_calls();KF4Fov_DrawOptionPart(&parts[i],i,1022,3,17);assert(calls==1&&entry[0]==1022&&selection[0]==3&&opacity[0]==17);j=(i>=4&&i<=30)?80:0;assert(last[0].xyz0.Y+j==parts[i].xyz0.Y&&last[0].xyz1.Y+j==parts[i].xyz1.Y);}
    reset_calls();KF4Fov_DrawOption(7);assert(!calls&&!text_calls);
    screen_part_alphas[16]=64;
    for(d=60;d<=90;d++){
        KF4Fov_Set(d);reset_calls();KF4Fov_DrawOption(7);
        assert(calls==(d==60?1:2)&&entry[0]==1004&&selection[0]==7&&last[0].slot==7&&opacity[0]==64);
        assert(last[0].xyz0.Y==0x7900+159*16&&last[0].xyz1.Y==0x7900+169*16);
        if(d>60){i=((d-60)*127+15)/30;assert(entry[1]==1000&&last[1].xyz1.X-last[1].xyz0.X==(unsigned int)(i*16));assert(last[1].xyz0.Y==0x7900+159*16);assert(last[1].second_s==(f32)(i*2)/255.0f);}
        assert(text_calls==2&&!memcmp(text_glyphs[0],label,sizeof(label)));assert(text_glyphs[1][0]==d/10&&text_glyphs[1][1]==d%10);assert(blend==0);assert(!memcmp(parts,original,sizeof(parts)));
        reset_calls();KF4Fov_DrawOption(6);assert(calls==(d==60?0:1));
    }
    puts("FOV: 31 angles, normal/mirror/weapon + offscreen, exact vanilla, bounds, native sprite geometry and input OK");
    return 0;
}
