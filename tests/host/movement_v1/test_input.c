#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "analog.c"
PadState pad_state;
PadReport fake_report;
PlayerState player_state;
GameStatus game_status;
ScreenFade screen_fade;
u32 frame_counter;
static int resets, menus, changes, dash_sounds, deny_sounds, quick_cancels;
int Sound_PlayMenu(int value) { assert(value==3); ++deny_sounds; return 1; }
int Sound_PlayCommon(int value) { assert(value==0x22); ++dash_sounds; return 1; }
void KF4Quick_CancelGesture(void) { ++quick_cancels; }
void GameLoop_OpenRequestedMenu(void) { ++menus; }
void MapChange_RunToEnd(void) { ++changes; }
void Player_ResetForNewGame(void) { ++resets; }
u16 step_left_button=PAD_L1, attack_button=PAD_R1, magic_button=PAD_R2,
    action_button=PAD_CROSS, menu_button=PAD_CIRCLE, shortcut_button=PAD_SQUARE;
PadReport *Pad_GetReport(int port,int slot) {(void)port;(void)slot;return &fake_report;}
static void setup(void) {
    memset(&fake_report,0,sizeof fake_report); memset(&pad_state,0,sizeof pad_state);
    pad_state.type=PAD_MODE_ANALOG; fake_report.type_and_length=0x73;
    fake_report.left_stick_x=fake_report.left_stick_y=128;
    fake_report.right_stick_x=fake_report.right_stick_y=128;
    drove_view=0; run_mode=0; run_unit=0.0f; kf4_run_button=PAD_L3;
    dash_cancel(); dash_recovery=0; frame_counter=0; screen_fade.step=0; dash_sounds=deny_sounds=0;
    memset(&player_state,0,sizeof player_state);
    player_state.hp_now=100; player_state.max_weight=100;
    player_state.power=20; player_state.power_gauge=5000;
    memset(&game_status,0,sizeof game_status);
    game_status.player_control=game_status.movement_input_enabled=1;
    player_state.running=player_state.ladder=player_state.death_timer=0;
    player_state.timed_flags[1]=0;
}
static u16 expected(u16 raw) {
    u16 out=0;
    if(raw&PAD_R1)out|=PAD_SQUARE;
    if(raw&PAD_R2)out|=PAD_TRIANGLE;
    if(raw&PAD_CROSS)out|=PAD_CROSS;
    if(raw&PAD_CIRCLE)out|=PAD_CIRCLE;
    if(raw&PAD_SQUARE)out|=PAD_SELECT;
    return out;
}
/* Real Attack_HitPlayer body with mock downstream effects. This does not
 * claim host structs have the EE layout; the original EE headers and
 * relocation verifier are independently exercised at compile/build time. */
typedef int s32;
typedef struct { int flags; } Entity;
typedef struct { int element_strengths[9]; } EntityParamsUnk240PartUnk00;
typedef struct {
    Entity *owner;
    int player_hit_cooldown, landed_on_player, mp_damage, knockback, ailment_chances;
    EntityParamsUnk240PartUnk00 strengths;
} Unk1B1470Request;
typedef struct { int is_magic_shot; } Unk1B1470Extra;
#define ENTITY_FLAG_RAISE_ATTACK_WEIGHT 1
#define ENTITY_FLAG_RAISE_RANGED_WEIGHT 2
#define EQUIP_BOOT 1
#define UNK1B1470_REQUEST_UNIT(r) ((r)->knockback)
#define UNK1B1470_UNIT_KNOCKBACK 1
static Entity entity_pool[1][2];
static Entity *entity_pool_slots=entity_pool[0]+2;
static int strength_calls, damage_calls, ailment_calls, knock_calls, tilt_calls, wear_calls, ladder_calls;
static void Attack_GetEffectiveStrengths(EntityParamsUnk240PartUnk00 *a, Unk1B1470Request *r, Unk1B1470Extra *e) {(void)e; *a=r->strengths;}
static int Attack_StrengthDamageToPlayer(int a,int b,int c) {(void)a;(void)b;(void)c;++strength_calls;return 1;}
static void Player_TakeDamage(int n) {++damage_calls;player_state.hp_now-=n;}
static void Attack_RollPlayerAilments(void *a) {(void)a;++ailment_calls;}
static void Player_KnockBackFromHit(Unk1B1470Request *r,int n) {(void)r;(void)n;++knock_calls;}
static void Player_TiltViewFromHit(int n) {(void)n;++tilt_calls;}
static void Attack_WearArmorFromHit(int n,Unk1B1470Request *r) {(void)n;(void)r;++wear_calls;}
static void Ladder_CancelApproach(void) {++ladder_calls;}
#include "attack_hit_player.inc"
static void hit_regression(void) {
    Unk1B1470Request req; Unk1B1470Extra extra;
    int t, h, shot, calls, hp;
    setup(); player_state.mp_now=100;
    memset(&req,0,sizeof req); memset(&extra,0,sizeof extra);
    req.owner=entity_pool[0]; req.mp_damage=5; req.knockback=1;
    fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_L1;
    h=KF4Analog_Held(pad_state.held);
    calls=0;
    for(t=0;t<7;++t) {
        if(t) {++frame_counter; h=KF4Analog_Held(pad_state.held);}
        assert(KF4Analog_Move(h,12,1.2f,1.2f,1));
        KF4Analog_Apply(h,12,0.03f,0.03f);
        for(shot=0;shot<2;++shot) {
            extra.is_magic_shot=shot; req.landed_on_player=0;
            Attack_HitPlayer(&req,&extra);
            if(t>=4) ++calls;
            assert(req.landed_on_player==(t>=4));
            assert(strength_calls==9*calls && damage_calls==calls && ailment_calls==calls &&
                knock_calls==calls && tilt_calls==calls && wear_calls==calls && ladder_calls==calls);
            assert(player_state.hp_now==100-9*calls && player_state.mp_now==100-5*calls);
        }
        if(t==0) {
            /* Direct non-attack damage never passes through this gate. */
            hp=player_state.hp_now; Player_TakeDamage(3); assert(player_state.hp_now==hp-3);
            player_state.hp_now=hp; --damage_calls;
        }
        fake_report.pressed=pad_state.pressed=0;
    }
    ++frame_counter; req.player_hit_cooldown=1; req.landed_on_player=0;
    Attack_HitPlayer(&req,&extra); assert(!req.landed_on_player && damage_calls==calls);
    assert(entity_pool[0]->flags==3); /* retail attacker bookkeeping retained */
    puts("Dash hit handler: actual C body; no HP/MP, ailment, knockback, tilt, wear or ladder cancellation on evaded hits; normal hit effects restored OK");
}
int main(void) {
    unsigned i; u16 h;
    for(i=0;i<65536u;i++) {
        setup(); fake_report.held=fake_report.pressed=(u16)i;
        pad_state.held=pad_state.pressed=(u16)i;
        assert(KF4Analog_Held(pad_state.held)==expected((u16)i));
        assert(KF4Analog_Pressed(pad_state.pressed)==expected((u16)i));
        assert(pad_state.held==(u16)i && pad_state.pressed==(u16)i);
    }
    setup(); fake_report.left_stick_x=255; fake_report.right_stick_y=0;
    pad_state.held=pad_state.pressed=PAD_R2|PAD_UP;
    h=KF4Analog_Held(pad_state.held);
    assert(h==(PAD_R1|PAD_L2)); assert(KF4Analog_Pressed(pad_state.pressed)==0);
    setup(); fake_report.held=fake_report.pressed=PAD_R1|PAD_R2|PAD_L1|PAD_SQUARE;
    pad_state.held=pad_state.pressed=fake_report.held;
    fake_report.left_stick_y=0; fake_report.right_stick_x=255;
    h=KF4Analog_Held(pad_state.held);
    assert(h==(PAD_UP|PAD_RIGHT|PAD_SQUARE|PAD_TRIANGLE|PAD_SELECT));
    assert(KF4Analog_LadderHeld(h)==(h&~PAD_RIGHT));
    assert(KF4Analog_Pressed(pad_state.pressed)==(PAD_SQUARE|PAD_TRIANGLE|PAD_SELECT));
    setup(); attack_button=PAD_UP; fake_report.held=fake_report.pressed=PAD_UP;
    pad_state.held=pad_state.pressed=PAD_UP; assert(KF4Analog_Held(pad_state.held)==PAD_SQUARE);
    assert(KF4Analog_Pressed(pad_state.pressed)==PAD_SQUARE);
    setup(); fake_report.left_stick_y=0; pad_state.held=pad_state.pressed=PAD_UP;
    assert(KF4Analog_Held(pad_state.held)==PAD_UP); assert(KF4Analog_Pressed(pad_state.pressed)==0);
    setup(); attack_button=PAD_R1;
    fake_report.right_stick_x=255; h=KF4Analog_Held(0);
    KF4Analog_Apply(h,1.0f,0.02f,0.03f);assert(fabsf(player_state.turn_speed-0.04f)<0.000001f);
    KF4Analog_SetSetting(SET_X_SPEED,500);KF4Analog_Apply(h,1.0f,0.02f,0.03f);
    assert(fabsf(player_state.turn_speed-0.1f)<0.000001f);
    KF4Analog_Apply(0,1.0f,0.02f,0.03f);assert(player_state.turn_speed==0.0f);
    setup();fake_report.right_stick_y=1;h=KF4Analog_Held(0);assert(h==PAD_L2);
    KF4Analog_Apply(h,1.0f,0.02f,0.03f);assert(fabsf(player_state.look_speed-0.06f)<0.000001f);
    KF4Analog_SetSetting(SET_INVERT,1);h=KF4Analog_Held(0);assert(h==PAD_R2);
    KF4Analog_SetSetting(SET_Y_SPEED,50);KF4Analog_Apply(h,1.0f,0.02f,0.03f);
    assert(fabsf(player_state.look_speed+0.015f)<0.000001f);
    player_state.levelling=1;player_state.look_speed=0.012f;
    KF4Analog_Apply(h,1.0f,0.02f,0.03f);assert(player_state.look_speed==0.012f);
    player_state.levelling=0;KF4Analog_Apply(h,1.0f,0.0f,0.0f);assert(player_state.look_speed==0.0f);
    /* Real gameplay entry point, with retail speed fields reused every frame. */
    {
        AnalogStick v; int j, k;
        const f32 tops[]={12.0f,19.2f,8.0f,6.0f};
        const f32 rates[]={1.2f,0.8f,1.2f,1.2f};
        const f32 losses[]={1.2f,0.6f,1.2f,1.2f};
        assert(KF4Analog_GetSetting(SET_ACCEL)==200 && KF4Analog_GetSetting(SET_DECEL)==200);
        for(k=0;k<4;k++) {
            for(j=0;j<2;j++) {
                setup(); player_state.strafe_speed=player_state.walk_speed=0.0f;
                fake_report.left_stick_x=j?255:128; fake_report.left_stick_y=1;
                h=KF4Analog_Held(0);
                assert(KF4Analog_Move(h,tops[k],rates[k],losses[k],1)==1);
                v=movement_decode(player_state.strafe_speed,player_state.walk_speed);
                assert(fabsf(hypotf(v.x,v.y)-2*rates[k])<0.00002f);
                for(i=0;i<100;i++) {
                    KF4Analog_Move(h,tops[k],rates[k],losses[k],1);
                    v=movement_decode(player_state.strafe_speed,player_state.walk_speed);
                    assert(hypotf(v.x,v.y)<=tops[k]+0.00002f);
                }
                assert(fabsf(hypotf(v.x,v.y)-tops[k])<0.00002f);
                fake_report.left_stick_x=fake_report.left_stick_y=128; h=KF4Analog_Held(0);
                KF4Analog_Move(h,tops[k],rates[k],losses[k],1);
                v=movement_decode(player_state.strafe_speed,player_state.walk_speed);
                assert(fabsf(hypotf(v.x,v.y)-(tops[k]-2*losses[k]))<0.00002f);
                for(i=0;i<100;i++) KF4Analog_Move(h,tops[k],rates[k],losses[k],1);
                assert(player_state.strafe_speed==0.0f && player_state.walk_speed==0.0f);
            }
        }
        setup(); fake_report.left_stick_y=1; h=KF4Analog_Held(0);
        KF4Analog_SetSetting(SET_ACCEL,50); KF4Analog_SetSetting(SET_DECEL,400);
        KF4Analog_Move(h,12,1.2f,1.2f,1); assert(fabsf(player_state.walk_speed-0.6f)<0.00001f);
        player_state.walk_speed=12.0f; fake_report.left_stick_y=255; h=KF4Analog_Held(0);
        KF4Analog_Move(h,12,1.2f,1.2f,1); assert(fabsf(player_state.walk_speed-7.2f)<0.00001f);
        KF4Analog_Move(h,12,1.2f,1.2f,1); KF4Analog_Move(h,12,1.2f,1.2f,1);
        assert(player_state.walk_speed==0.0f);
        KF4Analog_Move(h,12,1.2f,1.2f,1); assert(fabsf(player_state.walk_speed+0.6f)<0.00001f);
        /* Stock fallback must not mutate fields. An explicit zero speed cap stops. */
        assert(KF4Analog_Move(h,12,1.2f,1.2f,0)==0);assert(fabsf(player_state.walk_speed+0.6f)<0.00001f);
        assert(KF4Analog_Move(h,0,1.2f,1.2f,1)==1);assert(player_state.walk_speed==0.0f);
        fake_report.left_stick_x=255; h=KF4Analog_Held(0);
        KF4Analog_Move(h & (u16)~PAD_R1,12,1.2f,1.2f,1);assert(player_state.strafe_speed==0.0f);
        pad_state.type=PAD_MODE_NONE;h=KF4Analog_Held(0);assert(KF4Analog_Move(h,12,1.2f,1.2f,1)==0);
        KF4Analog_SetSetting(SET_ACCEL,200); KF4Analog_SetSetting(SET_DECEL,200);
        puts("Movement: walk/run/water caps, radial gain/loss, reversal, blocked axes and stock fallback OK");
    }
    /* Actual input entry point: toggle only on physical L3 edges and
     * only while playable; hold/release/repress, neutral, threshold and
     * diagonal speed; no L1 run or synthetic action edges. */
    setup(); fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_L3;
    assert(KF4Analog_Held(pad_state.held)==0 && run_mode==1);
    assert(KF4Analog_Pressed(pad_state.pressed)==0);
    fake_report.pressed=pad_state.pressed=0;
    fake_report.left_stick_y=1;
    h=KF4Analog_Held(pad_state.held); assert((h&PAD_L3) && run_mode==1);
    fake_report.held=pad_state.held=0;
    assert(KF4Analog_Held(0)&PAD_L3);
    fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_L3;
    assert(!(KF4Analog_Held(pad_state.held)&PAD_L3) && run_mode==0);
    fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_L1;
    assert(!(KF4Analog_Held(pad_state.held)&PAD_L3));
    assert(KF4Analog_Pressed(pad_state.pressed)==0);
    setup(); run_mode=1; game_status.paused=1;
    fake_report.left_stick_y=1; fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_L3;
    assert(!(KF4Analog_Held(pad_state.held)&PAD_L3) && run_mode==1);
    game_status.paused=0; game_status.movement_input_enabled=0;
    assert(!(KF4Analog_Held(pad_state.held)&PAD_L3) && run_mode==1);
    game_status.movement_input_enabled=1; player_state.ladder=1;
    assert(!(KF4Analog_Held(pad_state.held)&PAD_L3) && run_mode==1);
    player_state.ladder=0; player_state.death_timer=1;
    assert(!(KF4Analog_Held(pad_state.held)&PAD_L3) && run_mode==1);
    player_state.death_timer=0; game_status.bit6=1;
    assert(!(KF4Analog_Held(pad_state.held)&PAD_L3) && run_mode==1);
    game_status.bit6=0; game_status.update_hold_flags=1;
    assert(!(KF4Analog_Held(pad_state.held)&PAD_L3) && run_mode==1);
    game_status.update_hold_flags=0; attack_button=PAD_L3;
    h=KF4Analog_Held(pad_state.held);
    assert((h&PAD_SQUARE) && !(h&PAD_L3) && run_mode==0);
    assert(KF4Analog_Pressed(pad_state.pressed)==PAD_SQUARE); attack_button=PAD_R1;
    setup(); fake_report.left_stick_y=1;
    fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_L3|PAD_START;
    assert(!(KF4Analog_Held(pad_state.held)&PAD_L3) && run_mode==0);
    fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_L3|PAD_CIRCLE;
    assert(!(KF4Analog_Held(pad_state.held)&PAD_L3) && run_mode==0);
    fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_L3;
    pad_state.type=PAD_MODE_DIGITAL;
    assert(!(KF4Analog_Held(pad_state.held)&PAD_L3) && run_mode==0);
    pad_state.type=PAD_MODE_NONE;
    assert(KF4Analog_Held(pad_state.held)==0 && run_mode==0);
    run_mode=1; KF4Run_ResetPlayer(); assert(run_mode==0 && run_unit==0.0f && resets==1);
    /* All eleven remaps, including buttons formerly used for other actions.
     * Swap the old owner to L3 to retain a valid layout. Raw edges only. */
    {
        static const u16 legal[]={PAD_L1,PAD_L2,PAD_R1,PAD_R2,PAD_CROSS,PAD_SQUARE,
            PAD_TRIANGLE,PAD_CIRCLE,PAD_SELECT,PAD_L3,PAD_R3};
        u16 *owners[]={&attack_button,&magic_button,&step_left_button,&action_button,&shortcut_button,&menu_button};
        unsigned i,j;
        for(i=0;i<sizeof(legal)/sizeof(legal[0]);++i) {
            setup(); kf4_run_button=legal[i];
            for(j=0;j<6;++j) if(*owners[j]==legal[i]) *owners[j]=PAD_L3;
            fake_report.left_stick_y=1;
            pad_state.pressed=pad_state.held=legal[i];
            assert(!(KF4Analog_Held(pad_state.held)&PAD_L3) && !run_mode);
            fake_report.held=fake_report.pressed=legal[i];
            assert((KF4Analog_Held(pad_state.held)&PAD_L3) && run_mode && !dash_ticks);
            assert(!KF4Analog_Pressed(pad_state.pressed));
            fake_report.pressed=pad_state.pressed=0;
            assert((KF4Analog_Held(pad_state.held)&PAD_L3) && run_mode);
            fake_report.pressed=pad_state.pressed=legal[i];
            assert(!(KF4Analog_Held(pad_state.held)&PAD_L3) && !run_mode);
            attack_button=PAD_R1;magic_button=PAD_R2;step_left_button=PAD_L1;
            action_button=PAD_CROSS;shortcut_button=PAD_SQUARE;menu_button=PAD_CIRCLE;
        }
        setup(); kf4_run_button=PAD_START;
        fake_report.pressed=pad_state.pressed=PAD_START;
        assert(!KF4Analog_Held(0) && !run_mode);
        setup(); kf4_run_button=PAD_UP;
        fake_report.pressed=pad_state.pressed=PAD_UP;
        assert(!KF4Analog_Held(0) && !run_mode);
        puts("Controls v4: all 11 Run remaps, physical-edge isolation, reserved buttons and no duplicate action OK");
    }
    /* Check every possible stick position for three deadzones and both
     * run modes. The retail flag is simulated as accepted or refused. */
    {
        int x,y,d,mode; f32 m,wanted,actual,top,raw,ref; AnalogStick v;
        unsigned long count=0;
        for(d=0;d<=30;d+=15) {
            KF4Analog_SetSetting(SET_LS_DZ,d);
            for(mode=0;mode<2;mode++) for(x=0;x<256;x++) for(y=0;y<256;y++) {
                setup(); run_mode=(u8)mode;
                fake_report.left_stick_x=(u8)x; fake_report.left_stick_y=(u8)y;
                h=KF4Analog_Held(0); m=hypotf(left.x,left.y); if(m>1)m=1;
                raw=hypotf(((f32)x-128)/127,((f32)y-128)/127);
                ref=(raw-d/100.0f)/(1-d/100.0f);
                if(ref>1)ref=1;
                if(ref<0)ref=0;
                assert(fabsf(m-ref)<0.000002f);
                if(fabsf(ref-0.99f)>0.000002f)
                    assert(!!(h&PAD_L3)==(mode && ref>=0.99f));
                assert(!(KF4Analog_Pressed(0)&PAD_L3));
                player_state.running=!!(h&PAD_L3);
                top=player_state.running?19.2f:12.0f;
                player_state.strafe_speed=player_state.walk_speed=0;
                assert(KF4Analog_Move(h,top,100,100,1));
                v=movement_decode(player_state.strafe_speed,player_state.walk_speed);
                actual=hypotf(v.x,v.y); wanted=12.0f*m;
                if(player_state.running) wanted+=7.2f*(m-0.99f)/(1.0f-0.99f);
                assert(fabsf(actual-wanted)<0.0001f);
                player_state.running=0; player_state.strafe_speed=player_state.walk_speed=0;
                KF4Analog_Move(h,12,100,100,1);
                v=movement_decode(player_state.strafe_speed,player_state.walk_speed);
                assert(fabsf(hypotf(v.x,v.y)-12*m)<0.0001f); ++count;
            }
        }
        KF4Analog_SetSetting(SET_LS_DZ,15);
        printf("Run toggle: %lu radial stick/deadzone/mode cases, retail veto, L3 edges, blocked states, reset and binding isolation OK\n",count);
    }
    /* Exact 99% threshold and full-range speed were checked above. Exercise
     * dash through the same Held -> Move -> Apply order as Player_Move. */
    {
        int dir,t; f32 x,z,m,c,sn,expected_x,expected_z,dist,dx,dz; AnalogStick v;
        for(dir=0;dir<9;++dir) {
            setup();
            fake_report.left_stick_x=(u8)(128+(dir%3-1)*127);
            fake_report.left_stick_y=(u8)(128+(dir/3-1)*127);
            fake_report.right_stick_x=255;
            fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=step_left_button;
            run_mode=1;
            h=KF4Analog_Held(pad_state.held);
            assert(dash_ticks==7 && !(h&PAD_L3) && !dash_sounds);
            x=dash_dir.x; z=dash_dir.y;
            if(dir==4) assert(x==0 && z==-1);
            else {
                m=hypotf((f32)(dir%3-1),(f32)(dir/3-1));
                assert(fabsf(x-(dir%3-1)/m)<0.00001f);
                assert(fabsf(z+(dir/3-1)/m)<0.00001f);
            }
            dist=dx=dz=0;
            for(t=0;t<7;++t) {
                expected_x=x*(t==6?18.0f:39.0f); expected_z=z*(t==6?18.0f:39.0f);
                if(t) h=KF4Analog_Held(pad_state.held);
                assert(!(h&PAD_L3));
                assert(KF4Analog_Move(h,12,1.2f,1.2f,1));
                KF4Analog_Apply(h,12,0.03f,0.03f);
                player_state.rotation.y+=player_state.turn_speed;
                v=movement_decode(player_state.strafe_speed,player_state.walk_speed);
                c=cosf(player_state.rotation.y); sn=sinf(player_state.rotation.y);
                assert(fabsf(c*v.x+sn*v.y-expected_x)<0.0001f);
                assert(fabsf(c*v.y-sn*v.x-expected_z)<0.0001f);
                dx+=c*v.x+sn*v.y; dz+=c*v.y-sn*v.x;
                dist+=hypotf(v.x,v.y);
                assert(dash_ticks==6-t && dash_sounds==1 && player_state.power_gauge==3800);
                pad_state.pressed=fake_report.pressed=0;
                fake_report.left_stick_x=1; fake_report.left_stick_y=255;
            }
            assert(fabsf(dist-252.0f)<0.001f);
            assert(fabsf(dx-x*252.0f)<0.001f && fabsf(dz-z*252.0f)<0.001f);
            fake_report.left_stick_x=fake_report.left_stick_y=128;
            h=KF4Analog_Held(pad_state.held);
            assert(!dash_ticks && !dash_moved && !player_state.strafe_speed && !player_state.walk_speed);
            KF4Analog_Move(h,12,1.2f,1.2f,1); KF4Analog_Apply(h,12,0.03f,0.03f);
            assert(!dash_ticks && !player_state.walk_speed && !player_state.strafe_speed && dash_sounds==1);
            /* No restart until 12 actual recovery status ticks elapse. */
            pad_state.pressed=fake_report.pressed=step_left_button;
            for(t=0;t<DASH_RECOVERY_TICKS;++t) {
                h=KF4Analog_Held(pad_state.held);
                assert(!dash_ticks && dash_recovery==DASH_RECOVERY_TICKS-t);
                KF4Dash_UpdatePowerGauge(0,0);
                assert(player_state.power_gauge==3800 && dash_sounds==1);
                pad_state.pressed=fake_report.pressed=0;
            }
            assert(!dash_recovery);
            /* A fresh physical edge after completion produces a new sound. */
            pad_state.pressed=fake_report.pressed=step_left_button;
            h=KF4Analog_Held(pad_state.held);
            assert(dash_ticks==DASH_TICKS && dash_sounds==1);
            assert(KF4Analog_Move(h,12,1.2f,1.2f,1));
            KF4Analog_Apply(h,12,0.03f,0.03f);
            assert(dash_sounds==2 && player_state.power_gauge==2600);
        }
        /* Exact controller threshold around 99%, with the default DZ. */
        setup(); run_mode=1;
        KF4Analog_SetSetting(SET_LS_DZ,15);
        fake_report.left_stick_y=253; assert(!(KF4Analog_Held(0)&PAD_L3));
        fake_report.left_stick_y=254; assert(KF4Analog_Held(0)&PAD_L3);
        fake_report.left_stick_y=255; assert(KF4Analog_Held(0)&PAD_L3);
        /* Surface cap is the retail cap, not a hard-coded 12. Repeated
         * edges during the active dash do not restart its timer. */
        for(t=0;t<3;++t) {
            f32 top=(t==0?12.0f:t==1?8.0f:6.0f);
            setup(); player_state.rotation.y=2.9f;
            fake_report.left_stick_x=255; fake_report.left_stick_y=1;
            fake_report.right_stick_x=255;
            fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=step_left_button;
            h=KF4Analog_Held(pad_state.held);
            KF4Analog_Move(h,top,1.2f,1.2f,1); KF4Analog_Apply(h,top,0.03f,0.03f);
            v=movement_decode(player_state.strafe_speed,player_state.walk_speed);
            assert(fabsf(hypotf(v.x,v.y)-3.25f*top)<0.0001f);
            h=KF4Analog_Held(pad_state.held); assert(dash_ticks==6);
            KF4Analog_Move(h,top,1.2f,1.2f,1); KF4Analog_Apply(h,top,0.03f,0.03f);
            assert(dash_ticks==5 && dash_sounds==1);
            pad_state.type=PAD_MODE_NONE;
            KF4Analog_Held(0); assert(!dash_ticks && !player_state.walk_speed && !player_state.strafe_speed);
        }
        /* No dash on blocked state, no queued action, remapping honored. */
        for(t=0;t<21;++t) {
            setup(); fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=step_left_button;
            switch(t) {
                case 0: player_state.airborne=1; break;
                case 1: player_state.ladder=1; break;
                case 2: player_state.weight=101; break;
                case 3: player_state.death_timer=1; break;
                case 4: player_state.timed_flags[4]=1; break;
                case 5: player_state.movement_halved=1; break;
                case 6: player_state.landing_slow_timer=1; break;
                case 7: player_state.aim_speed=1; break;
                case 8: player_state.item_action_step=1; break;
                case 9: game_status.player_control=0; break;
                case 10: game_status.player_run_disabled=1; break;
                case 11: game_status.movement_input_enabled=0; break;
                case 12: game_status.paused=1; break;
                case 13: screen_fade.step=1; break;
                case 14: player_state.equipment[0]=ITEM_ANCIENT_SHIELD; break;
                case 15: player_state.hp_now=0; break;
                case 16: player_state.max_weight=0; break;
                case 17: game_status.bit8=1; break;
                case 18: player_state.in_water=1; break;
                case 19: player_state.underwater=1; break;
                case 20: player_state.in_water=player_state.underwater=1; break;
            }
            h=KF4Analog_Held(pad_state.held); assert(!dash_ticks);
            KF4Analog_Move(h,12,1.2f,1.2f,1);
            KF4Analog_Apply(h,12,0.03f,0.03f);
            assert(!dash_sounds);
        }
        setup(); step_left_button=PAD_R3;
        fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_L1;
        KF4Analog_Held(pad_state.held); assert(!dash_ticks);
        fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_R3;
        h=KF4Analog_Held(pad_state.held); assert(dash_ticks==7);
        KF4Analog_Move(h,12,1.2f,1.2f,1); KF4Analog_Apply(h,12,0.03f,0.03f);
        assert(dash_ticks==6 && player_state.walk_speed<0);
        quick_cancels=0; game_status.bit2=1; KF4Dash_OpenRequestedMenu();
        assert(quick_cancels==1 && menus==1 && !dash_ticks && !player_state.walk_speed);
        setup(); fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_R3;
        h=KF4Analog_Held(pad_state.held); KF4Analog_Move(h,12,1.2f,1.2f,1); KF4Analog_Apply(h,12,0.03f,0.03f);
        screen_fade.step=1; KF4Dash_MapChange(); assert(quick_cancels==2 && changes==1 && !dash_ticks && !player_state.walk_speed);
        setup(); fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_R3;
        h=KF4Analog_Held(pad_state.held); KF4Analog_Move(h,12,1.2f,1.2f,1); KF4Analog_Apply(h,12,0.03f,0.03f);
        fake_report.pressed=pad_state.pressed=0; player_state.airborne=1;
        KF4Analog_Held(pad_state.held); assert(!dash_ticks && !player_state.walk_speed);
        setup(); fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_R3;
        h=KF4Analog_Held(pad_state.held); assert(dash_ticks);
        assert(!KF4Analog_Move(h,12,1.2f,1.2f,0) && !dash_ticks);
        KF4Analog_Apply(h,12,0.03f,0.03f); assert(!dash_sounds);
        step_left_button=PAD_L1;
        /* Water flags reflect the preceding collision pass at Held time.
         * Check both independently and together; no queued/restarted dash. */
        for(dir=1;dir<=3;++dir) {
            for(t=1;t<7;++t) {
                int j;
                setup(); fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_L1;
                for(j=0;j<t;++j) {
                    h=KF4Analog_Held(pad_state.held);
                    assert(dash_ticks==7-j);
                    assert(KF4Analog_Move(h,12,1.2f,1.2f,1));
                    KF4Analog_Apply(h,12,0.03f,0.03f);
                    fake_report.pressed=pad_state.pressed=0;
                }
                player_state.in_water=dir&1; player_state.underwater=dir&2;
                h=KF4Analog_Held(pad_state.held);
                assert(!dash_ticks && !dash_ready && !dash_moved && dash_sounds==1);
                assert(!player_state.walk_speed && !player_state.strafe_speed);
                /* Retail clears the current flags before moving. A canceled
                 * dash must not restart even if the flags are now clear. */
                player_state.in_water=player_state.underwater=0;
                assert(KF4Analog_Move(h,8,1.2f,1.2f,1));
                KF4Analog_Apply(h,8,0.03f,0.03f);
                assert(!dash_ticks && !player_state.walk_speed && !player_state.strafe_speed);
                KF4Analog_Held(pad_state.held);
                assert(!dash_ticks);
            }
        }
        puts("Dash: 9 directions x 7 ticks, peak 39 / distance 252, world direction, end cleanup, 21 vetoes, remap, 18 water-entry cancellations, menu/map/airborne cancellation OK");
        puts("Dash sound: 0x22 once per committed dash, repeat edges and held input, no sound on rejected movement OK");
    }
    {
        int weight,power,handler,gauge,delay,running,t,expected,old;
        PlayerShot shot;
        /* Cost across all legitimate relative loads and a wide stat range. */
        setup();
        for(weight=0;weight<=100;++weight) for(power=0;power<=256;++power) {
            player_state.weight=weight; player_state.power=power;
            expected=1200+18*weight-5*(power<20?0:power>100?80:power-20);
            assert(dash_cost()==expected);
        }
        player_state.weight=336; player_state.max_weight=1869; player_state.power=256;
        assert(dash_cost()==1123);
        player_state.max_weight=0; assert(dash_cost()>5000);
        /* Compare unchanged melee behavior outside Dash, and same idle
         * recharge for ranged weapons; active weapon animation untouched. */
        for(handler=0;handler<=2;++handler) for(power=0;power<=256;power+=8)
        for(gauge=0;gauge<=5000;gauge+=100) for(delay=0;delay<=2;++delay)
        for(running=0;running<=1;++running) {
            setup(); player_state.power=power; player_state.power_gauge=gauge;
            player_state.power_gauge_delay=delay; player_state.running=running;
            expected=gauge;
            if(running) expected=gauge<83?0:gauge-83;
            else if(!delay) {
                expected+= (power<20?20:power)*42/11;
                if(expected>5000) expected=5000;
            }
            KF4Dash_UpdatePowerGauge(handler,10);
            assert(player_state.power_gauge==expected);
            assert(player_state.power_gauge_delay==(running?delay:delay>0?delay-1:0));
        }
        /* Insufficient energy: reject exactly once, no charge, no queue. */
        setup(); player_state.power_gauge=1199;
        pad_state.held=fake_report.held=pad_state.pressed=fake_report.pressed=PAD_L1;
        h=KF4Analog_Held(pad_state.held); assert(!dash_ticks && deny_sounds==1);
        KF4Analog_Move(h,12,1.2f,1.2f,1); KF4Analog_Apply(h,12,0.03f,0.03f);
        assert(player_state.power_gauge==1199 && !dash_sounds && !dash_recovery);
        pad_state.pressed=fake_report.pressed=0;
        KF4Dash_UpdatePowerGauge(0,10); assert(player_state.power_gauge>1200);
        KF4Analog_Held(pad_state.held); assert(!dash_ticks && deny_sounds==1);
        /* Exact boundary, deferred deduction, changed stats recheck. */
        setup(); player_state.power_gauge=1200;
        pad_state.held=fake_report.held=pad_state.pressed=fake_report.pressed=PAD_L1;
        h=KF4Analog_Held(pad_state.held); assert(dash_ticks==7 && player_state.power_gauge==1200);
        player_state.weight=1;
        KF4Analog_Move(h,12,1.2f,1.2f,1); KF4Analog_Apply(h,12,0.03f,0.03f);
        assert(!dash_ticks && !dash_sounds && deny_sounds==1 && player_state.power_gauge==1200);
        setup(); player_state.power_gauge=1200;
        pad_state.held=fake_report.held=pad_state.pressed=fake_report.pressed=PAD_L1;
        h=KF4Analog_Held(pad_state.held); assert(dash_ticks==7);
        KF4Dash_UpdatePowerGauge(0,0); assert(player_state.power_gauge==1200);
        assert(KF4Analog_Move(h,12,1.2f,1.2f,1)); assert(player_state.power_gauge==1200);
        KF4Analog_Apply(h,12,0.03f,0.03f); assert(!player_state.power_gauge && dash_sounds==1);
        pad_state.pressed=fake_report.pressed=0;
        for(t=0;t<6;++t) {
            h=KF4Analog_Held(pad_state.held);
            KF4Dash_UpdatePowerGauge(0,0);
            assert(!player_state.power_gauge && dash_recovery==12);
            KF4Analog_Move(h,12,1.2f,1.2f,1); KF4Analog_Apply(h,12,0.03f,0.03f);
        }
        for(t=0;t<12;++t) {
            KF4Analog_Held(pad_state.held); KF4Dash_UpdatePowerGauge(0,0);
            assert(!player_state.power_gauge && dash_recovery==11-t);
        }
        KF4Dash_UpdatePowerGauge(0,0); assert(player_state.power_gauge==840);
        /* A canceled pending dash charges nothing; a committed one is not
         * refunded, and menu/map cancellation does not clear recovery. */
        setup(); pad_state.held=fake_report.held=pad_state.pressed=fake_report.pressed=PAD_L1;
        h=KF4Analog_Held(pad_state.held); KF4Analog_Move(h,12,1.2f,1.2f,0);
        KF4Analog_Apply(h,12,0.03f,0.03f); assert(player_state.power_gauge==5000 && !dash_recovery);
        h=KF4Analog_Held(pad_state.held); KF4Analog_Move(h,12,1.2f,1.2f,1); KF4Analog_Apply(h,12,0.03f,0.03f);
        game_status.bit2=1; old=player_state.power_gauge; KF4Dash_OpenRequestedMenu();
        assert(!dash_ticks && dash_recovery==12 && old==3800 && player_state.power_gauge==old);
        KF4Run_ResetPlayer(); assert(!dash_recovery);
        /* Ranged reserve while idle, independent draw state; no initial
         * bonus to shot or bow draw, and active drawing is untouched. */
        setup(); player_state.power=100; player_state.magic=75; player_state.power_gauge=0;
        KF4Dash_UpdatePowerGauge(2,10); assert(player_state.power_gauge==381);
        player_state.power_gauge=5000; memset(&shot,0xff,sizeof shot);
        KF4Dash_BeginRangedShot(&shot);
        assert(!player_state.power_gauge && !shot.strength_gauge && shot.player_power==100 && shot.player_magic==75);
        player_state.item_action_step=1; player_state.power_gauge=1234; player_state.power_gauge_delay=7;
        KF4Dash_UpdatePowerGauge(2,10); assert(player_state.power_gauge==1234 && player_state.power_gauge_delay==7);
        puts("Dash resource: 25957 cost cases, stock melee charging, ranged idle/shot reset, exact boundary, late veto, once-only payment, 12 recovery ticks, no queued retry OK");
    }
    {
        int weight,power,expected,t,n,limit;
        unsigned long cases=0;
        /* Independent floating formula and exact integer floor at boundaries. */
        setup();
        for(limit=1;limit<=200;limit+=7) for(weight=0;weight<=limit;++weight)
        for(power=0;power<=256;++power) {
            double b=(power<20?0:power>100?80:power-20)/80.0;
            player_state.max_weight=limit; player_state.weight=weight; player_state.power=power;
            expected=(int)floor(2.0+2.0*(1.0-(double)weight/limit)+2.0*b+1e-9);
            assert(dash_iframe_budget()==expected && expected>=2 && expected<=6); ++cases;
        }
        /* Stock vetoes even without dash. */
        setup(); assert(KF4Dash_CanTakeHit(0)); assert(!KF4Dash_CanTakeHit(1));
        player_state.hp_now=0; assert(!KF4Dash_CanTakeHit(0)); player_state.hp_now=100;
        game_status.player_control=0; assert(!KF4Dash_CanTakeHit(0)); game_status.player_control=1;
        game_status.update_hold_flags=1; assert(!KF4Dash_CanTakeHit(0)); game_status.update_hold_flags=0;
        for(n=2;n<=6;++n) {
            setup(); player_state.weight=n==2?100:n==3?50:0;
            player_state.power=n==5?60:n==6?100:20;
            assert(dash_iframe_budget()==n);
            frame_counter=0xfffffffdU; /* exercises unsigned wrap */
            fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_L1;
            h=KF4Analog_Held(pad_state.held); assert(KF4Dash_CanTakeHit(0));
            for(t=0;t<7;++t) {
                if(t) {
                    ++frame_counter;
                    assert(KF4Dash_CanTakeHit(0)); /* before player update */
                    h=KF4Analog_Held(pad_state.held);
                }
                assert(KF4Analog_Move(h,12,1.2f,1.2f,1));
                assert(KF4Dash_CanTakeHit(0)); /* before commit */
                KF4Analog_Apply(h,12,0.03f,0.03f);
                assert(dash_iframe_count==n);
                assert(KF4Dash_CanTakeHit(0)==(t>=n));
                assert(KF4Dash_CanTakeHit(0)==(t>=n)); /* repeated hit same tick */
                pad_state.pressed=fake_report.pressed=0;
                if(t==0) {
                    player_state.power=100; player_state.weight=0; /* budget frozen */
                    player_state.in_water=1; assert(KF4Dash_CanTakeHit(0)); player_state.in_water=0;
                    player_state.underwater=1; assert(KF4Dash_CanTakeHit(0)); player_state.underwater=0;
                    player_state.airborne=1; assert(KF4Dash_CanTakeHit(0)); player_state.airborne=0;
                    game_status.paused=1; assert(KF4Dash_CanTakeHit(0)); game_status.paused=0;
                }
            }
            ++frame_counter; assert(KF4Dash_CanTakeHit(0));
            KF4Analog_Held(pad_state.held); assert(!dash_iframe_count && KF4Dash_CanTakeHit(0));
        }
        /* Cancellation before payment, and menu cancellation after payment. */
        setup(); fake_report.held=fake_report.pressed=pad_state.held=pad_state.pressed=PAD_L1;
        h=KF4Analog_Held(pad_state.held); KF4Analog_Move(h,12,1.2f,1.2f,0);
        KF4Analog_Apply(h,12,0.03f,0.03f); assert(KF4Dash_CanTakeHit(0));
        h=KF4Analog_Held(pad_state.held); KF4Analog_Move(h,12,1.2f,1.2f,1);
        KF4Analog_Apply(h,12,0.03f,0.03f); assert(!KF4Dash_CanTakeHit(0));
        game_status.bit2=1; KF4Dash_OpenRequestedMenu(); game_status.bit2=0;
        assert(KF4Dash_CanTakeHit(0) && !dash_iframe_count && dash_recovery==12);
        printf("Dash I-frames: %lu budget cases, 2..6 protected ticks, pre-commit/skipped tick/wrap, repeated hits, cancellation and stock vetoes OK\n",cases);
    }
    hit_regression();
    puts("Mapping core: 65536 button masks + analog/remap isolation OK");
    return 0;
}
