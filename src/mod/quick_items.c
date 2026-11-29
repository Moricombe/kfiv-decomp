/* KF IV Enhanced: session-only item, weapon and magic rings. Retail owns
 * item use, casting, inventory, scripting and sounds/effects. */
#include "common.h"
#include "core/game.h"
#include "input/pad.h"
#include "player/player.h"
#include "player/magic_ladder.h"
#include "effect/effect.h"
#include "item/item.h"
#include "save/save_state.h"
#include "gfx/screen.h"
#include "sound/sound_game.h"
#include "ui/menu_screens.h"
#include "ui/menu_draw.h"
extern int File_IsLocked(void);
#include "map/map.h"
#include "entity/entity.h"
#include "gfx/packet.h"
#include "sound/sound.h"
#include "player/held_weapon.h"
#include "player/player_update.h"

extern void KF4Run_ResetPlayer(void);
extern int KF4Dash_IsActive(void);

#define QUICK_ITEM_SLOTS 8
/* 30 consecutive player updates; keep the tested gesture unchanged. */
#define QUICK_HOLD_TICKS 30
static u8 quick_slots[QUICK_ITEM_SLOTS];
#define QUICK_WEAPON_SLOTS 3
/* Absolute item IDs (150 is the native empty hand). Current weapon is
 * included in the ring; manual equip replaces the former active entry
 * if the new weapon is not already in the ring. */
static u8 weapon_slots[QUICK_WEAPON_SLOTS];
static u8 weapon_count, weapon_selected;
#define QUICK_MAGIC_SLOTS 3
/* Family numbers 1..30, not level-specific effect IDs. */
static u8 magic_slots[QUICK_MAGIC_SLOTS], magic_count, magic_selected;
static u8 quick_count, quick_selected, down_ticks;
static u32 down_frame;
extern u32 frame_counter;
/* Retail MenuPad emits a short directional step on RELEASE, not press. */
static u8 menu_chord;

int KF4Quick_GetSlot(int slot) {
    return slot >= 0 && slot < quick_count ? quick_slots[slot] : 0;
}
int KF4Quick_GetCount(void) { return quick_count; }
int KF4Quick_GetSelected(void) { return quick_selected; }
void KF4Quick_CancelGesture(void) { down_ticks=0; }
void KF4Quick_ResetSession(void) {
    int i;
    for (i=0;i<QUICK_ITEM_SLOTS;++i) quick_slots[i]=0;
    quick_count=quick_selected=menu_chord=0;
    for (i=0;i<QUICK_WEAPON_SLOTS;++i) weapon_slots[i]=0;
    weapon_count=weapon_selected=0;
    KF4Quick_CancelGesture();
    KF4Run_ResetPlayer();
    for (i=0;i<QUICK_MAGIC_SLOTS;++i) magic_slots[i]=0;
    magic_count=magic_selected=0;
}
static int usable_item(int id) {
    return id > 0 && id < ITEM_WEAPON_FIRST &&
        !(id >= ITEM_ARROW && id <= ITEM_WIDDAS_ARROW) &&
        item_counts.bytes[id] != 0 && (item_level_defs[id].state & 1) &&
        !(item_common_defs[id].flags & 1);
}
/* Balance v3. All weights are tenths of the displayed pound. Native
 * accessory modifiers affect equipment only, never the quick-item surcharge. */
static int clamp_int(int value,int low,int high) {
    return value<low?low:value>high?high:value;
}
int KF4Quick_SlotWeight(void) {
    int w=(clamp_int(player_state.level,1,99)*105+99)/100;
    return w<8?8:w;
}
static int equipment_weight(int weapon) {
    int i,w,ww;
    ww=item_name_defs[weapon].weight_tenths_of_pound;
    w=ww;
    for(i=EQUIP_SHIELD;i<=EQUIP_BOOT;++i)
        w+=item_name_defs[player_state.equipment[i]+ITEM_WORN_FIRST].weight_tenths_of_pound;
    if(weapon==ITEM_ANCIENT_SWORD &&
       player_state.equipment[EQUIP_SHIELD]==ITEM_WORN_INDEX(ITEM_ANCIENT_SHIELD) &&
       player_state.equipment[EQUIP_HELM]==ITEM_WORN_INDEX(ITEM_ANCIENT_HELMET) &&
       player_state.equipment[EQUIP_ARMOR]==ITEM_WORN_INDEX(ITEM_ANCIENT_ARMOR) &&
       player_state.equipment[EQUIP_GAUNTLET]==ITEM_WORN_INDEX(ITEM_ANCIENT_GLOVES) &&
       player_state.equipment[EQUIP_BOOT]==ITEM_WORN_INDEX(ITEM_ANCIENT_GREAVES)) w/=3;
    for(i=EQUIP_RING;i<=EQUIP_AMULET;++i)
        w+=item_name_defs[player_state.equipment[i]+ITEM_WORN_FIRST].weight_tenths_of_pound;
    if(player_state.equipment[EQUIP_GAUNTLET]==ITEM_WORN_INDEX(ITEM_SACRED_GLOVES)) w-=ww/4;
    if(player_state.equipment[EQUIP_GAUNTLET]==ITEM_WORN_INDEX(ITEM_BONE_HANDS)) w+=ww;
    if(player_state.equipment[EQUIP_GAUNTLET]==ITEM_WORN_INDEX(ITEM_LORD_MYUS_GLOVES)) w-=ww/4;
    if(player_state.equipment[EQUIP_BRACELET]==ITEM_WORN_INDEX(ITEM_FEATHER_BRACELET)) w=w*3/4;
    return w;
}
/* Final six native clamps moved out of the fixed retail slot to make room
 * for the hook. Called once after the native stat rebuild resets weight. */
void KF4Quick_FinalizeStats(void) {
    int i;
    for(i=0;i<6;++i) {
        if(player_state.ailment_defence[i]>100) player_state.ailment_defence[i]=100;
    }
    player_state.weight+=quick_count*KF4Quick_SlotWeight();
}
void KF4Quick_RefreshWeight(void) {
    player_state.weight=equipment_weight(player_state.weapon+ITEM_WEAPON_FIRST)+quick_count*KF4Quick_SlotWeight();
}
static int valid_pad(const PadReport *p) {
    return p != NULL && p->status == 0 && (p->type_and_length & 15) >= 1;
}

/* Only a Down chord in an item list is reserved. Adding appends to the
 * compact list; removing deletes the current quick selection (even if its
 * stock is exhausted). The current selection is not changed by append. */
static int append_item(int id) {
    int i;
    if (!usable_item(id) || quick_count>=QUICK_ITEM_SLOTS) return 0;
    for (i=0;i<quick_count;++i) if (quick_slots[i]==id) return 0;
    quick_slots[quick_count++]=(u8)id;
    KF4Quick_RefreshWeight();
    return 1;
}
static int remove_selected(void) {
    int i;
    if (!quick_count) return 0;
    for (i=quick_selected;i+1<quick_count;++i) quick_slots[i]=quick_slots[i+1];
    quick_slots[--quick_count]=0;
    if (quick_selected>=quick_count) quick_selected=0;
    KF4Quick_RefreshWeight();
    return 1;
}

static int weapon_available(int id) {
    return id==ITEM_WEAPON_FIRST ||
        (id>ITEM_WEAPON_FIRST && id<ITEM_WORN_FIRST &&
         item_counts.bytes[id]!=0 && (item_level_defs[id].state&1));
}
static void weapon_sync(void) {
    int i, id=player_state.weapon+ITEM_WEAPON_FIRST;
    if (id>=ITEM_WORN_FIRST || !weapon_count || weapon_count>QUICK_WEAPON_SLOTS || weapon_selected>=weapon_count) return;
    for (i=0;i<weapon_count;++i) {
        if (weapon_slots[i]==id) { weapon_selected=i; return; }
    }
    weapon_slots[weapon_selected]=(u8)id;
}
/* Use the worst equipment configuration among owned assigned weapons,
 * with the current shield retained for the estimate. Native bow/shield
 * transitions can only reduce the carried shield weight. Reserve weapons
 * do not add their own full weight to the real character weight. */
static void balance(int extra,int *load,int *wc,int *mc) {
    int i,w,actual,worst,base,tactical,q,p,m;
    s64 num,den;
    weapon_sync();
    actual=worst=equipment_weight(player_state.weapon+ITEM_WEAPON_FIRST);
    for(i=0;i<weapon_count && i<QUICK_WEAPON_SLOTS;++i) {
        if(!weapon_available(weapon_slots[i])) continue;
        w=equipment_weight(weapon_slots[i]);
        if(w>worst) worst=w;
    }
    base=(int)((f32)(clamp_int(player_state.power_base,0,999)*3+80)*KILOGRAMS_TO_POUNDS);
    tactical=clamp_int(base,400,550);
    q=clamp_int(quick_count+extra,0,QUICK_ITEM_SLOTS)*KF4Quick_SlotWeight();
    p=clamp_int(player_state.power_base-20,0,80);
    m=clamp_int(player_state.magic_base-20,0,80);
    /* Exact thresholds, in eighths of a percentage point. No float rounding
     * at the 40/70/85 percent boundaries. */
    den=(s64)base*tactical;
    num=((s64)worst*base+(s64)q*tactical)*800;
    *load=(int)(num/(den*8));
    if(actual+q>player_state.max_weight) { *wc=*mc=1; return; }
    *wc=num<(320+p)*den?3:num<(560+p)*den?2:1;
    *mc=num<(320+m)*den?3:num<(680+m)*den?2:1;
}
void KF4QuickBalance_Get(int extra,int *load,int *wc,int *mc) {
    balance(extra,load,wc,mc);
}
static int allowed_slot(int slot,int active,int cap) {
    if(slot==active) return 1;
    if(active<0) return slot<cap;
    return slot-(slot>active)<cap-1;
}
int KF4Quick_GetWeaponCount(void) { return weapon_count?weapon_count:1; }
int KF4Quick_GetWeaponSlot(int slot) {
    weapon_sync();
    if (slot<0 || slot>=QUICK_WEAPON_SLOTS || slot>=KF4Quick_GetWeaponCount()) return 0;
    return weapon_count?weapon_slots[slot]:player_state.weapon+ITEM_WEAPON_FIRST;
}
static int append_weapon(int id) {
    int i, current=player_state.weapon+ITEM_WEAPON_FIRST;
    if (id<=ITEM_WEAPON_FIRST || !weapon_available(id) ||
        current>=ITEM_WORN_FIRST || id==current) return 0;
    weapon_sync();
    if (!weapon_count) { weapon_slots[0]=(u8)current; weapon_count=1; weapon_selected=0; }
    if (weapon_count>=QUICK_WEAPON_SLOTS) return 0;
    for (i=0;i<weapon_count;++i) if (weapon_slots[i]==id) return 0;
    weapon_slots[weapon_count++]=(u8)id;
    return 1;
}
static int remove_weapon(int id) {
    int i;
    if (weapon_count>QUICK_WEAPON_SLOTS || (weapon_count && weapon_selected>=weapon_count)) return 0;
    weapon_sync();
    for (i=0;i<weapon_count;++i) if (weapon_slots[i]==id) break;
    if (i==weapon_count || i==weapon_selected) return 0;
    if (i<weapon_selected) --weapon_selected;
    for (;i+1<weapon_count;++i) weapon_slots[i]=weapon_slots[i+1];
    weapon_slots[--weapon_count]=0;
    return 1;
}

/* Native spell families: 6 schools x 5 spells x 3 levels. */
static int magic_family(int id) { return id>=1 && id<=90 ? (id-1)/3+1 : 0; }
static int magic_id(int family) {
    int index, level, id;
    if (family<1 || family>30) return 0;
    index=family-1;
    level=spell_levels[index/5][index%5];
    if (level<1 || level>3) return 0;
    id=index*3+level;
    return fx_table[id].item_menu_magic==0 ? id : 0;
}
static void magic_sync(void) {
    int i, family=magic_family(player_state.equipped_magic);
    if (magic_count>QUICK_MAGIC_SLOTS || (magic_count && magic_selected>=magic_count)) return;
    if (!family || !magic_count) return;
    for (i=0;i<magic_count;++i) if (magic_slots[i]==family) { magic_selected=i; return; }
    magic_slots[magic_selected]=family;
}
int KF4Quick_GetMagicCount(void) { return magic_count?magic_count:(player_state.equipped_magic!=0); }
int KF4Quick_GetMagicSlot(int slot) {
    magic_sync();
    if (slot<0 || slot>=QUICK_MAGIC_SLOTS || slot>=KF4Quick_GetMagicCount()) return 0;
    return magic_count?magic_id(magic_slots[slot]):player_state.equipped_magic;
}
static int append_magic(int id) {
    int i, family=magic_family(id), current=magic_family(player_state.equipped_magic);
    if (!family || magic_id(family)!=id || family==current) return 0;
    magic_sync();
    if (!magic_count && current) { magic_slots[0]=current; magic_count=1; magic_selected=0; }
    if (magic_count>=QUICK_MAGIC_SLOTS) return 0;
    for (i=0;i<magic_count;++i) if (magic_slots[i]==family) return 0;
    magic_slots[magic_count++]=family;
    return 1;
}
static int remove_magic(int id) {
    int i, family=magic_family(id);
    if (!family || family==magic_family(player_state.equipped_magic) || magic_count>QUICK_MAGIC_SLOTS || (magic_count && magic_selected>=magic_count)) return 0;
    magic_sync();
    for (i=0;i<magic_count;++i) if (magic_slots[i]==family) break;
    if (i==magic_count) return 0;
    if (i<magic_selected) --magic_selected;
    for (;i+1<magic_count;++i) magic_slots[i]=magic_slots[i+1];
    magic_slots[--magic_count]=0;
    if (magic_selected>=magic_count) magic_selected=0;
    return 1;
}
/* Consume full press/release of the temporary equip-menu chord. */
int KF4Quick_MagicMenu(MenuItem *cursor, int locked) {
    PadReport *report=Pad_GetReport(0,0);
    u16 dir, mod;
    if (!valid_pad(report)) { menu_chord=0; return 0; }
    dir=report->held&PAD_DIRECTIONS;
    mod=report->held&(PAD_L2|PAD_R2);
    if (menu_chord) {
        if (!dir) menu_chord=0;
        menu_buttons=0; return 1;
    }
    if (locked || !cursor || cursor->group!=MENU_ITEM_GROUP_SPELL || dir!=PAD_RIGHT || !mod) return 0;
    menu_chord=1; menu_buttons=0;
    if (!(report->pressed&PAD_RIGHT) || (report->pressed&~(PAD_RIGHT|PAD_L2|PAD_R2))) return 1;
    if (mod==PAD_L2 || mod==PAD_R2)
        Sound_PlayMenu((mod==PAD_L2?append_magic(cursor->item_number):remove_magic(cursor->item_number))?0:3);
    return 1;
}

/* Consume the full physical chord, including native release/repeat. */
static int menu_chord_consumed(MenuItem *cursor, s32 locked, int visible) {
    PadReport *report=Pad_GetReport(0,0);
    u16 modifiers, directions, direction;
    int result;
    KF4Quick_CancelGesture();
    if (!valid_pad(report)) { menu_chord=0; return 0; }
    directions=report->held & PAD_DIRECTIONS;
    modifiers=report->held & (PAD_L2|PAD_R2);
    if (menu_chord && !directions) {
        menu_chord=0;
        menu_buttons=0;
        return 1;
    }
    if (locked) {
        if (menu_chord) { menu_buttons=0; return 1; }
        return 0;
    }
    direction=PAD_DOWN;
    if (visible && cursor!=NULL && cursor->item_number>=ITEM_WEAPON_FIRST &&
        cursor->item_number<ITEM_WORN_FIRST && directions==PAD_LEFT) direction=PAD_LEFT;
    if (!modifiers || directions!=direction) {
        if (menu_chord) { menu_buttons=0; return 1; }
        return 0;
    }
    menu_chord=1;
    menu_buttons=0;
    if (!(report->pressed & direction) ||
        (report->pressed & ~(direction|PAD_L2|PAD_R2))) return 1;
    if (direction==PAD_LEFT) {
        if (modifiers==PAD_L2 || modifiers==PAD_R2) {
            result=modifiers==PAD_L2?append_weapon(cursor->item_number):remove_weapon(cursor->item_number);
            Sound_PlayMenu(result?0:3);
        }
    } else if (modifiers==PAD_R2) {
        Sound_PlayMenu(remove_selected()?0:3);
    } else if (modifiers==PAD_L2) {
        Sound_PlayMenu(cursor!=NULL && append_item(cursor->item_number)?0:3);
    }
    return 1;
}

s32 KF4Quick_MoveItemCursor(HandlerContext *context, s32 locked) {
    if (menu_chord_consumed(item_list_cursor[0],locked,0)) return 0;
    return Menu_MoveItemListCursor(context,locked);
}

/* The separate Inventory/Visible Item list uses its own native cursor. */
s32 KF4Quick_MoveVisibleCursor(HandlerContext *context,
                               s32 (*move)(HandlerContext *)) {
    if (menu_chord_consumed(owned_list_current[0],
                           !menu_input_enabled || visible_item_state!=1,1)) return 0;
    return move(context);
}

/* Keep native shortcut semantics when no prepared items exist. With a
 * prepared list the existing remappable Item use action selects only that
 * item, never falling through to a different item or magic on failure. */
static void stock_shortcut(void) {
    if (player_state.shortcut!=0 && player_state.death_timer==0 &&
        !(game_status.bit2||game_status.bit3||game_status.bit4)) {
        switch (player_state.shortcut_type) {
        case SHORTCUT_TYPE_ITEM:
            if (item_counts.bytes[player_state.shortcut]!=0) {
                game_status.item_to_use=player_state.shortcut;
                game_status.bit6=TRUE;
            }
            break;
        case SHORTCUT_TYPE_MAGIC:
            if (player_state.magic_gauge>=5000 && player_state.mp_now>=fx_table[player_state.shortcut].mp_cost)
                Player_CastMagic(player_state.shortcut);
            break;
        }
    }
}
static int quick_allowed(void) {
    return pad_state.type!=PAD_MODE_NONE && game_status.player_control &&
        game_status.movement_input_enabled && !(game_status.update_hold_flags&1) &&
        !game_status.paused && !game_status.bit12 && !game_status.bit2 && !game_status.bit3 &&
        !game_status.bit4 && !game_status.bit6 && !game_status.bit8 && !game_status.bit9 &&
        !game_status.bit14 && !game_status.save_requested && !game_status.item_use_cooldown &&
        !player_state.death_timer && player_state.hp_now && !(u16)player_state.timed_flags[1] &&
        !PLAYER_IS_ON_LADDER(&player_state) && !KF4Dash_IsActive() && screen_fade.step==0;
}

/* Down is the item gesture; Left and Right are handled before Player_Update.
 * Short press cycles on release. A long press resets exactly once and
 * cannot also cycle on release. Cancellation never queues an action. */
void KF4Quick_Update(u16 pressed) {
    PadReport *report;
    u16 edge, directions;
    int id;
    menu_chord=0;
    if (pressed) {
        KF4Quick_CancelGesture();
        if (!(pressed&(PAD_SQUARE|PAD_TRIANGLE|PAD_CROSS|PAD_CIRCLE)) && (pressed&PAD_SELECT)) {
            if (!quick_count) stock_shortcut();
            else if (quick_allowed()) {
                report=Pad_GetReport(0,0);
                if (valid_pad(report) && !(report->held&PAD_START)) {
                    id=quick_slots[quick_selected];
                    if (usable_item(id)) {
                        game_status.item_to_use=id;
                        game_status.bit6=TRUE;
                    } else Sound_PlayMenu(3);
                }
            }
        }
        return;
    }
    if (!quick_count || !quick_allowed()) { KF4Quick_CancelGesture(); return; }
    report=Pad_GetReport(0,0);
    if (!valid_pad(report) || (report->held&PAD_START)) { KF4Quick_CancelGesture(); return; }
    edge=pad_state.pressed & report->pressed;
    directions=report->held & PAD_DIRECTIONS;
    /* Retail PadState adds synthetic directions from the left stick when
     * the physical D-pad is released. Trust the report for held/release;
     * only a physical edge also present in PadState may start a gesture. */
    if ((report->pressed&~PAD_DOWN) ||
        ((report->pressed&PAD_DOWN) && !(edge&PAD_DOWN)) ||
        (directions && directions!=PAD_DOWN)) {
        KF4Quick_CancelGesture(); return;
    }
    if (down_ticks && frame_counter-down_frame!=1U) KF4Quick_CancelGesture();
    if (edge==PAD_DOWN && directions==PAD_DOWN) {
        down_ticks=1;
    } else if (down_ticks && directions==PAD_DOWN) {
        if (down_ticks<QUICK_HOLD_TICKS) {
            if (++down_ticks==QUICK_HOLD_TICKS) {
                quick_selected=0;
                Sound_PlayMenu(1);
            }
        }
    } else if (down_ticks && !directions) {
        if (down_ticks<QUICK_HOLD_TICKS && quick_count>1) {
            if (++quick_selected>=quick_count) quick_selected=0;
            Sound_PlayMenu(1);
        }
        KF4Quick_CancelGesture();
    }
    down_frame=frame_counter;
}

/* This runs before the retail Player_Update snapshots the weapon definition,
 * after GameLoop_Run has submitted the previous frame's packet chain.
 * Never load while a file/map/entity/sound job owns the shared buffers.
 * No pending request: a rejected press must be repeated by the player. */
/* A nonzero code identifies the first failing original gate. */
static int weapon_switch_veto(void) {
    if (!quick_allowed()) return 1;
    if (game_status.bit13 || game_status.magic_to_cast) return 2;
    if (player_state.item_action_step!=PLAYER_ITEM_ACTION_IDLE || player_state.frames_since_item_action<2) return 3;
    if (PLAYER_IS_AIRBORNE(&player_state) || recent_damage_frames) return 4;
    if (player_state.weapon>=ITEM_WORN_FIRST-ITEM_WEAPON_FIRST || loaded_held_weapon!=player_state.weapon) return 5;
    /* Step 5 is a parked, fully read neighbour map, not an active read.
     * MapLoad_ReadChunk closes the file and unlocks before entering it.
     * Keep all other map steps blocked; never interrupt a committed entry. */
    if (map_load_committed ||
        (map_load_state.step!=MAP_LOAD_STEP_IDLE &&
         (map_load_state.step!=MAP_LOAD_STEP_WAIT_FOR_SET_UP || map_load_state.file_handle!=-1))) return 6;
    if (File_IsLocked()) return 7;
    if (EntityPool_IsLoading()) return 8;
    if (sound_load_queue.step || sound_load_queue.bgm_load_pending || sound_load_queue.map_bank_load_pending ||
        sound_load_queue.entity_bank_load_pending || sound_load_queue.pending_map_slot || sound_load_queue.next_map_slot) return 9;
    return 0;
}
static void cycle_weapon(void) {
    PadReport *report;
    int i, next, id, old_kind, load, wc, mc;
    PlayerItemDef *def;
    report=Pad_GetReport(0,0);
    /* Ignore synthetic stick directions (not a physical Right press). */
    if (!valid_pad(report) || !(report->pressed&PAD_RIGHT)) return;
    if (weapon_count<2 || weapon_count>QUICK_WEAPON_SLOTS || weapon_selected>=weapon_count) return;
    if (weapon_switch_veto()) return;
    if (report->held!=PAD_RIGHT || report->pressed!=PAD_RIGHT || !(pad_state.pressed&PAD_RIGHT)) return;
    weapon_sync();
    balance(0,&load,&wc,&mc);
    for (i=1;i<weapon_count;++i) {
        next=(weapon_selected+i)%weapon_count;
        id=weapon_slots[next];
        if (!allowed_slot(next,weapon_selected,wc) || !weapon_available(id)) continue;
        /* Finish any DMA referencing the old model before overwriting it. */
        Packet_WaitForSend();
        old_kind=weapon_defs[player_state.weapon].action_handler_index;
        player_state.weapon=(u8)(id-ITEM_WEAPON_FIRST);
        def=&weapon_defs[player_state.weapon];
        /* Same shield rules as Menu_UpdateEquip. A removed shield stays
         * owned; switching back does not automatically re-equip it. */
        if (def->action_handler_index!=0 || old_kind==2)
            player_state.equipment[EQUIP_SHIELD]=ITEM_WORN_INDEX(ITEM_SHIELD_NONE);
        player_state.power_gauge=0;
        if (def->action_handler_index!=2) {
            if (def->first_magic_id!=0xFFFF) {
                player_state.magic_gauge=0;
                player_state.charging_magic=def->first_magic_id;
            } else if (def->second_magic_id!=0xFFFF && weapon_level_records[player_state.weapon].level_index+1==3) {
                player_state.magic_gauge=0;
                player_state.charging_magic=def->second_magic_id;
            }
        }
        Player_RecomputeStats();
        if (player_state.hp_now>player_state.hp_max) player_state.hp_now=player_state.hp_max;
        if (player_state.mp_now>player_state.mp_max) player_state.mp_now=player_state.mp_max;
        Player_LoadArmModels();
        weapon_selected=next;
        KF4Quick_CancelGesture();
        Sound_PlayMenu(1);
        return;
    }
    Sound_PlayMenu(3);
}
static void cycle_magic(void) {
    PadReport *report=Pad_GetReport(0,0);
    int i, next, id, load, wc, mc, current=magic_family(player_state.equipped_magic);
    if (!valid_pad(report) || report->held!=PAD_LEFT || report->pressed!=PAD_LEFT || !(pad_state.pressed&PAD_LEFT)) return;
    if (!magic_count || magic_count>QUICK_MAGIC_SLOTS || magic_selected>=magic_count || weapon_switch_veto()) return;
    magic_sync();
    balance(0,&load,&wc,&mc);
    for (i=current?1:0;i<magic_count;++i) {
        next=current?(magic_selected+i)%magic_count:i;
        id=magic_id(magic_slots[next]);
        if (!allowed_slot(next,current?magic_selected:-1,mc) || !id || magic_family(id)==current) continue;
        Packet_WaitForSend();
        player_state.equipped_magic=id;
        player_state.charging_magic=id;
        player_state.magic_gauge=0;
        /* Keep the native refill delay. No casting and no MP cost here. */
        Sound_LoadMgBank(id);
        magic_selected=next;
        KF4Quick_CancelGesture();
        Sound_PlayMenu(1);
        return;
    }
    if(magic_count>1) Sound_PlayMenu(3);
}
void KF4Quick_PlayerUpdate(void) {
    if (pad_state.pressed&PAD_RIGHT) cycle_weapon();
    if (pad_state.pressed&PAD_LEFT) cycle_magic();
    Player_Update();
}

/* Assignment screen API. Compact rings, no equipment/model changes here. */
#include "quick_slots.h"
int KF4QuickUI_Limit(int tab) {
    return tab==KF4_Q_ITEMS?QUICK_ITEM_SLOTS:
        (tab==KF4_Q_WEAPONS||tab==KF4_Q_MAGIC)?3:0;
}
int KF4QuickUI_Count(int tab) {
    if (tab==KF4_Q_ITEMS) return quick_count;
    if (tab==KF4_Q_WEAPONS) { weapon_sync(); return KF4Quick_GetWeaponCount(); }
    if (tab==KF4_Q_MAGIC) { magic_sync(); return KF4Quick_GetMagicCount(); }
    return 0;
}
int KF4QuickUI_Id(int tab,int slot) {
    if (slot<0 || slot>=KF4QuickUI_Count(tab)) return 0;
    if (tab==KF4_Q_ITEMS) return quick_slots[slot];
    if (tab==KF4_Q_WEAPONS) return KF4Quick_GetWeaponSlot(slot);
    if (tab==KF4_Q_MAGIC) return magic_count?magic_slots[slot]:magic_family(player_state.equipped_magic);
    return 0;
}
int KF4QuickUI_Active(int tab) {
    if (tab==KF4_Q_ITEMS) return quick_count?quick_selected:-1;
    if (tab==KF4_Q_WEAPONS) { weapon_sync(); return weapon_count?weapon_selected:0; }
    if (tab==KF4_Q_MAGIC) {
        magic_sync();
        return magic_family(player_state.equipped_magic)?(magic_count?magic_selected:0):-1;
    }
    return -1;
}
int KF4QuickUI_Locked(int tab,int slot) {
    int load,wc,mc;
    if(tab==KF4_Q_ITEMS || slot<0 || slot>=KF4QuickUI_Count(tab)) return 0;
    balance(0,&load,&wc,&mc);
    return !allowed_slot(slot,KF4QuickUI_Active(tab),tab==KF4_Q_WEAPONS?wc:mc);
}
int KF4QuickUI_Available(int tab,int id) {
    if (tab==KF4_Q_ITEMS) return usable_item(id);
    if (tab==KF4_Q_WEAPONS) return id>ITEM_WEAPON_FIRST && weapon_available(id);
    if (tab==KF4_Q_MAGIC) return magic_id(id)!=0;
    return 0;
}
int KF4QuickUI_NameId(int tab,int id) {
    int n;
    if (tab!=KF4_Q_MAGIC) return id;
    if (id<1 || id>30) return 0;
    n=magic_id(id);
    return n?n:(id-1)*3+1;
}
/* Always materialise the native active slot before an edit that needs it. */
static void ui_materialize(int tab) {
    if (tab==KF4_Q_WEAPONS && !weapon_count) {
        weapon_slots[0]=(u8)(player_state.weapon+ITEM_WEAPON_FIRST);
        weapon_count=1; weapon_selected=0;
    } else if (tab==KF4_Q_MAGIC && !magic_count && magic_family(player_state.equipped_magic)) {
        magic_slots[0]=(u8)magic_family(player_state.equipped_magic);
        magic_count=1; magic_selected=0;
    }
}
static u8 *ui_ring(int tab) {
    return tab==KF4_Q_ITEMS?quick_slots:tab==KF4_Q_WEAPONS?weapon_slots:magic_slots;
}
static u8 *ui_count(int tab) {
    return tab==KF4_Q_ITEMS?&quick_count:tab==KF4_Q_WEAPONS?&weapon_count:&magic_count;
}
static u8 *ui_selected(int tab) {
    return tab==KF4_Q_ITEMS?&quick_selected:tab==KF4_Q_WEAPONS?&weapon_selected:&magic_selected;
}
int KF4QuickUI_Assign(int tab,int slot,int id) {
    int i,n=KF4QuickUI_Count(tab),active=KF4QuickUI_Active(tab);
    if (slot<0 || slot>n || slot>=KF4QuickUI_Limit(tab) || !KF4QuickUI_Available(tab,id)) return 0;
    if (tab!=KF4_Q_ITEMS && slot==active) return 0;
    for (i=0;i<n;++i) if (KF4QuickUI_Id(tab,i)==id) return 0;
    ui_materialize(tab);
    ui_ring(tab)[slot]=(u8)id;
    if (slot==n) ++*ui_count(tab);
    if(tab==KF4_Q_ITEMS) KF4Quick_RefreshWeight();
    return 1;
}
int KF4QuickUI_Remove(int tab,int slot) {
    int i,n=KF4QuickUI_Count(tab),active=KF4QuickUI_Active(tab);
    u8 *ring,*count,*selected;
    if (slot<0 || slot>=n || (tab!=KF4_Q_ITEMS && slot==active)) return 0;
    ui_materialize(tab); ring=ui_ring(tab); count=ui_count(tab); selected=ui_selected(tab);
    for (i=slot;i+1<n;++i) ring[i]=ring[i+1];
    ring[--*count]=0;
    if (slot<*selected) --*selected;
    if (*selected>=*count) *selected=0;
    if(tab==KF4_Q_ITEMS) KF4Quick_RefreshWeight();
    return 1;
}
int KF4QuickUI_Move(int tab,int from,int to) {
    int i,n=KF4QuickUI_Count(tab),active=KF4QuickUI_Active(tab);
    u8 id,*ring,*selected;
    if (from<0 || to<0 || from>=n || to>=n || from==to) return 0;
    ui_materialize(tab); ring=ui_ring(tab); selected=ui_selected(tab); id=ring[from];
    if (from<to) for (i=from;i<to;++i) ring[i]=ring[i+1];
    else for (i=from;i>to;--i) ring[i]=ring[i-1];
    ring[to]=id;
    if (active==from) *selected=(u8)to;
    else if (from<active && active<=to) --*selected;
    else if (to<=active && active<from) ++*selected;
    return 1;
}
