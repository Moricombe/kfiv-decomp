#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "common.h"
#include "core/game.h"
#include "input/pad.h"
#include "player/player.h"
#include "effect/effect.h"
#include "item/item.h"
#include "save/save_state.h"
#include "gfx/screen.h"
#include "ui/menu_screens.h"
#include "ui/menu_draw.h"
#include "sound/sound.h"
#include "map/map.h"
#include "player/held_weapon.h"
#include "player/player_update.h"

GameStatus game_status;
PlayerState player_state;
PadState pad_state;
DefinitionByteSet item_counts;
LevelDef item_level_defs[380];
GameDefinition item_name_defs[380];
ItemCommonDef item_common_defs[150];
FxTableEntry fx_table[128];
u8 spell_levels[6][5];
static int mg_loads, mg_id;
void Sound_LoadMgBank(int id) { ++mg_loads; mg_id=id; }
extern int KF4Quick_GetMagicCount(void);
extern int KF4Quick_GetMagicSlot(int);
extern int KF4Quick_MagicMenu(MenuItem *, int);
ScreenFade screen_fade;
MapLoadState map_load_state;
int map_load_committed;
SoundLoadQueue sound_load_queue;
PlayerItemDef weapon_defs[70];
LevelRecord weapon_level_records[70];
int recent_damage_frames, loaded_held_weapon;
static int file_locked, entity_loading, loads, waits, recomputes, updates, call_order;
static int check_order;
int File_IsLocked(void) { return file_locked; }
int EntityPool_IsLoading(void) { return entity_loading; }
void Packet_WaitForSend(void) { ++waits; if(check_order) { assert(call_order==0); call_order=1; } }
extern void KF4Quick_RefreshWeight(void);
void Player_RecomputeStats(void) { KF4Quick_RefreshWeight(); ++recomputes; if(check_order) { assert(call_order==1); call_order=2; } }
void Player_LoadArmModels(void) { ++loads; if(check_order) { assert(call_order==2); call_order=3; } loaded_held_weapon=player_state.weapon; }
void Player_Update(void) { ++updates; if(check_order) { assert(call_order==3); call_order=4; } }
extern void KF4Quick_PlayerUpdate(void);
extern int KF4Quick_GetWeaponCount(void);
extern int KF4Quick_GetWeaponSlot(int);
MenuItem *item_list_cursor[4];
MenuItem *owned_list_current[4];
s8 menu_input_enabled=1, visible_item_state=1;
u16 menu_buttons;
static PadReport report;
static MenuItem cursor,visible_cursor;
static int disconnected,dashing,reset_calls,move_calls,sound_calls,last_sound,cast_calls,last_cast;
PadReport *Pad_GetReport(int port,int slot) { assert(port==0 && slot==0); return disconnected?NULL:&report; }
int Pad_GetMode(int port,int slot) { assert(port==0 && slot==0); return disconnected?PAD_MODE_NONE:PAD_MODE_ANALOG; }
s32 Sound_PlayMenu(s32 value) { ++sound_calls; last_sound=value; return 0; }
int Player_CastMagic(int id) { ++cast_calls; last_cast=id; return 0; }
s32 Menu_MoveItemListCursor(HandlerContext *ctx,s32 locked) { (void)ctx; (void)locked; ++move_calls; return 1; }
void KF4Run_ResetPlayer(void) { ++reset_calls; }
int KF4Dash_IsActive(void) { return dashing; }
extern int KF4Quick_GetSlot(int slot);
extern void KF4Quick_ResetSession(void);
extern s32 KF4Quick_MoveItemCursor(HandlerContext*,s32);
extern void KF4Quick_Update(u16);
extern s32 KF4Quick_MoveVisibleCursor(HandlerContext*,s32 (*)(HandlerContext*));
static s32 visible_move(HandlerContext *context) { return Menu_MoveItemListCursor(context,0); }
extern int KF4Quick_GetCount(void);
extern int KF4Quick_GetSelected(void);
extern void KF4Quick_CancelGesture(void);
u32 frame_counter;
static void input(u16 held,u16 pressed) { report.held=held;report.pressed=pressed;pad_state.held=held;pad_state.pressed=pressed;menu_buttons=held|pressed; }
static void own(int id) { item_counts.bytes[id]=3;item_level_defs[id].state=1; }
static void clean_game(void) { player_state.power_base=100;player_state.magic_base=100;player_state.level=1;player_state.max_weight=1000; memset(&game_status,0,sizeof(game_status));game_status.player_control=game_status.movement_input_enabled=1;player_state.hp_now=50; }
static void tick(u16 held,u16 edge,u16 mapped) { ++frame_counter;input(held,edge);KF4Quick_Update(mapped); }
static void cycle(void) { tick(PAD_DOWN,PAD_DOWN,0);tick(0,0,0); }
static void use_item(void) { tick(PAD_TRIANGLE,PAD_TRIANGLE,PAD_SELECT); }
static void retail_frame(u16 held,u16 edge,int visible) {
    input(held,edge);
    MenuPad_Update();
    if (visible) KF4Quick_MoveVisibleCursor(NULL,visible_move);
    else KF4Quick_MoveItemCursor(NULL,0);
}
static void retail_idle(int visible) { int i; for(i=0;i<15;++i) retail_frame(0,0,visible); }
static void chord(int mod,int visible) {
    int prior;
    retail_idle(visible);
    prior=sound_calls;
    retail_frame(mod,mod,visible);
    retail_frame(mod|PAD_DOWN,PAD_DOWN,visible);
    assert(sound_calls==prior+1&&!menu_buttons);
    prior=move_calls;
    retail_frame(0,0,visible);
    assert(move_calls==prior&&!menu_buttons);
    retail_idle(visible);
}
static void append(int id,int visible) {
    cursor.item_number=visible_cursor.item_number=id;
    chord(PAD_L2,visible);
}
static void test_menu(void) {
    int i,j,prior,screen;
    static const u16 dirs[]={PAD_UP,PAD_RIGHT,PAD_DOWN,PAD_LEFT};
    KF4Quick_ResetSession();
    assert(KF4Quick_GetCount()==0&&KF4Quick_GetSelected()==0&&KF4Quick_GetSlot(-1)==0&&KF4Quick_GetSlot(8)==0);
    for(i=1;i<=9;++i) own(i);
    for(i=1;i<=8;++i) { append(i,i%2);assert(last_sound==0&&KF4Quick_GetSlot(i-1)==i&&KF4Quick_GetCount()==i); }
    append(9,0);assert(last_sound==3&&KF4Quick_GetCount()==8);
    chord(PAD_R2,1);assert(last_sound==0&&KF4Quick_GetCount()==7&&KF4Quick_GetSlot(0)==2&&KF4Quick_GetSlot(7)==0);
    append(2,1);assert(last_sound==3&&KF4Quick_GetCount()==7);
    append(9,0);assert(last_sound==0&&KF4Quick_GetSlot(7)==9);
    for(screen=0;screen<2;++screen) for(j=0;j<4;++j) {
        retail_idle(screen);
        /* Other directions remain native, even with a shoulder held. */
        prior=sound_calls;
        retail_frame(dirs[j],dirs[j],screen);retail_frame(0,0,screen);
        assert(menu_buttons&dirs[j]);assert(sound_calls==prior);
        retail_idle(screen);
        if(dirs[j]!=PAD_DOWN) {
            retail_frame(PAD_L2|dirs[j],PAD_L2|dirs[j],screen);retail_frame(0,0,screen);
            assert(menu_buttons&dirs[j]);assert(sound_calls==prior);
        }
    }
    retail_idle(0);prior=sound_calls;
    retail_frame(PAD_R2|PAD_DOWN,PAD_R2|PAD_DOWN,0);
    assert(sound_calls==prior+1&&KF4Quick_GetCount()==7);
    prior=move_calls;
    for(i=0;i<60;++i) { retail_frame(PAD_DOWN,0,0);assert(!menu_buttons); }
    retail_frame(0,0,0);assert(!menu_buttons&&move_calls==prior&&KF4Quick_GetCount()==7);
    /* All valid item IDs are accepted, all hidden/arrow/equipment/zero are refused. */
    for(i=0;i<=ITEM_WEAPON_FIRST;++i) {
        KF4Quick_ResetSession();
        if(i<ITEM_WEAPON_FIRST) own(i);
        append(i,0);
        if(i==0||i>=ITEM_WEAPON_FIRST||(i>=ITEM_ARROW&&i<=ITEM_WIDDAS_ARROW)) assert(last_sound==3&&!KF4Quick_GetCount());
        else assert(last_sound==0&&KF4Quick_GetCount()==1&&KF4Quick_GetSlot(0)==i);
    }
    KF4Quick_ResetSession();own(10);item_common_defs[10].flags=1;append(10,0);assert(last_sound==3&&!KF4Quick_GetCount());item_common_defs[10].flags=0;
    item_level_defs[10].state=0;append(10,0);assert(last_sound==3&&!KF4Quick_GetCount());
    puts("PASS: eight compact slots, duplicate/full rejection, actual MenuPad_Update in both lists, full chord release/repeat and native navigation");
}
static void test_cycle(void) {
    int i,old,prior;
    KF4Quick_ResetSession();
    for(i=1;i<=8;++i) { own(i);append(i,0); }
    clean_game();
    for(i=0;i<8;++i) {
        assert(KF4Quick_GetSelected()==i);
        tick(PAD_DOWN,PAD_DOWN,0);assert(KF4Quick_GetSelected()==i);
        tick(0,0,0);assert(KF4Quick_GetSelected()==(i+1)%8);
    }
    for(i=1;i<30;++i) {
        cycle();old=KF4Quick_GetSelected();
        tick(PAD_DOWN,PAD_DOWN,0);
        {int j;for(j=1;j<i;++j) tick(PAD_DOWN,0,0);}
        assert(KF4Quick_GetSelected()==old);tick(0,0,0);assert(KF4Quick_GetSelected()==(old+1)%8);
    }
    cycle();prior=sound_calls;
    tick(PAD_DOWN,PAD_DOWN,0);
    for(i=1;i<29;++i) tick(PAD_DOWN,0,0);
    assert(sound_calls==prior);tick(PAD_DOWN,0,0);assert(KF4Quick_GetSelected()==0&&sound_calls==prior+1);
    for(i=0;i<100;++i) tick(PAD_DOWN,0,0);
    tick(0,0,0);assert(KF4Quick_GetSelected()==0&&sound_calls==prior+1);
    /* No new gameplay action on the reserved directions or buttons. */
    prior=sound_calls;
    for(i=0;i<16;++i) if((1U<<i)!=PAD_DOWN) {
        tick((u16)(1U<<i),(u16)(1U<<i),0);tick(0,0,0);
        assert(KF4Quick_GetSelected()==0&&!game_status.bit6&&sound_calls==prior);
    }
    /* No delayed activation after conflicts, menus, pause, disconnection,
       missed update, other actions or a stale mismatched pad report. */
    tick(PAD_DOWN,PAD_DOWN,0);tick(PAD_DOWN|PAD_LEFT,PAD_LEFT,0);tick(0,0,0);
    tick(PAD_DOWN,PAD_DOWN,0);tick(PAD_DOWN|PAD_START,PAD_START,0);tick(0,0,0);
    tick(PAD_DOWN,PAD_DOWN,0);game_status.paused=1;tick(PAD_DOWN,0,0);game_status.paused=0;tick(0,0,0);
    tick(PAD_DOWN,PAD_DOWN,0);disconnected=1;tick(PAD_DOWN,0,0);disconnected=0;tick(0,0,0);
    tick(PAD_DOWN,PAD_DOWN,0);++frame_counter;tick(0,0,0);
    tick(PAD_DOWN,PAD_DOWN,0);KF4Quick_CancelGesture();tick(0,0,0);
    tick(PAD_DOWN,PAD_DOWN,0);tick(PAD_DOWN|PAD_CROSS,PAD_CROSS,PAD_CROSS);tick(0,0,0);
    ++frame_counter;input(PAD_DOWN,PAD_DOWN);pad_state.pressed=0;KF4Quick_Update(0);tick(0,0,0);
    assert(KF4Quick_GetSelected()==0&&sound_calls==prior);
    /* Synthetic LS direction on physical release must not cancel cycling. */
    tick(PAD_DOWN,PAD_DOWN,0);++frame_counter;input(0,0);pad_state.held=PAD_UP;pad_state.pressed=PAD_UP;KF4Quick_Update(0);
    assert(KF4Quick_GetSelected()==1);
    ++frame_counter;input(0,0);pad_state.held=PAD_DOWN;pad_state.pressed=PAD_DOWN;KF4Quick_Update(0);tick(0,0,0);
    assert(KF4Quick_GetSelected()==1);
    tick(PAD_DOWN,PAD_DOWN,0);for(i=1;i<30;++i) tick(PAD_DOWN,0,0);tick(0,0,0);assert(KF4Quick_GetSelected()==0);
    frame_counter=0xffffffffU-1;cycle();assert(KF4Quick_GetSelected()==1);
    chord(PAD_R2,0);assert(KF4Quick_GetSelected()==1&&KF4Quick_GetSlot(1)==3&&KF4Quick_GetCount()==7);
    puts("PASS: all 1..29-tick short holds, 30-tick reset, no repeat or release double-action, reserved buttons, cancellation and frame wrap");
}
#define BLOCK(field,value) do { clean_game(); game_status.field=value; use_item(); assert(!game_status.bit6); } while(0)
static void test_use(void) {
    int i,old;
    KF4Quick_ResetSession();own(ITEM_HERB);own(ITEM_HERBAL_LIQUID);append(ITEM_HERB,0);append(ITEM_HERBAL_LIQUID,1);
    player_state.shortcut=2;player_state.shortcut_type=SHORTCUT_TYPE_ITEM;
    clean_game();use_item();assert(game_status.bit6&&game_status.item_to_use==ITEM_HERB&&item_counts.bytes[ITEM_HERB]==3);
    clean_game();cycle();use_item();assert(game_status.bit6&&game_status.item_to_use==ITEM_HERBAL_LIQUID);
    clean_game();tick(PAD_TRIANGLE,0,0);assert(!game_status.bit6);
    item_counts.bytes[ITEM_HERBAL_LIQUID]=0;old=sound_calls;use_item();assert(!game_status.bit6&&last_sound==3&&sound_calls==old+1&&KF4Quick_GetSelected()==1);
    own(ITEM_HERBAL_LIQUID);use_item();assert(game_status.bit6&&game_status.item_to_use==ITEM_HERBAL_LIQUID);
    BLOCK(player_control,0);BLOCK(movement_input_enabled,0);BLOCK(update_hold_flags,1);BLOCK(paused,1);BLOCK(bit12,1);BLOCK(bit2,1);BLOCK(bit3,1);BLOCK(bit4,1);BLOCK(bit8,1);BLOCK(bit9,1);BLOCK(bit14,1);BLOCK(save_requested,1);BLOCK(item_use_cooldown,1);
    clean_game();game_status.bit6=1;game_status.item_to_use=99;use_item();assert(game_status.item_to_use==99);
    clean_game();player_state.death_timer=1;use_item();assert(!game_status.bit6);player_state.death_timer=0;
    player_state.hp_now=0;use_item();assert(!game_status.bit6);clean_game();
    player_state.timed_flags[1]=1;use_item();assert(!game_status.bit6);player_state.timed_flags[1]=0;
    dashing=1;use_item();assert(!game_status.bit6);dashing=0;screen_fade.step=1;use_item();assert(!game_status.bit6);screen_fade.step=0;
    disconnected=1;use_item();assert(!game_status.bit6);disconnected=0;report.status=1;use_item();assert(!game_status.bit6);report.status=0;
    pad_state.type=PAD_MODE_NONE;use_item();assert(!game_status.bit6);pad_state.type=PAD_MODE_ANALOG;
    for(i=0;i<4;++i) { static const u16 conflict[]={PAD_CROSS,PAD_SQUARE,PAD_TRIANGLE,PAD_CIRCLE};tick(PAD_TRIANGLE,PAD_TRIANGLE,PAD_SELECT|conflict[i]);assert(!game_status.bit6); }
    KF4Quick_ResetSession();own(2);clean_game();use_item();assert(game_status.bit6&&game_status.item_to_use==2);
    clean_game();player_state.shortcut_type=SHORTCUT_TYPE_MAGIC;player_state.magic_gauge=4999;player_state.mp_now=10;fx_table[2].mp_cost=5;use_item();assert(!cast_calls);
    player_state.magic_gauge=5000;player_state.mp_now=4;use_item();assert(!cast_calls);player_state.mp_now=5;use_item();assert(cast_calls==1&&last_cast==2);
    puts("PASS: mapped Item use, native request, depletion/reacquisition, blocked states, no repeat, empty-list native item/magic fallback");
}
static void weapon_chord(int id,int mod) {
    int prior=sound_calls, moved;
    visible_cursor.item_number=id;
    retail_idle(1);
    retail_frame(mod,mod,1);
    retail_frame(mod|PAD_LEFT,PAD_LEFT,1);
    assert(sound_calls==prior+1&&!menu_buttons);
    moved=move_calls;
    retail_frame(0,0,1);
    assert(move_calls==moved&&!menu_buttons);
    retail_idle(1);
}
static void weapon_tick(u16 held,u16 edge) { input(held,edge); KF4Quick_PlayerUpdate(); }
static void equip_test(int weapon) { player_state.weapon=weapon;loaded_held_weapon=weapon; }
/* Real-game trace: 205 -> 160 with idle loader, then step 4 -> 5.
 * Step 5 can persist indefinitely beside a map boundary. */
static void test_parked_map(void) {
    int i, prior;
    KF4Quick_ResetSession(); clean_game();
    equip_test(55); own(205); own(160); own(162);
    player_state.frames_since_item_action=96;
    map_load_state.step=MAP_LOAD_STEP_IDLE; map_load_state.file_handle=-1;
    weapon_chord(160,PAD_L2); weapon_chord(162,PAD_L2);
    assert(KF4Quick_GetWeaponCount()==3);
    prior=loads;
    weapon_tick(0,0); weapon_tick(PAD_RIGHT,PAD_RIGHT);
    assert(player_state.weapon==10 && loads==prior+1);
    weapon_tick(0,0); map_load_state.step=MAP_LOAD_STEP_WAIT_FOR_CHUNK;
    map_load_state.file_handle=4; file_locked=1;
    weapon_tick(PAD_RIGHT,PAD_RIGHT); assert(loads==prior+1);
    map_load_state.step=MAP_LOAD_STEP_WAIT_FOR_SET_UP;
    map_load_state.file_handle=-1; file_locked=0;
    weapon_tick(0,0); assert(loads==prior+1); /* no queued retry */
    for(i=0;i<9;++i) {
        int expected=i%3==0?12:i%3==1?55:10;
        weapon_tick(PAD_RIGHT,PAD_RIGHT);
        assert(player_state.weapon==expected && loads==prior+2+i);
        weapon_tick(0,0);
        assert(map_load_state.step==MAP_LOAD_STEP_WAIT_FOR_SET_UP && map_load_state.file_handle==-1);
    }
    prior=loads;
#define PARK_BLOCK(field,value,restore) do { field=value; weapon_tick(PAD_RIGHT,PAD_RIGHT); field=restore; weapon_tick(0,0); assert(loads==prior); } while(0)
    PARK_BLOCK(map_load_state.file_handle,4,-1);
    PARK_BLOCK(file_locked,1,0);
    PARK_BLOCK(map_load_committed,1,0);
    PARK_BLOCK(entity_loading,1,0);
    PARK_BLOCK(sound_load_queue.step,1,0);
    PARK_BLOCK(sound_load_queue.bgm_load_pending,1,0);
    PARK_BLOCK(sound_load_queue.map_bank_load_pending,1,0);
    PARK_BLOCK(sound_load_queue.entity_bank_load_pending,1,0);
    for(i=1;i<12;++i) if(i!=MAP_LOAD_STEP_WAIT_FOR_SET_UP) {
        PARK_BLOCK(map_load_state.step,i,MAP_LOAD_STEP_WAIT_FOR_SET_UP);
    }
#undef PARK_BLOCK
    weapon_tick(PAD_RIGHT,PAD_RIGHT); assert(player_state.weapon==12 && loads==prior+1);
    weapon_tick(0,0); weapon_chord(160,PAD_R2); assert(KF4Quick_GetWeaponCount()==2);
    weapon_chord(160,PAD_L2); assert(KF4Quick_GetWeaponCount()==3);
    map_load_state.step=MAP_LOAD_STEP_IDLE;
    puts("PASS: real trace 205/160/162; step 4 blocks; parked step 5 permits nine switches; active file, committed entry, other steps and sound/entity vetoes preserved");
}
static void test_weapons(void) {
    int i, prior;
    KF4Quick_ResetSession();clean_game();
    for(i=0;i<70;++i) { weapon_defs[i].first_magic_id=0xFFFF;weapon_defs[i].second_magic_id=0xFFFF; }
    equip_test(1);own(151);own(152);own(153);own(154);
    player_state.frames_since_item_action=3;
    player_state.hp_max=40;player_state.mp_max=20;player_state.hp_now=50;player_state.mp_now=25;
    assert(KF4Quick_GetWeaponCount()==1&&KF4Quick_GetWeaponSlot(0)==151);
    weapon_chord(152,PAD_L2);assert(last_sound==0&&KF4Quick_GetWeaponCount()==2);
    weapon_chord(152,PAD_L2);assert(last_sound==3&&KF4Quick_GetWeaponCount()==2);
    weapon_chord(153,PAD_L2);assert(last_sound==0&&KF4Quick_GetWeaponCount()==3);
    weapon_chord(154,PAD_L2);assert(last_sound==3&&KF4Quick_GetWeaponCount()==3);
    weapon_chord(151,PAD_R2);assert(last_sound==3&&KF4Quick_GetWeaponCount()==3);
    weapon_defs[2].action_handler_index=2;
    player_state.equipment[EQUIP_SHIELD]=5;player_state.power_gauge=4000;player_state.power_gauge_delay=10;
    check_order=1;call_order=0;weapon_tick(PAD_RIGHT,PAD_RIGHT);check_order=0;
    assert(call_order==4&&player_state.weapon==2&&loaded_held_weapon==2&&loads==1&&waits==1&&recomputes==1);
    assert(player_state.power_gauge==0&&player_state.power_gauge_delay==10&&player_state.hp_now==40&&player_state.mp_now==20);
    assert(player_state.equipment[EQUIP_SHIELD]==ITEM_WORN_INDEX(ITEM_SHIELD_NONE));
    weapon_tick(PAD_RIGHT,0);weapon_tick(0,0);assert(loads==1);
    weapon_defs[3].first_magic_id=7;player_state.magic_gauge=5000;
    weapon_tick(PAD_RIGHT,PAD_RIGHT);assert(player_state.weapon==3&&loads==2&&player_state.magic_gauge==0&&player_state.charging_magic==7);
    weapon_tick(PAD_RIGHT,PAD_RIGHT);assert(player_state.weapon==1&&loads==3);
    /* Skip unavailable reserve without deleting it. */
    item_counts.bytes[152]=0;weapon_tick(PAD_RIGHT,PAD_RIGHT);assert(player_state.weapon==3&&loads==4&&KF4Quick_GetWeaponCount()==3);
    own(152);weapon_tick(PAD_RIGHT,PAD_RIGHT);assert(player_state.weapon==1&&loads==5);
    /* Reject every blocked edge without delayed execution. */
    prior=loads;
#define WBLOCK(field,val,restore) do { field=val;weapon_tick(PAD_RIGHT,PAD_RIGHT);field=restore;weapon_tick(0,0);assert(loads==prior); } while(0)
    WBLOCK(game_status.player_control,0,1);WBLOCK(game_status.movement_input_enabled,0,1);
    WBLOCK(game_status.paused,1,0);WBLOCK(game_status.bit12,1,0);WBLOCK(game_status.bit13,1,0);WBLOCK(game_status.bit2,1,0);WBLOCK(game_status.bit6,1,0);WBLOCK(game_status.bit14,1,0);WBLOCK(game_status.save_requested,1,0);
    WBLOCK(game_status.update_hold_flags,1,0);WBLOCK(game_status.magic_to_cast,1,0);WBLOCK(game_status.item_use_cooldown,1,0);
    WBLOCK(player_state.item_action_step,1,0);WBLOCK(player_state.frames_since_item_action,1,3);WBLOCK(player_state.death_timer,1,0);WBLOCK(player_state.timed_flags[1],1,0);WBLOCK(player_state.status_bits,1ULL<<34,0);WBLOCK(player_state.status_bits,1ULL<<36,0);
    WBLOCK(dashing,1,0);WBLOCK(screen_fade.step,1,0);WBLOCK(recent_damage_frames,1,0);WBLOCK(loaded_held_weapon,0,1);
    WBLOCK(file_locked,1,0);WBLOCK(entity_loading,1,0);WBLOCK(map_load_state.step,2,0);
    WBLOCK(sound_load_queue.step,1,0);WBLOCK(sound_load_queue.bgm_load_pending,1,0);WBLOCK(sound_load_queue.map_bank_load_pending,1,0);WBLOCK(sound_load_queue.entity_bank_load_pending,1,0);
    WBLOCK(disconnected,1,0);WBLOCK(report.status,1,0);
#undef WBLOCK
    weapon_tick(PAD_RIGHT|PAD_R1,PAD_RIGHT);weapon_tick(PAD_RIGHT|PAD_DOWN,PAD_RIGHT);weapon_tick(PAD_RIGHT|PAD_START,PAD_RIGHT);weapon_tick(PAD_UP,PAD_UP);weapon_tick(PAD_L2,PAD_L2);weapon_tick(PAD_R3,PAD_R3);assert(loads==prior);
    input(0,0);pad_state.pressed=PAD_RIGHT;KF4Quick_PlayerUpdate();assert(loads==prior);
    /* Manual equip replaces the previous active entry, retaining reserves. */
    equip_test(4);assert(KF4Quick_GetWeaponSlot(0)==154&&KF4Quick_GetWeaponSlot(1)==152&&KF4Quick_GetWeaponSlot(2)==153);
    weapon_chord(152,PAD_R2);assert(last_sound==0&&KF4Quick_GetWeaponCount()==2&&KF4Quick_GetWeaponSlot(1)==153);
    weapon_tick(PAD_RIGHT,PAD_RIGHT);assert(player_state.weapon==3&&loads==prior+1);
    /* Reproduce several complete wraps with real release frames. */
    weapon_chord(152,PAD_L2);assert(last_sound==0);
    for(i=0;i<9;++i) {
        int expected= i%3==0?2:i%3==1?4:3;
        weapon_tick(0,0);weapon_tick(PAD_RIGHT,PAD_RIGHT);
        assert(player_state.weapon==expected);
    }
    weapon_chord(152,PAD_R2);assert(last_sound==0&&KF4Quick_GetWeaponCount()==2);
    KF4Quick_ResetSession();assert(KF4Quick_GetWeaponCount()==1&&KF4Quick_GetWeaponSlot(0)==153);
    puts("PASS: three weapon slots including equipped, menu chords, native reload order, shield/stat/gauge semantics, busy vetoes, no repeat, unavailable and manual equip sync");
}
static void magic_chord(int id,int mod) {
    int i, prior=sound_calls;
    MenuItem spell;
    memset(&spell,0,sizeof(spell)); spell.group=MENU_ITEM_GROUP_SPELL; spell.item_number=id;
    for(i=0;i<15;++i) { input(0,0); MenuPad_Update(); KF4Quick_MagicMenu(&spell,0); }
    input(mod,mod); MenuPad_Update(); KF4Quick_MagicMenu(&spell,0);
    input(mod|PAD_RIGHT,PAD_RIGHT); MenuPad_Update(); assert(KF4Quick_MagicMenu(&spell,0));
    assert(!menu_buttons && sound_calls==prior+1);
    input(0,0); MenuPad_Update(); assert(KF4Quick_MagicMenu(&spell,0) && !menu_buttons);
}
static void test_magic(void) {
    int i, prior;
    KF4Quick_ResetSession(); clean_game(); equip_test(1);
    player_state.frames_since_item_action=3;
    memset(spell_levels,0,sizeof(spell_levels));
    for(i=0;i<5;++i) spell_levels[0][i]=1;
    fx_table[10].item_menu_magic=1;
    player_state.equipped_magic=1;
    magic_chord(4,PAD_L2); assert(last_sound==0 && KF4Quick_GetMagicCount()==2);
    magic_chord(7,PAD_L2); assert(last_sound==0 && KF4Quick_GetMagicCount()==3);
    magic_chord(13,PAD_L2); assert(last_sound==3);
    magic_chord(4,PAD_L2); assert(last_sound==3);
    magic_chord(1,PAD_R2); assert(last_sound==3);
    magic_chord(10,PAD_L2); assert(last_sound==3);
    magic_chord(90,PAD_L2); assert(last_sound==3);
    player_state.magic_gauge_delay=14; player_state.mp_now=9; player_state.power_gauge=4000;
    for(i=0;i<9;++i) {
        int expected=i%3==0?4:i%3==1?7:1;
        player_state.magic_gauge=5000;
        weapon_tick(0,0); weapon_tick(PAD_LEFT,PAD_LEFT);
        assert(player_state.equipped_magic==expected && player_state.charging_magic==expected && mg_id==expected);
        assert(player_state.magic_gauge==0 && player_state.magic_gauge_delay==14 && player_state.mp_now==9 && player_state.power_gauge==4000);
        prior=mg_loads; weapon_tick(PAD_LEFT,0); assert(mg_loads==prior);
    }
    spell_levels[0][1]=2; assert(KF4Quick_GetMagicSlot(1)==5);
    weapon_tick(0,0); weapon_tick(PAD_LEFT,PAD_LEFT); assert(player_state.equipped_magic==5);
    spell_levels[0][2]=0; weapon_tick(0,0); weapon_tick(PAD_LEFT,PAD_LEFT); assert(player_state.equipped_magic==1);
    spell_levels[0][2]=1; magic_chord(7,PAD_R2); assert(last_sound==0 && KF4Quick_GetMagicCount()==2);
    prior=mg_loads;
    map_load_state.step=MAP_LOAD_STEP_WAIT_FOR_CHUNK; weapon_tick(PAD_LEFT,PAD_LEFT); assert(mg_loads==prior);
    map_load_state.step=MAP_LOAD_STEP_WAIT_FOR_SET_UP; map_load_state.file_handle=-1;
    weapon_tick(0,0); weapon_tick(PAD_LEFT,PAD_LEFT); assert(mg_loads==prior+1);
    prior=mg_loads; weapon_tick(PAD_LEFT|PAD_R1,PAD_LEFT); assert(mg_loads==prior);
    KF4Quick_ResetSession(); player_state.equipped_magic=0;
    magic_chord(4,PAD_L2); /* stale level must fail */ assert(last_sound==3);
    magic_chord(5,PAD_L2); assert(last_sound==0 && KF4Quick_GetMagicCount()==1);
    weapon_tick(0,0); weapon_tick(PAD_LEFT,PAD_LEFT); assert(player_state.equipped_magic==5);
    /* Native manual equip replaces the active family, even after levelling. */
    player_state.equipped_magic=13;
    assert(KF4Quick_GetMagicSlot(0)==13);
    magic_chord(1,PAD_L2); assert(last_sound==0 && KF4Quick_GetMagicCount()==2);
    prior=mg_loads;
    game_status.magic_to_cast=1; weapon_tick(PAD_LEFT,PAD_LEFT); assert(mg_loads==prior);
    game_status.magic_to_cast=0; weapon_tick(0,0); assert(mg_loads==prior);
    file_locked=1; weapon_tick(PAD_LEFT,PAD_LEFT); assert(mg_loads==prior);
    file_locked=0; weapon_tick(0,0); assert(mg_loads==prior);
    sound_load_queue.bgm_load_pending=1; weapon_tick(PAD_LEFT,PAD_LEFT); assert(mg_loads==prior);
    sound_load_queue.bgm_load_pending=0; weapon_tick(0,0); assert(mg_loads==prior);
    weapon_tick(PAD_LEFT,PAD_LEFT); assert(mg_loads==prior+1 && player_state.equipped_magic==1);
    puts("PASS: magic family slots, level-up, native bank loads, gauge and MP preservation, parked map, no repeat, equip-menu chord, manual equip and load vetoes");
}
int main(void) {
    report.type_and_length=3;pad_state.type=PAD_MODE_ANALOG;clean_game();item_list_cursor[0]=&cursor;owned_list_current[0]=&visible_cursor;
    report.left_stick_x=report.left_stick_y=128;
    test_menu();test_cycle();test_use();test_weapons();test_parked_map();test_magic();return 0;
}
