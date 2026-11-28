/* Host test: compile the real analog.c using mock game interfaces. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "analog.c"
PadState pad_state;
PadReport fake_report;
PlayerState player_state;
u16 forward_button=PAD_UP, back_button=PAD_DOWN;
u16 turn_left_button=PAD_LEFT, turn_right_button=PAD_RIGHT;
u16 step_left_button=PAD_L1, step_right_button=PAD_R1;
u16 look_down_button=PAD_L2, look_up_button=PAD_R2;
PadReport *Pad_GetReport(int port, int slot) { (void)port; (void)slot; return &fake_report; }
static void setup(void) {
    memset(&fake_report,0,sizeof fake_report);
    pad_state.type=PAD_MODE_ANALOG;
    fake_report.type_and_length=0x73;
    fake_report.left_stick_x=fake_report.left_stick_y=128;
    fake_report.right_stick_x=fake_report.right_stick_y=128;
    drove_view=0;
}
int main(void) {
    unsigned int i;
    u16 held, pressed, expected;
    u16 blocked=PAD_DIRECTIONS|PAD_L1|PAD_R1|PAD_L2|PAD_R2;
    /* Every possible physical button combination, centered sticks. */
    for(i=0;i<65536u;i++) {
        setup(); fake_report.held=fake_report.pressed=(u16)i;
        pad_state.held=pad_state.pressed=(u16)i;
        expected=(u16)(i & ~blocked);
        assert(KF4Analog_Held(pad_state.held)==expected);
        assert(KF4Analog_Pressed(pad_state.pressed)==expected);
        assert(pad_state.held==(u16)i && pad_state.pressed==(u16)i);
        assert(fake_report.held==(u16)i && fake_report.pressed==(u16)i);
    }
    /* Raw buttons cannot override an opposing stick or create extra actions. */
    setup(); fake_report.left_stick_y=0; fake_report.right_stick_x=255;
    fake_report.held=fake_report.pressed=PAD_DOWN|PAD_LEFT|PAD_CROSS;
    held=KF4Analog_Held(fake_report.held|PAD_UP|PAD_R2);
    pressed=KF4Analog_Pressed(fake_report.pressed|PAD_UP|PAD_R2);
    assert(held==(PAD_UP|PAD_RIGHT|PAD_CROSS));
    assert(pressed==PAD_CROSS);
    assert(KF4Analog_LadderHeld(held)==(PAD_UP|PAD_CROSS));
    /* No raw button, no synthetic action edge; honor stock suppressed edges. */
    setup(); fake_report.pressed=PAD_SQUARE;
    assert(KF4Analog_Held(PAD_R2|PAD_UP)==0);
    assert(KF4Analog_Pressed(PAD_R2|PAD_UP)==0);
    assert(KF4Analog_Pressed(PAD_SQUARE)==PAD_SQUARE);
    /* Analog invalid / digital modes: no movement, valid digital actions only. */
    setup(); pad_state.type=PAD_MODE_DIGITAL; fake_report.type_and_length=0x41;
    fake_report.held=fake_report.pressed=PAD_UP|PAD_CROSS;
    assert(KF4Analog_Held(0xffff)==PAD_CROSS);
    assert(KF4Analog_Pressed(0xffff)==PAD_CROSS);
    pad_state.type=PAD_MODE_NONE;
    assert(KF4Analog_Held(0xffff)==0 && KF4Analog_Pressed(0xffff)==0);
    setup(); fake_report.status=1;
    assert(KF4Analog_Held(0xffff)==0 && KF4Analog_Pressed(0xffff)==0);
    /* Read current runtime mapping, not hard-coded movement buttons. */
    setup(); forward_button=PAD_SQUARE;
    fake_report.held=fake_report.pressed=PAD_SQUARE;
    assert(KF4Analog_Held(0xffff)==0 && KF4Analog_Pressed(0xffff)==0);
    fake_report.left_stick_y=0;
    assert(KF4Analog_Held(0xffff)==PAD_SQUARE);
    puts("Input isolation OK: 65536 button masks, opposing sticks, edges, ladder, invalid/digital modes, remap");
    return 0;
}
