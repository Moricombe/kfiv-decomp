#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef float f32;
typedef uint16_t u16;
#define PAD_LEFT 128
#define PAD_RIGHT 32
typedef uint64_t u64;
typedef struct {unsigned int pos_x,pos_y,depth,top_byte;} Corner;
typedef struct {Corner first,second; float first_s,first_t,second_s,second_t; unsigned int red,green,blue,alpha; float scale; u64 tex0;} TexturedRectDef;
typedef TexturedRectDef KindObject;
static u64 font_tex0=0x123456789abcdef0ULL;
static u64 *menu_font_page_tex0[]={&font_tex0};
typedef struct {unsigned int X,Y,Z;} XYZ;
typedef struct {XYZ xyz0,xyz1; float second_s; unsigned char kind,handler_index,blend_mode,alpha; signed char slot;} SpritePacket;
static SpritePacket parts[35], *option_parts=parts, last[40];
static unsigned int option_part_count=35;
static f32 screen_part_alphas[256];
static int calls, sounds, entry[40], selection[40], opacity[40], text_calls, blend;
static TexturedRectDef glyphs[24];
static void MenuSprite_Draw(long owner,int id,int selected,int alpha){assert(calls<40);last[calls]=*(SpritePacket*)owner;entry[calls]=id;selection[calls]=selected;opacity[calls++]=alpha;}
static void Menu_SetBlendMode(int v){blend=v;}
static void MenuDraw_Sprite(KindObject *r){assert(text_calls<24);glyphs[text_calls++]=*r;}
static void Sound_PlayMenu(int s){assert(s==1);sounds++;}
#define KF4_FOV_HOST_TEST
#include "fov.c"
static void reset_calls(void){calls=text_calls=0;}
static void check_glyph(const TexturedRectDef *r,int code,int x){
    const float cell=5.0f/128.0f, inset=cell/4.0f;
    assert(r->first.pos_x==0x6c00u+x*16u && r->second.pos_x==r->first.pos_x+160);
    assert(r->first.pos_y==0x7900+159*16 && r->second.pos_y==r->first.pos_y+160);
    assert(r->first.depth==700000&&r->second.depth==700000&&r->first.top_byte==0&&r->second.top_byte==0);
    assert(r->first_s==(code%25)*cell+inset&&r->second_s==(code%25+1)*cell-inset);
    assert(r->first_t==(code/25)*cell&&r->second_t==(code/25+1)*cell);
    assert(r->red==128&&r->green==128&&r->blue==128&&r->alpha==64&&r->scale==1.0f&&r->tex0==font_tex0);
}
int main(void){
    int i,d,mode,projection,j;
    f32 a[16],b[16]; double angle,prev; SpritePacket original[35];
    const double pi=3.14159265358979323846;
    const u16 label[]={0x33,0x1c,0x18,0x1f,0x17,0x48,0x22,0x19,0x48,0x43,0x1c,0x18,0x2a};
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
        assert(text_calls==16); /* 11 label glyphs + 5 value glyphs */
        j=0;
        for(i=0;i<13;i++) if(label[i]!=0x48) check_glyph(&glyphs[j++],label[i],117+i*10);
        check_glyph(&glyphs[j++],d/10,500); check_glyph(&glyphs[j++],d%10,510);
        check_glyph(&glyphs[j++],0x17,530); check_glyph(&glyphs[j++],0x18,540); check_glyph(&glyphs[j++],0x1a,550);
        assert(j==text_calls&&blend==0);assert(!memcmp(parts,original,sizeof(parts)));
        reset_calls();KF4Fov_DrawOption(6);assert(calls==(d==60?0:1));
    }
    {
        SpritePacket expected[40]; int ids[40], selections[40], alphas[40], expected_calls, expected_text;
        reset_calls();
        for (i=0; i<35; ++i) {
            Menu_SetBlendMode(parts[i].blend_mode);
            KF4Fov_DrawOptionPart(&parts[i], i, parts[i].handler_index+1000, 7, (int)screen_part_alphas[i]);
            Menu_SetBlendMode(0);
        }
        KF4Fov_DrawOption(7);
        expected_calls=calls; expected_text=text_calls;
        memcpy(expected,last,sizeof(expected)); memcpy(ids,entry,sizeof(ids));
        memcpy(selections,selection,sizeof(selections)); memcpy(alphas,opacity,sizeof(alphas));
        reset_calls(); KF4Fov_DrawOptions(7);
        assert(calls==expected_calls && text_calls==expected_text && blend==0);
        assert(!memcmp(expected,last,calls*sizeof(last[0])));
        assert(!memcmp(ids,entry,calls*sizeof(entry[0])));
        assert(!memcmp(selections,selection,calls*sizeof(selection[0])));
        assert(!memcmp(alphas,opacity,calls*sizeof(opacity[0])));
        assert(!memcmp(parts,original,sizeof(parts)));
        puts("PASS: factored Settings render sequence matches original loop");
    }
    puts("FOV: 31 angles, normal/mirror/weapon + offscreen, exact vanilla, bounds, native sprite geometry, native glyph UV and input OK");
    return 0;
}
