#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "analog.c"
PadState pad_state;
PadReport fake_report;
PlayerState player_state;
u16 step_left_button=PAD_L1, attack_button=PAD_R1, magic_button=PAD_R2,
    action_button=PAD_CROSS, menu_button=PAD_CIRCLE, shortcut_button=PAD_SQUARE;
PadReport *Pad_GetReport(int port,int slot) {(void)port;(void)slot;return &fake_report;}
static void setup(void) {
    memset(&fake_report,0,sizeof fake_report); memset(&pad_state,0,sizeof pad_state);
    pad_state.type=PAD_MODE_ANALOG; fake_report.type_and_length=0x73;
    fake_report.left_stick_x=fake_report.left_stick_y=128;
    fake_report.right_stick_x=fake_report.right_stick_y=128;
    drove_view=0;
}
static u16 expected(u16 raw) {
    u16 out=0;
    if(raw&PAD_R1)out|=PAD_SQUARE;
    if(raw&PAD_R2)out|=PAD_TRIANGLE;
    if(raw&PAD_L1)out|=PAD_L3;
    if(raw&PAD_CROSS)out|=PAD_CROSS;
    if(raw&PAD_CIRCLE)out|=PAD_CIRCLE;
    if(raw&PAD_SQUARE)out|=PAD_SELECT;
    return out;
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
    assert(h==(PAD_UP|PAD_RIGHT|PAD_SQUARE|PAD_TRIANGLE|PAD_L3|PAD_SELECT));
    assert(KF4Analog_LadderHeld(h)==(h&~PAD_RIGHT));
    assert(KF4Analog_Pressed(pad_state.pressed)==(PAD_SQUARE|PAD_TRIANGLE|PAD_L3|PAD_SELECT));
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
    puts("Mapping core: 65536 button masks + analog/remap isolation OK");
    return 0;
}
