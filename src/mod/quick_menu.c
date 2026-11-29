/* Native Quick Slots assignment screen. No resource loads, no new menu heap. */
#include <string.h>
#include "common.h"
#include "input/pad.h"
#include "ui/menu_screens.h"
#include "ui/menu_draw.h"
#include "player/player.h"
#include "effect/effect.h"
#include "item/item.h"
#include "save/save_state.h"
#include "sound/sound_game.h"
#include "quick_slots.h"

#define PAGE 9
#define SLOT_PAGE 6
#define ROW_Y 62
#define ROW_STEP 12
static u8 candidates[150];
static int open, tab, slot, choice, top, slot_top, focus, move_from, total;
static u16 previous_shoulders;
static const char *const titles[3]={"Weapons","Magic","Items"};

static void pen(int x,int y,int tone) {
    GsPackedWord p;
    ColorBytes c;
    p.raw=0; p.f.lo16=0x6c00+x*16; p.f.mid16=0x7900+y*16; p.f.mid24=0xa8750;
    memset(&c,0,sizeof(c)); c.alpha=128;
    c.red=tone==2?0x58:0x80; c.green=tone==2?0x58:0x80;
    c.blue=tone==2?0x58:0x80;
    MenuText_SetPen(p); MenuText_SetColor(c);
}
static void glyph_size(int width,int height) {
    GsPackedWord p;
    p.raw=0; p.f.lo16=width*16; p.f.mid16=height*16; MenuText_SetGlyphSize(p);
}
/* The native menu's Latin half-width cell is 10 x 10 in a 640 x 224 field. */
static void font(void) { glyph_size(20,10); }
static void restore_font(void) { glyph_size(20,11); }
static void text(int x,int y,const char *s,int tone) {
    u16 glyphs[65]; int i;
    for(i=0;i<64 && s[i];++i) glyphs[i]=(u16)(0x800+((unsigned char)s[i]>=32 && (unsigned char)s[i]<=126?s[i]:32)-32);
    glyphs[i]=0xffff; pen(x,y,tone); MenuText_DrawLine(glyphs,i);
}
/* Copy only bounded, drawable glyphs from native name tables. Strip embedded
 * control codes so that names cannot change the row's intended colour. */
static void name(int x,int y,int id,int tone) {
    u16 glyphs[27],g; const u16 *src; int i,n=0,w=0,step,len,cap=tab==KF4_Q_ITEMS?21:24;
    if (!id) { text(x,y,"Empty",2); return; }
    if (tab==KF4_Q_MAGIC) {
        id=KF4QuickUI_NameId(tab,id);
        if (!id) { text(x,y,"Unknown",2); return; }
        src=fx_table[id].name;len=26;
    } else {
        if (id<0 || id>=ITEM_COUNT) { text(x,y,"Unknown",2); return; }
        src=item_level_defs[id].name;len=24;
    }
    for (i=0;i<len && n<26;++i) {
        g=src[i]; if (g==0xffff || (g&0x8000)) break;
        if (g&0xf000) continue;
        if (!(g&0x800) && g>=1250) continue;
        step=(g&0x800)?1:2;
        if (w+step>cap) break;
        glyphs[n++]=g; w+=step;
    }
    glyphs[n]=0xffff;pen(x,y,tone);MenuText_DrawLine(glyphs,n);
}
static void rect(int x,int y,int w,int h,int r,int g,int b,int a,int depth) {
    union { MenuCursorBar bar; FlatRectDef rect; } u;
    memset(&u,0,sizeof(u));
    u.bar.first.f.lo16=0x6c00+x*16;u.bar.first.f.mid16=0x7900+y*16;u.bar.first.f.mid24=depth;
    u.bar.second.f.lo16=0x6c00+(x+w)*16;u.bar.second.f.mid16=0x7900+(y+h)*16;u.bar.second.f.mid24=depth;
    u.bar.red=r;u.bar.green=g;u.bar.blue=b;u.bar.alpha=a;u.rect.scale=1.0f;
    MenuDraw_Bar(&u.bar);
}
/* Exact USA retail parts, verified against main/option/keyconf/bright_para.dat.
 * Copy the loaded packet (including TEX0 and UV); never modify the retail asset.
 * Direct MenuDraw_Sprite is the same kind-0 renderer as handler 0. */
static const SpritePacket *part(const SpritePacket *parts,u32 count,u32 expected,int i) {
    if(!parts || count!=expected || i<0 || (u32)i>=count || parts[i].kind!=0) return NULL;
    return parts+i;
}
static const SpritePacket *main_part(int i) { return part(main_parts,main_part_count,43,i); }
static const SpritePacket *option_part(int i) { return part(option_parts,option_part_count,35,i); }
static const SpritePacket *key_part(int i) { return part(keyconf_parts,keyconf_part_count,53,i); }
static void sprite(const SpritePacket *src,int x,int y,int w,int h,int r,int g,int b,int alpha) {
    SpritePacket p;
    if(!src || w<=0 || h<=0) return;
    p=*src;
    p.xyz0.X=0x6c00+x*16; p.xyz1.X=0x6c00+(x+w)*16;
    p.xyz0.Y=0x7900+y*16; p.xyz1.Y=0x7900+(y+h)*16;
    p.red=r;p.green=g;p.blue=b;p.alpha=alpha;
    if(p.blend_mode) Menu_SetBlendMode(p.blend_mode);
    MenuDraw_Sprite((KindObject *)&p);
    if(p.blend_mode) Menu_SetBlendMode(0);
}
static void frame(int x,int y,int w,int h,int small) {
    const SpritePacket *topline=main_part(42), *bottomline=main_part(39);
    const SpritePacket *leftline=main_part(41), *rightline=main_part(40);
    int horizontal=small?6:12,vertical=small?12:24;
    sprite(topline,x,y,w,horizontal,128,128,128,96);
    sprite(bottomline,x,y+h-horizontal,w,horizontal,128,128,128,96);
    sprite(leftline,x,y,vertical,h,128,128,128,96);
    sprite(rightline,x+w-vertical,y,vertical,h,128,128,128,96);
}
static void glow(int x,int y,int w,int h,int strong) {
    const SpritePacket *p=part(bright_parts,bright_part_count,12,3);
    union { SpritePacket sprite; TexturedRectDef rect; } crop;
    f32 middle,half;
    if(!strong) {
        /* Keep the existing title ornament exactly as in Native Style v2. */
        if(p) sprite(p,x,y,w,h,80,108,128,72);
        else rect(x,y,w,h,0x24,0x36,0x48,64,0x493e5);
        return;
    }
    /* Broad, subdued selection under the text. Normal alpha for the base,
     * then a faint native glow. Stretch the central quarter of the source
     * vertically rather than increasing the row's on-screen height. */
    rect(x,y,w,h,54,82,88,48,0x493e5);
    if(p) {
        crop.sprite=*p;
        middle=(crop.rect.first_t+crop.rect.second_t)*0.5f;
        half=(crop.rect.second_t-crop.rect.first_t)*0.125f;
        crop.rect.first_t=middle-half;
        crop.rect.second_t=middle+half;
        sprite(&crop.sprite,x,y,w,h,64,96,96,36);
    }
}
/* Atlas block 12: Cross=15, Circle=14, Square=13, Triangle=16;
 * L1=18 and R1=12. The physical icon crop is 20 x 10 field pixels. */
#define ICON_CROSS 15
#define ICON_CIRCLE 14
#define ICON_SQUARE 13
#define ICON_TRIANGLE 16
#define ICON_L1 18
#define ICON_R1 12
static void icon(int which,int x,int y) {
    const SpritePacket *p=key_part(which);
    if(p) sprite(p,x,y,20,10,128,128,128,128);
    else text(x,y,which==ICON_CROSS?"X":which==ICON_CIRCLE?"O":which==ICON_SQUARE?"[]":which==ICON_TRIANGLE?"^":which==ICON_L1?"L1":"R1",0);
}
static void hint(int which,int x,int y,const char *label) {
    icon(which,x,y);text(x+22,y,label,0);
}
/* Fixed point formatting without libc printf or new texture resources. */
static char *digits(char *out,int value) {
    char tmp[10];int n=0;
    do {tmp[n++]=(char)('0'+value%10);value/=10;} while(value && n<10);
    while(n) *out++=tmp[--n];
    return out;
}
static char *weight_digits(char *out,int value) {
    out=digits(out,value/10);*out++='.';*out++=(char)('0'+value%10);return out;
}
static void weight_preview(void) {
    const SpritePacket *bar=option_part(27);
    SpritePacket crop;
    int load,w,m,next_load,nw,nm,fill,n=KF4QuickUI_Count(KF4_Q_ITEMS),per=KF4Quick_SlotWeight();
    char line[28],*p;
    KF4QuickBalance_Get(0,&load,&w,&m);
    KF4QuickBalance_Get(1,&next_load,&nw,&nm);
    frame(36,136,270,47,1);
    text(53,141,"Item Slot Weight",0);
    p=weight_digits(line,n*per);*p++=' ';*p++='(';*p++='+';p=weight_digits(p,per);*p++=')';*p=0;
    text(53,152,line,0);
    p=line;*p++='W';*p++=(char)('0'+w);*p++=' ';*p++='M';*p++=(char)('0'+m);
    if(n<8){*p++=' ';*p++='+';*p++='1';*p++=':';*p++='W';*p++=(char)('0'+nw);*p++=' ';*p++='M';*p++=(char)('0'+nm);}
    *p++=' ';p=digits(p,load>999?999:load);*p++='%';*p=0;text(53,163,line,0);
    fill=load>100?196:load*196/100;
    rect(70,173,196,4,0x16,0x24,0x36,128,0x493e4);
    if(fill>0 && bar) {
        crop=*bar;crop.second_s=(f32)fill/196.0f;
        sprite(&crop,70,173,fill,4,128,128,128,128);
    } else if(fill>0) rect(70,173,fill,4,0x50,0x90,0xc0,128,0x493e5);
}
static void number(int x,int y,int n,int tone) {
    char s[4];int i=0;
    if(n>999)n=999;
    if(n>=100)s[i++]=(char)('0'+n/100);
    if(n>=10)s[i++]=(char)('0'+n/10%10);
    s[i++]=(char)('0'+n%10);s[i]=0;text(x,y,s,tone);
}
static void refresh(void) {
    int i,first=1,end=ITEM_WEAPON_FIRST;
    if(tab==KF4_Q_WEAPONS){first=ITEM_WEAPON_FIRST+1;end=ITEM_WORN_FIRST;}
    if(tab==KF4_Q_MAGIC)end=31;
    total=0;
    for(i=first;i<end;++i)if(KF4QuickUI_Available(tab,i))candidates[total++]=(u8)i;
    if(choice>=total)choice=total?total-1:0;
    if(choice<top)top=choice;
    if(choice>=top+PAGE)top=choice-PAGE+1;
    if(top>total-PAGE)top=total>PAGE?total-PAGE:0;
    i=KF4QuickUI_Count(tab);
    if(i>=KF4QuickUI_Limit(tab))i=KF4QuickUI_Limit(tab)-1;
    if(slot>i)slot=i;
    if(slot<slot_top)slot_top=slot;
    if(slot>=slot_top+SLOT_PAGE)slot_top=slot-SLOT_PAGE+1;
    if(slot_top>KF4QuickUI_Limit(tab)-SLOT_PAGE)
        slot_top=KF4QuickUI_Limit(tab)>SLOT_PAGE?KF4QuickUI_Limit(tab)-SLOT_PAGE:0;
}
static int assigned(int id) {
    int i; for(i=0;i<KF4QuickUI_Count(tab);++i)if(KF4QuickUI_Id(tab,i)==id)return 1;
    return 0;
}
static void select_tab(int t) {
    tab=(t+3)%3;slot=choice=top=slot_top=focus=0;move_from=-1;refresh();
}
static void begin(void) {
    open=1;previous_shoulders=menu_buttons&(PAD_L1|PAD_R1);select_tab(0);Sound_PlayMenu(0);
}
static void draw(void) {
    int i,id,y,n=KF4QuickUI_Count(tab),limit=KF4QuickUI_Limit(tab),active=KF4QuickUI_Active(tab);
    int usable,selected,locked; char s[2];
    const SpritePacket *panel=option_part(0);
    Menu_SetBlendMode(0);font();
    if(panel) sprite(panel,8,3,624,218,36,54,84,128);
    else rect(8,3,624,218,0x08,0x12,0x20,116,0x493e0);
    frame(10,3,620,218,0);
    glow(32,10,190,19,0);
    glyph_size(24,12);text(42,13,"Quick Slots",0);font();
    icon(ICON_L1,376,15);text(398,15,"/",0);icon(ICON_R1,412,15);text(435,15,": Category",0);
    for(i=0;i<3;++i){
        if(i==tab)glow(37+i*190,28,186,18,1);
        text(44+i*190,32,titles[i],0);
        number(150+i*190,32,KF4QuickUI_Count(i),0);
        text(165+i*190,32,"/",0);number(179+i*190,32,KF4QuickUI_Limit(i),0);
    }
    rect(32,47,576,1,0x60,0x80,0xa0,82,0x493e4);
    rect(318,49,1,132,0x60,0x80,0xa0,72,0x493e4);
    text(40,50,"Assigned",focus==0?1:0);text(334,50,"Available",focus==1?1:0);
    if(limit>SLOT_PAGE) {
        number(218,50,slot+1,0);text(233,50,"/",0);number(248,50,limit,0);
        if(slot_top>0)text(281,50,"^",0);
        if(slot_top+SLOT_PAGE<limit)text(296,50,"v",0);
    }
    for(i=slot_top;i<limit && i<slot_top+SLOT_PAGE;++i) {
        id=KF4QuickUI_Id(tab,i);y=ROW_Y+(i-slot_top)*ROW_STEP;
        selected=focus==0 && i==slot;
        if(selected)glow(35,y-1,275,ROW_STEP,1);
        s[0]=(char)('1'+i);s[1]=0;text(40,y,s,selected?1:0);
        if(i==active && i!=move_from)text(52,y,">",0);
        if(i==move_from)text(52,y,"*",0);
        locked=KF4QuickUI_Locked(tab,i);
        if(locked && i!=move_from)text(52,y,"L",2);
        usable=id && (KF4QuickUI_Available(tab,id) || (i==active && tab!=KF4_Q_ITEMS));
        if(i==n)text(66,y,"+ Add",selected?1:2);
        else name(66,y,id,usable && !locked?(selected?1:0):2);
        if(tab==KF4_Q_ITEMS && id)number(278,y,item_counts.bytes[id],usable?0:2);
    }
    for(i=0;i<PAGE && top+i<total;++i) {
        id=candidates[top+i]; y=ROW_Y+i*ROW_STEP;selected=focus==1 && top+i==choice;
        if(selected)glow(328,y-1,279,ROW_STEP,1);
        if(assigned(id))text(334,y,"*",0);
        name(348,y,id,selected?1:assigned(id)?2:0);
        if(tab==KF4_Q_ITEMS)number(576,y,item_counts.bytes[id],0);
    }
    if(!total)text(334,ROW_Y,"No available entries",2);
    else { number(478,50,choice+1,0);text(513,50,"/",0);number(528,50,total,0);
        if(top>0)text(580,50,"^",0);
        if(top+PAGE<total)text(595,50,"v",0); }
    weight_preview();
    rect(32,183,576,1,0x60,0x80,0xa0,82,0x493e4);
    if(move_from>=0){
        text(40,187,"Up / Down: Move",0);hint(ICON_CROSS,245,187,"Confirm");hint(ICON_CIRCLE,400,187,"Cancel");
    }else if(focus==1){
        hint(ICON_CROSS,40,187,"Assign / Replace");text(263,187,"Left: Slots",0);hint(ICON_CIRCLE,435,187,"Slots");
    }else{
        hint(ICON_CROSS,40,187,"Choose");hint(ICON_SQUARE,185,187,"Remove");
        hint(ICON_TRIANGLE,330,187,"Move");hint(ICON_CIRCLE,475,187,"Back");
    }
    if(tab==KF4_Q_ITEMS)text(40,200,"> Selected  * Assigned   Hold Down: First item",0);
    else text(40,200,"> Active  * Assigned  L: Weight locked",0);
    restore_font();
}
static void step(void) {
    u16 b=menu_buttons,shoulders=b&(PAD_L1|PAD_R1),edge=shoulders&~previous_shoulders;
    int n,last,dir;
    previous_shoulders=shoulders;refresh();n=KF4QuickUI_Count(tab);
    if(move_from>=0){
        if(b&PAD_CIRCLE){slot=move_from;move_from=-1;Sound_PlayMenu(2);}
        else if(b&PAD_CROSS){if(slot!=move_from)KF4QuickUI_Move(tab,move_from,slot);move_from=-1;Sound_PlayMenu(0);}
        else if(n>0 && (b&(PAD_UP|PAD_DOWN))){dir=(b&PAD_UP)?-1:1;slot=(slot+dir+n)%n;Sound_PlayMenu(1);}
    } else if(b&PAD_CIRCLE){
        if(focus){focus=0;Sound_PlayMenu(2);}else{open=0;Sound_PlayMenu(2);}
    } else if(edge==PAD_L1 || edge==PAD_R1){select_tab(tab+(edge==PAD_L1?-1:1));Sound_PlayMenu(1);}
    else if(b&PAD_LEFT){focus=0;Sound_PlayMenu(1);}
    else if(b&PAD_RIGHT){if(total){focus=1;Sound_PlayMenu(1);}else Sound_PlayMenu(3);}
    else if(b&(PAD_UP|PAD_DOWN)){
        dir=(b&PAD_UP)?-1:1;
        if(focus){if(total)choice=(choice+dir+total)%total;}
        else{last=n<KF4QuickUI_Limit(tab)?n+1:n;if(last)slot=(slot+dir+last)%last;}
        Sound_PlayMenu(1);
    } else if(b&PAD_CROSS){
        if(!focus){if(total && (tab==KF4_Q_ITEMS || slot!=KF4QuickUI_Active(tab))){focus=1;Sound_PlayMenu(1);}else Sound_PlayMenu(3);}
        else if(total && KF4QuickUI_Assign(tab,slot,candidates[choice])){focus=0;Sound_PlayMenu(0);}
        else Sound_PlayMenu(3);
    } else if(!focus && (b&PAD_SQUARE))Sound_PlayMenu(KF4QuickUI_Remove(tab,slot)?0:3);
    else if(!focus && (b&PAD_TRIANGLE)){
        if(slot<n && n>1){move_from=slot;Sound_PlayMenu(0);}else Sound_PlayMenu(3);
    }
    refresh();menu_buttons=0;
}
/* The original dispatcher is a 40-byte slot. Only a two-argument call is
 * left there; all state and graphics stay in this extension module. */
s32 KF4QuickMenu_Dispatch(char *context,void (*main_handler)(HandlerContext *)) {
    int main_screen=menu_mode==0 && menu_screen_handler==(void *)main_handler;
    if(!main_screen || main_menu_state!=1 || !menu_input_enabled){open=0;}
    if(main_screen && main_menu_state==1 && menu_input_enabled){
        if(open){step();if(open){draw();return TRUE;}}
        else if(menu_buttons&PAD_SQUARE){begin();menu_buttons=0;draw();return TRUE;}
    }
    ((void (*)(char *))menu_screen_handler)(context);
    if(menu_mode==0 && menu_screen_handler==(void *)main_handler && main_menu_state==1 && menu_input_enabled){
        font();hint(ICON_SQUARE,386,201,": Quick Slots");restore_font();
    }
    return TRUE;
}
