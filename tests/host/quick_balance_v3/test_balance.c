#define main quick_old_main
#include "../quick_items_v1/test_quick.c"
#undef main
#include "quick_slots.h"
/* Weight statements copied verbatim from the pre-balance Player_RecomputeStats. */
static int retail_weight(void) {
    int saved=player_state.weight,result;
    player_state.weight = item_name_defs[player_state.weapon + ITEM_WEAPON_FIRST].weight_tenths_of_pound;
    player_state.weight += item_name_defs[player_state.equipment[EQUIP_SHIELD] + ITEM_WORN_FIRST].weight_tenths_of_pound;
    player_state.weight += item_name_defs[player_state.equipment[EQUIP_HELM] + ITEM_WORN_FIRST].weight_tenths_of_pound;
    player_state.weight += item_name_defs[player_state.equipment[EQUIP_ARMOR] + ITEM_WORN_FIRST].weight_tenths_of_pound;
    player_state.weight += item_name_defs[player_state.equipment[EQUIP_GAUNTLET] + ITEM_WORN_FIRST].weight_tenths_of_pound;
    player_state.weight += item_name_defs[player_state.equipment[EQUIP_BOOT] + ITEM_WORN_FIRST].weight_tenths_of_pound;
    if (PLAYER_WEARS_ANCIENT_SET(&player_state)) {
        player_state.weight /= 3;
    }
    player_state.weight += item_name_defs[player_state.equipment[EQUIP_RING] + ITEM_WORN_FIRST].weight_tenths_of_pound;
    player_state.weight += item_name_defs[player_state.equipment[EQUIP_BRACELET] + ITEM_WORN_FIRST].weight_tenths_of_pound;
    player_state.weight += item_name_defs[player_state.equipment[EQUIP_AMULET] + ITEM_WORN_FIRST].weight_tenths_of_pound;
    if (player_state.equipment[EQUIP_GAUNTLET] == ITEM_WORN_INDEX(ITEM_SACRED_GLOVES)) {
        s32 item_weight = item_name_defs[player_state.weapon + ITEM_WEAPON_FIRST].weight_tenths_of_pound;

        player_state.weight -= item_weight / 4;
    }
    if (player_state.equipment[EQUIP_GAUNTLET] == ITEM_WORN_INDEX(ITEM_BONE_HANDS)) {
        player_state.weight += item_name_defs[player_state.weapon + ITEM_WEAPON_FIRST].weight_tenths_of_pound;
    }
    if (player_state.equipment[EQUIP_GAUNTLET] == ITEM_WORN_INDEX(ITEM_LORD_MYUS_GLOVES)) {
        s32 item_weight = item_name_defs[player_state.weapon + ITEM_WEAPON_FIRST].weight_tenths_of_pound;

        player_state.weight -= item_weight / 4;
    }
    if (player_state.equipment[EQUIP_BRACELET] == ITEM_WORN_INDEX(ITEM_FEATHER_BRACELET)) {
        player_state.weight = player_state.weight * 3 / 4;
    }
    result=player_state.weight;player_state.weight=saved;return result;
}
static void setup(void) {
    KF4Quick_ResetSession();memset(&player_state,0,sizeof(player_state));clean_game();
    memset(item_name_defs,0,sizeof(item_name_defs));memset(&map_load_state,0,sizeof(map_load_state));
    memset(weapon_defs,0,sizeof(weapon_defs));memset(&sound_load_queue,0,sizeof(sound_load_queue));
    memset(item_counts.bytes,0,sizeof(item_counts.bytes));memset(item_level_defs,0,sizeof(item_level_defs));
    memset(spell_levels,0,sizeof(spell_levels));memset(fx_table,0,sizeof(fx_table));
    report.type_and_length=3;pad_state.type=PAD_MODE_ANALOG;player_state.hp_max=999;player_state.mp_max=999;
    equip_test(1);own(151);own(152);own(153);own(154);
    player_state.frames_since_item_action=5;player_state.power_base=256;player_state.magic_base=255;
    player_state.max_weight=1869;player_state.level=99;
    spell_levels[0][0]=spell_levels[0][1]=spell_levels[0][2]=1;player_state.equipped_magic=1;
}
/* Only unrelated stat contributions are stubbed; weight arithmetic and
 * the hook in Player_RecomputeStats are compiled from the game source. */
extern void KF4Test_RecomputeStats(void);
void Player_SumWornBonuses(void) {}
void Player_AddWornItemValues(u16 *totals,u32 index) {(void)totals;(void)index;}
static void test_equipment(void) {
    int i,j,k,expected;
    setup();own(1);assert(KF4QuickUI_Assign(2,0,1));
    for(i=0;i<380;++i)item_name_defs[i].weight_tenths_of_pound=(i*17+13)%563;
    for(i=0;i<70;++i)for(j=0;j<160;++j) {
        equip_test(i);player_state.equipment[EQUIP_SHIELD]=j;
        player_state.equipment[EQUIP_HELM]=(j*3)%160;player_state.equipment[EQUIP_ARMOR]=(j*7)%160;
        player_state.equipment[EQUIP_GAUNTLET]=j;player_state.equipment[EQUIP_BOOT]=(j*11)%160;
        player_state.equipment[EQUIP_RING]=(j*13)%160;player_state.equipment[EQUIP_BRACELET]=(j*17)%160;
        player_state.equipment[EQUIP_AMULET]=(j*19)%160;
        expected=retail_weight();
        for(k=0;k<6;++k)player_state.ailment_defence[k]=(u16)((i*160+j+k*12345)%65536);
        KF4Test_RecomputeStats();assert(player_state.weight==expected);
        for(k=0;k<6;++k) {
            unsigned int a=(i*160+j+k*12345)%65536;
            assert(player_state.ailment_defence[k]==(a>100?100:a));
        }
        KF4Test_RecomputeStats();assert(player_state.weight==expected);
    }
    equip_test(ITEM_WEAPON_INDEX(ITEM_ANCIENT_SWORD));
    player_state.equipment[EQUIP_SHIELD]=ITEM_WORN_INDEX(ITEM_ANCIENT_SHIELD);
    player_state.equipment[EQUIP_HELM]=ITEM_WORN_INDEX(ITEM_ANCIENT_HELMET);
    player_state.equipment[EQUIP_ARMOR]=ITEM_WORN_INDEX(ITEM_ANCIENT_ARMOR);
    player_state.equipment[EQUIP_GAUNTLET]=ITEM_WORN_INDEX(ITEM_ANCIENT_GLOVES);
    player_state.equipment[EQUIP_BOOT]=ITEM_WORN_INDEX(ITEM_ANCIENT_GREAVES);
    player_state.equipment[EQUIP_BRACELET]=ITEM_WORN_INDEX(ITEM_FEATHER_BRACELET);
    expected=retail_weight();
    KF4Test_RecomputeStats();assert(player_state.weight==expected);
    assert(KF4QuickUI_Remove(2,0));KF4Test_RecomputeStats();assert(player_state.weight==expected);
    puts("PASS: 11200 native equipment combinations, Ancient Set, Feather Bracelet, glove modifiers, no double weight");
    puts("PASS: actual Player_RecomputeStats body, native weight without quick surcharge, all six clamps, repeated rebuilds and removal");
}
static void test_qol(void) {
    int i, pass, before;
    setup();
    item_name_defs[151].weight_tenths_of_pound=300;
    item_name_defs[152].weight_tenths_of_pound=330;
    item_name_defs[153].weight_tenths_of_pound=600;
    assert(KF4QuickUI_Assign(0,1,152)&&KF4QuickUI_Assign(0,2,153));
    assert(KF4QuickUI_Assign(1,1,2)&&KF4QuickUI_Assign(1,2,3));
    player_state.weight=300;
    for(i=1;i<=8;++i){own(i);assert(KF4QuickUI_Assign(2,i-1,i));assert(player_state.weight==300);}
    assert(KF4QuickUI_Move(2,0,7)&&player_state.weight==300);
    for(pass=0;pass<2;++pass) {
        player_state.max_weight=pass?1:1869;
        player_state.power_base=pass?20:256;player_state.magic_base=pass?20:255;
        for(i=0;i<3;++i) {
            before=loads;weapon_tick(0,0);weapon_tick(PAD_RIGHT,PAD_RIGHT);
            assert(loads==before+1&&player_state.weapon==(i+1)%3+1);
            before=mg_loads;weapon_tick(0,0);weapon_tick(PAD_LEFT,PAD_LEFT);
            assert(mg_loads==before+1&&player_state.equipped_magic==((i+1)%3)*3+1);
        }
    }
    assert(KF4QuickUI_Count(0)==3&&KF4QuickUI_Count(1)==3&&KF4QuickUI_Count(2)==8);
    for(i=0;i<8;++i){assert(KF4QuickUI_Remove(2,0));assert(player_state.weight==300);}
    puts("PASS: all assigned slots cycle regardless of weight and attributes; assignment and removal never change weight");
}
int main(void){test_equipment();test_qol();return 0;}
