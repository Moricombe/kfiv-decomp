#define main quick_old_main
#include "../quick_items_v1/test_quick.c"
#undef main
#include "quick_slots.h"

s8 menu_mode,main_menu_state;
void *menu_screen_handler;
static int native_frames, other_frames, draws, bars, x,y,glyph_width,glyph_height;
static SpritePacket main_test[43], option_test[35], key_test[53], bright_test[12];
SpritePacket *main_parts=main_test,*option_parts=option_test,*keyconf_parts=key_test,*bright_parts=bright_test;
u32 main_part_count=43,option_part_count=35,keyconf_part_count=53,bright_part_count=12;
static int blend, sprites, used[400], slot7_seen, slot8_seen, last_name_seen;
static int title_glow_seen, tab_glow_seen, row_glow_seen, selection_base_seen;
static char weight_line[65],capacity_line[65];
static int locked_seen;
static void init_parts(void){
    int i;
    for(i=0;i<43;++i){main_test[i].number_id=100+i;main_test[i].blend_mode=1;}
    for(i=0;i<35;++i)option_test[i].number_id=200+i;
    for(i=0;i<53;++i)key_test[i].number_id=300+i;
    bright_test[3].number_id=3;bright_test[3].blend_mode=1;
    { union { SpritePacket sprite; TexturedRectDef rect; } uv; uv.sprite=bright_test[3]; uv.rect.first_t=0.25f;uv.rect.second_t=0.75f;bright_test[3]=uv.sprite; }
    option_test[27].second_s=1.0f;
}
void MenuDraw_Sprite(KindObject *obj){
    SpritePacket *p=(SpritePacket *)obj;
    assert(p->xyz0.X>=0x6c00&&p->xyz1.X<=0x9400&&p->xyz0.X<p->xyz1.X);
    assert(p->xyz0.Y>=0x7900&&p->xyz1.Y<=0x8700&&p->xyz0.Y<p->xyz1.Y);
    assert(p->alpha<=128&&blend==p->blend_mode&&p->number_id>=0&&p->number_id<400);
    if(p->number_id>=312&&p->number_id<=318){assert(p->xyz1.X-p->xyz0.X==320&&p->xyz1.Y-p->xyz0.Y==160);}
    if(p->number_id==227)assert(p->second_s>0.0f&&p->second_s<=1.0f);
    if(p->number_id==3){
        int h=(p->xyz1.Y-p->xyz0.Y)/16;
        union { SpritePacket sprite; TexturedRectDef rect; } uv; uv.sprite=*p;
        if(h==19){assert(p->red==80&&p->green==108&&p->blue==128&&p->alpha==72);assert(uv.rect.first_t==0.25f&&uv.rect.second_t==0.75f);++title_glow_seen;}
        else {assert(h==12||h==18);assert(p->red==64&&p->green==96&&p->blue==96&&p->alpha==36);
            assert(uv.rect.first_t==0.4375f&&uv.rect.second_t==0.5625f);
            if(h==12)++row_glow_seen;else ++tab_glow_seen;}
    }
    ++used[p->number_id];++sprites;
}
extern s32 KF4QuickMenu_Dispatch(char *,void (*)(HandlerContext *));
int Menu_SetBlendMode(u8 mode){assert(mode<=1);blend=mode;return 0;}
int MenuText_SetPen(GsPackedWord p){x=(p.f.lo16-0x6c00)/16;y=(p.f.mid16-0x7900)/16;return 1;}
int MenuText_SetGlyphSize(GsPackedWord p){glyph_width=p.f.lo16/16;glyph_height=p.f.mid16/16;return 1;}
s32 MenuText_SetColor(ColorBytes c){assert(c.alpha<=128);return 1;}
s32 MenuText_DrawLine(u16 *p,s32 limit){int i,w=0;assert(limit>=0&&limit<=64);for(i=0;i<limit&&p[i]!=0xffff;++i){assert(!(p[i]&0xf000));w+=(p[i]&0x800)?glyph_width/2:glyph_width;}assert(p[i]==0xffff);assert(x>=0&&y>=0&&x+w<=640&&y+glyph_height<=224);assert(blend==0);if(x==40&&i==1&&p[0]==0x817)slot7_seen=1;
    if(x==40&&i==1&&p[0]==0x818)slot8_seen=1;
    if(x==348&&i==1&&p[0]==0x83a)last_name_seen=1;
    if(x==53&&(y==152||y==163)){
        char *out=y==152?weight_line:capacity_line;int j;
        for(j=0;j<i;++j)out[j]=(char)(p[j]-0x800+32);
        out[i]=0;
    }
    if(x==52&&i==1&&p[0]==0x82c)++locked_seen;
    ++draws;return i;}
void MenuDraw_Bar(MenuCursorBar *b){assert(b->first.f.lo16>=0x6c00&&b->second.f.lo16<=0x9400);assert(b->first.f.mid16>=0x7900&&b->second.f.mid16<=0x8700);assert(b->first.f.lo16<b->second.f.lo16&&b->first.f.mid16<b->second.f.mid16);if(b->red==54&&b->green==82&&b->blue==88){assert(b->alpha==48&&blend==0);assert((b->second.f.mid16-b->first.f.mid16)==12*16||(b->second.f.mid16-b->first.f.mid16)==18*16);++selection_base_seen;}++bars;}
static void native_main(HandlerContext *c){(void)c;++native_frames;}
static void other(HandlerContext *c){(void)c;++other_frames;}
static void ui(u16 b){menu_buttons=b;assert(KF4QuickMenu_Dispatch(NULL,native_main)==TRUE);}
static void ui_real(u16 held,u16 edge){input(held,edge);MenuPad_Update();assert(KF4QuickMenu_Dispatch(NULL,native_main)==TRUE);}
static void test_api(void){
    int i;
    KF4Quick_ResetSession();clean_game();equip_test(55);
    memset(item_counts.bytes,0,sizeof(item_counts.bytes));
    own(205);own(160);own(162);own(158);
    assert(KF4QuickUI_Count(0)==1&&KF4QuickUI_Id(0,0)==205);
    assert(!KF4QuickUI_Assign(0,0,160));assert(KF4QuickUI_Assign(0,1,160));assert(KF4QuickUI_Assign(0,2,162));
    assert(!KF4QuickUI_Assign(0,3,158)&&!KF4QuickUI_Assign(0,1,162));
    assert(KF4QuickUI_Assign(0,1,158));assert(KF4QuickUI_Move(0,0,2));
    assert(KF4QuickUI_Id(0,2)==205&&KF4QuickUI_Active(0)==2&&!KF4QuickUI_Remove(0,2));
    assert(KF4QuickUI_Remove(0,0)&&KF4QuickUI_Active(0)==1&&player_state.weapon==55);
    memset(spell_levels,0,sizeof(spell_levels));memset(fx_table,0,sizeof(fx_table));
    spell_levels[0][0]=1;spell_levels[0][1]=2;spell_levels[0][2]=3;player_state.equipped_magic=1;
    assert(KF4QuickUI_Assign(1,1,2)&&KF4QuickUI_Assign(1,2,3));
    assert(KF4QuickUI_NameId(1,2)==5);spell_levels[0][1]=3;assert(KF4QuickUI_NameId(1,2)==6);
    spell_levels[0][1]=0;assert(!KF4QuickUI_Available(1,2)&&KF4QuickUI_Id(1,1)==2);
    assert(KF4QuickUI_Remove(1,1)&&KF4QuickUI_Id(1,1)==3);
    for(i=1;i<=9;++i)own(i);
    for(i=0;i<8;++i)assert(KF4QuickUI_Assign(2,i,i+1));
    assert(!KF4QuickUI_Assign(2,8,9)&&!KF4QuickUI_Assign(2,0,2));
    assert(KF4QuickUI_Assign(2,0,9));assert(KF4QuickUI_Move(2,0,7));
    assert(KF4QuickUI_Id(2,7)==9&&KF4QuickUI_Active(2)==7);
    item_counts.bytes[9]=0;assert(!KF4QuickUI_Available(2,9)&&KF4QuickUI_Remove(2,7));
    assert(KF4QuickUI_Count(2)==7&&KF4QuickUI_Active(2)==0);
    assert(!KF4QuickUI_Assign(-1,0,1)&&!KF4QuickUI_Remove(3,0)&&!KF4QuickUI_Move(9,0,1));
    puts("PASS: direct UI assignment/replacement, compact removal, reorder/active identity, exhausted items, stable magic families and invalid indices");
}
static void test_ui(void){
    int i,prior;
    KF4Quick_ResetSession();clean_game();equip_test(55);player_state.equipped_magic=1;
    menu_mode=0;main_menu_state=1;menu_input_enabled=1;menu_screen_handler=(void *)native_main;
    /* Controlled names: long half-width records, no terminator in last cell. */
    for(i=0;i<24;++i)item_level_defs[158].name[i]=0x821;
    item_name_defs[205].weight_tenths_of_pound=100;
    init_parts();ui(0);assert(native_frames==1&&draws>0&&used[313]==1);
    ui(PAD_SQUARE);assert(native_frames==1&&bars>0&&sprites>0);
    assert(used[200]&&used[139]&&used[140]&&used[141]&&used[142]&&used[318]&&used[312]&&used[315]&&used[313]&&used[314]&&used[316]&&used[227]&&used[3]);
    assert(title_glow_seen==1&&tab_glow_seen==1&&row_glow_seen==1&&selection_base_seen==2);
    { union { SpritePacket sprite; TexturedRectDef rect; } uv; uv.sprite=bright_test[3]; assert(uv.rect.first_t==0.25f&&uv.rect.second_t==0.75f); }
    /* Equip remains untouched while the reserve list is edited. */
    ui(PAD_DOWN);ui(PAD_CROSS);ui(PAD_CROSS);
    assert(KF4QuickUI_Count(0)==2&&KF4QuickUI_Id(0,1)==158&&player_state.weapon==55);
    ui(PAD_DOWN);ui(PAD_CROSS);ui(PAD_DOWN);ui(PAD_CROSS);
    assert(KF4QuickUI_Count(0)==3&&KF4QuickUI_Id(0,2)==160);
    ui(PAD_SQUARE);assert(KF4QuickUI_Count(0)==2);
    ui(0);
    /* Shoulder held must switch tab only once. */
    ui(PAD_R1);for(i=0;i<20;++i)ui(PAD_R1);ui(0);
    ui(PAD_DOWN);ui(PAD_CROSS);ui(PAD_DOWN);ui(PAD_CROSS);
    assert(KF4QuickUI_Count(1)==2&&KF4QuickUI_Id(1,1)==3&&player_state.equipped_magic==1);
    ui(PAD_R1);ui(0);
    /* Items tab. Actual native D-pad release path. */
    ui(PAD_CROSS);ui(0);ui(PAD_CROSS);assert(KF4QuickUI_Count(2)==1);ui(0);
    for(i=0;i<15;++i)ui_real(0,0);
    ui_real(PAD_DOWN,PAD_DOWN);ui_real(0,0);ui(PAD_CROSS);ui(0);
    ui(PAD_DOWN);ui(PAD_CROSS);assert(KF4QuickUI_Count(2)==2);ui(0);
    ui(PAD_TRIANGLE);ui(PAD_UP);ui(PAD_CIRCLE);assert(KF4QuickUI_Id(2,0)==1);
    ui(PAD_TRIANGLE);ui(PAD_UP);ui(PAD_CROSS);assert(KF4QuickUI_Id(2,0)==2);
    ui(PAD_SQUARE);assert(KF4QuickUI_Count(2)==1);ui(0);
    prior=native_frames;ui(PAD_CIRCLE);assert(native_frames==prior+1&&menu_buttons==0);
    ui(PAD_SQUARE);menu_screen_handler=(void *)other;ui(PAD_SQUARE);assert(other_frames==1);
    menu_screen_handler=(void *)native_main;prior=native_frames;ui(0);assert(native_frames==prior+1);
    main_menu_state=0;ui(PAD_SQUARE);assert(native_frames==prior+2);
    assert(glyph_width==20&&glyph_height==11&&blend==0);
    assert(option_test[27].second_s==1.0f&&main_test[42].xyz0.X==0);
    /* Real eight assigned slots and more candidates than the viewport. */
    main_menu_state=1;KF4Quick_ResetSession();
    for(i=1;i<=20;++i){own(i);item_level_defs[i].name[0]=0x821;item_level_defs[i].name[1]=0xffff;}
    item_level_defs[20].name[0]=0x83a;
    for(i=0;i<8;++i)assert(KF4QuickUI_Assign(2,i,i+1));
    ui(PAD_SQUARE);ui(PAD_R1);ui(0);ui(PAD_R1);ui(0);
    for(i=0;i<7;++i)ui(PAD_DOWN);
    assert(slot7_seen&&slot8_seen);ui(PAD_TRIANGLE);ui(PAD_DOWN);ui(PAD_CROSS);
    assert(KF4QuickUI_Id(2,0)==8&&KF4QuickUI_Count(2)==8);
    ui(PAD_RIGHT);for(i=0;i<19;++i)ui(PAD_DOWN);assert(last_name_seen);
    /* Missing/unsupported art metadata falls back without dereferencing. */
    main_part_count=0;option_part_count=0;keyconf_part_count=0;bright_part_count=0;ui(0);
    assert(blend==0&&glyph_width==20&&glyph_height==11);
    assert(selection_base_seen>0&&row_glow_seen>0&&tab_glow_seen>0);
    puts("PASS: subdued selection base, cropped glow UV, alpha and row bounds, unchanged title and native sprite");
    puts("PASS: native sprite indices, blend restore, live gauge crop, all eight assigned slots and candidate scrolling, missing-art fallback");
    puts("PASS: dispatcher, native input release, one-shot tabs, assign/move/cancel/remove, close without input leak, other screens passthrough, bounded render coordinates");
}
static void test_directions(void){
    int w,m;
    KF4Quick_ResetSession();clean_game();equip_test(55);
    player_state.frames_since_item_action=3;player_state.equipped_magic=1;
    own(205);own(160);spell_levels[0][0]=spell_levels[0][1]=1;
    assert(KF4QuickUI_Assign(0,1,160)&&KF4QuickUI_Assign(1,1,2));
    map_load_state.step=MAP_LOAD_STEP_WAIT_FOR_SET_UP;map_load_state.file_handle=-1;
    w=loads;m=mg_loads;
    weapon_tick(0,0);weapon_tick(PAD_LEFT,PAD_LEFT);
    assert(loads==w&&mg_loads==m+1&&player_state.weapon==55&&player_state.equipped_magic==4);
    weapon_tick(0,0);weapon_tick(PAD_RIGHT,PAD_RIGHT);
    assert(loads==w+1&&mg_loads==m+1&&player_state.weapon==10&&player_state.equipped_magic==4);
    weapon_tick(0,0);weapon_tick(PAD_LEFT|PAD_RIGHT,PAD_LEFT|PAD_RIGHT);
    assert(loads==w+1&&mg_loads==m+1);
    puts("PASS: Left exclusively cycles magic, Right exclusively cycles weapons, opposite chord rejected");
}
static void test_balance_render(void){
    int i;
    KF4Quick_ResetSession();clean_game();equip_test(55);
    player_state.level=99;player_state.power_base=256;player_state.magic_base=255;player_state.max_weight=1869;
    memset(item_name_defs,0,sizeof(item_name_defs));item_name_defs[205].weight_tenths_of_pound=336;
    own(205);own(160);own(162);assert(KF4QuickUI_Assign(0,1,160)&&KF4QuickUI_Assign(0,2,162));
    for(i=1;i<=4;++i){own(i);assert(KF4QuickUI_Assign(2,i-1,i));}
    main_part_count=43;option_part_count=35;keyconf_part_count=53;bright_part_count=12;
    menu_mode=0;main_menu_state=0;menu_screen_handler=(void *)native_main;ui(0);
    main_menu_state=1;locked_seen=0;ui(PAD_SQUARE);
    assert(!strcmp(weight_line,"41.6 (+10.4)")&&!strcmp(capacity_line,"W1 M2 +1:W1 M2 83%"));
    assert(locked_seen==2);assert(KF4QuickUI_Remove(2,0));ui(0);
    assert(!strcmp(weight_line,"31.2 (+10.4)")&&!strcmp(capacity_line,"W2 M2 +1:W1 M2 77%"));
    puts("PASS: live weight and next-slot capacity text, locked markers, immediate preview updates");
}
int main(void){quick_old_main();test_api();test_ui();test_directions();test_balance_render();return 0;}
