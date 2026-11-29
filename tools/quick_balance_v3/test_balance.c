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
static void expect(int extra,int w,int m,int percent) {
    int load,wc,mc;KF4QuickBalance_Get(extra,&load,&wc,&mc);
    assert(wc==w&&mc==m&&load==percent);
}
static void test_thresholds(void) {
    int i,load,w,m,base,tactical,power,magic,n,weight,level,per;
    setup();
    for(i=1;i<=99;++i){player_state.level=i;assert(KF4Quick_SlotWeight()==((i*105+99)/100<8?8:(i*105+99)/100));}
    assert(KF4Quick_SlotWeight()==104);
    item_name_defs[151].weight_tenths_of_pound=274;expect(0,3,3,49);
    item_name_defs[151].weight_tenths_of_pound=275;expect(0,2,2,50);
    item_name_defs[151].weight_tenths_of_pound=439;expect(0,2,2,79);
    item_name_defs[151].weight_tenths_of_pound=440;expect(0,1,2,80);
    item_name_defs[151].weight_tenths_of_pound=522;expect(0,1,2,94);
    item_name_defs[151].weight_tenths_of_pound=523;expect(0,1,1,95);
    item_name_defs[151].weight_tenths_of_pound=336;expect(0,2,2,61);
    for(i=1;i<=8;++i)own(i);
    for(n=0;n<=8;++n) {
        if(n)assert(KF4QuickUI_Assign(2,n-1,n));
        KF4Quick_RefreshWeight();assert(player_state.weight==336+n*104);
        if(n==2)expect(0,2,2,72);
        if(n==4)expect(0,1,2,83);
        if(n==8)expect(0,1,1,105);
    }
    item_counts.bytes[1]=0;KF4Quick_RefreshWeight();assert(player_state.weight==1168);
    assert(KF4QuickUI_Remove(2,0));assert(player_state.weight==1064);
    for(i=1;i<=7;++i)assert(KF4QuickUI_Remove(2,0));
    assert(player_state.weight==336);
    /* Cross-check exact threshold decisions against independent double math. */
    for(power=20;power<=256;power+=7)for(magic=20;magic<=255;magic+=13)for(level=1;level<=99;level+=14) {
        double bp=(power>100?80:power-20)/8.0,bm=(magic>100?80:magic-20)/8.0,r;
        player_state.power_base=power;player_state.magic_base=magic;player_state.level=level;
        base=(int)((f32)(power*3+80)*KILOGRAMS_TO_POUNDS);tactical=base<400?400:base>550?550:base;
        player_state.max_weight=base;per=KF4Quick_SlotWeight();
        for(weight=0;weight<700;weight+=11){
            item_name_defs[151].weight_tenths_of_pound=weight;
            KF4QuickBalance_Get(1,&load,&w,&m);
            r=100.0*weight/tactical+100.0*per/base;
            if(weight+per>base)assert(w==1&&m==1);
            else { /* epsilon handles exact rational equality in double reference */
                assert(w==(r<40+bp-1e-9?3:r<70+bp-1e-9?2:1));
                assert(m==(r<40+bm-1e-9?3:r<85+bm-1e-9?2:1));
            }
            assert(load==(int)(r+1e-9));
        }
    }
    puts("PASS: all 99 levels, exact threshold boundaries, base-stat caps, 8-slot weight and depletion, 330752 capacity reference cases");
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
        expected=retail_weight();KF4Quick_RefreshWeight();assert(player_state.weight==expected+104);
        KF4Quick_RefreshWeight();assert(player_state.weight==expected+104);
        for(k=0;k<6;++k)player_state.ailment_defence[k]=(u16)((i*160+j+k*12345)%65536);
        KF4Test_RecomputeStats();assert(player_state.weight==expected+104);
        for(k=0;k<6;++k) {
            unsigned int a=(i*160+j+k*12345)%65536;
            assert(player_state.ailment_defence[k]==(a>100?100:a));
        }
        KF4Test_RecomputeStats();assert(player_state.weight==expected+104);
    }
    equip_test(ITEM_WEAPON_INDEX(ITEM_ANCIENT_SWORD));
    player_state.equipment[EQUIP_SHIELD]=ITEM_WORN_INDEX(ITEM_ANCIENT_SHIELD);
    player_state.equipment[EQUIP_HELM]=ITEM_WORN_INDEX(ITEM_ANCIENT_HELMET);
    player_state.equipment[EQUIP_ARMOR]=ITEM_WORN_INDEX(ITEM_ANCIENT_ARMOR);
    player_state.equipment[EQUIP_GAUNTLET]=ITEM_WORN_INDEX(ITEM_ANCIENT_GLOVES);
    player_state.equipment[EQUIP_BOOT]=ITEM_WORN_INDEX(ITEM_ANCIENT_GREAVES);
    player_state.equipment[EQUIP_BRACELET]=ITEM_WORN_INDEX(ITEM_FEATHER_BRACELET);
    expected=retail_weight();KF4Quick_RefreshWeight();assert(player_state.weight==expected+104);
    KF4Test_RecomputeStats();assert(player_state.weight==expected+104);
    assert(KF4QuickUI_Remove(2,0));KF4Test_RecomputeStats();assert(player_state.weight==expected);
    puts("PASS: 11200 native equipment combinations, Ancient Set, Feather Bracelet, glove modifiers, no double weight");
    puts("PASS: actual Player_RecomputeStats body, surcharge after native modifiers, all six clamps, repeated rebuilds and removal");
}
static void test_locked(void) {
    int before,w,m,load,i;
    setup();
    item_name_defs[151].weight_tenths_of_pound=300;item_name_defs[152].weight_tenths_of_pound=330;item_name_defs[153].weight_tenths_of_pound=320;
    assert(KF4QuickUI_Assign(0,1,152)&&KF4QuickUI_Assign(0,2,153));
    assert(KF4QuickUI_Assign(1,1,2)&&KF4QuickUI_Assign(1,2,3));
    expect(0,2,2,60);assert(!KF4QuickUI_Locked(0,0)&&!KF4QuickUI_Locked(0,1)&&KF4QuickUI_Locked(0,2));
    assert(KF4QuickUI_Locked(1,2));
    weapon_tick(0,0);weapon_tick(PAD_RIGHT,PAD_RIGHT);assert(player_state.weapon==2);
    weapon_tick(0,0);weapon_tick(PAD_RIGHT,PAD_RIGHT);assert(player_state.weapon==1);
    weapon_tick(0,0);weapon_tick(PAD_LEFT,PAD_LEFT);assert(player_state.equipped_magic==4);
    weapon_tick(0,0);weapon_tick(PAD_LEFT,PAD_LEFT);assert(player_state.equipped_magic==1);
    /* Active outside the allowed prefix stays active until switched away. */
    equip_test(3);assert(KF4QuickUI_Active(0)==2&&!KF4QuickUI_Locked(0,2)&&KF4QuickUI_Locked(0,1));
    weapon_tick(0,0);weapon_tick(PAD_RIGHT,PAD_RIGHT);assert(player_state.weapon==1);
    assert(KF4QuickUI_Locked(0,2));
    for(i=1;i<=8;++i){own(i);assert(KF4QuickUI_Assign(2,i-1,i));}
    before=loads;weapon_tick(0,0);weapon_tick(PAD_RIGHT,PAD_RIGHT);assert(loads==before);
    before=mg_loads;weapon_tick(0,0);weapon_tick(PAD_LEFT,PAD_LEFT);assert(mg_loads==before);
    assert(KF4QuickUI_Count(0)==3&&KF4QuickUI_Count(1)==3);
    for(i=0;i<8;++i)assert(KF4QuickUI_Remove(2,0));
    item_name_defs[152].weight_tenths_of_pound=0;item_name_defs[153].weight_tenths_of_pound=0;item_name_defs[151].weight_tenths_of_pound=0;
    expect(0,3,3,0);assert(!KF4QuickUI_Locked(0,2)&&!KF4QuickUI_Locked(1,2));
    weapon_tick(0,0);weapon_tick(PAD_RIGHT,PAD_RIGHT);assert(player_state.weapon==2);
    /* Physical overload wins even if tactical load is low. */
    player_state.max_weight=1;item_name_defs[152].weight_tenths_of_pound=2;
    KF4QuickBalance_Get(0,&load,&w,&m);assert(w==1&&m==1);
    /* Heavy reserve can reduce capacity but cannot add to real weight. */
    player_state.max_weight=1869;item_name_defs[153].weight_tenths_of_pound=600;
    KF4Quick_RefreshWeight();assert(player_state.weight==2);expect(0,1,1,109);
    assert(KF4QuickUI_Remove(0,2));expect(0,3,3,0);
    puts("PASS: locked slot cycling, active retention, automatic unlock, overload, heaviest assigned weapon, editable locked slots");
}
int main(void){test_thresholds();test_equipment();test_locked();return 0;}
