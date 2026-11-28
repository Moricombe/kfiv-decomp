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
    puts("Mapping core: 65536 button masks + analog/remap isolation OK");
    return 0;
}
