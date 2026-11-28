/* KFIV Enhanced PS2: Holyland twin-stick adaptation.
 * Algorithm reference: https://github.com/Voicedrew11/holyland/blob/main/port/sdk/twin_stick.c
 * MIT; copyright (c) 2026 the kfiv-decomp contributors (see LICENSE_HOLYLAND.txt).
 * No PC platform services, runtime hooks or absolute memory addresses.
 */
#ifdef KF4_ANALOG_HOST_TEST
#include <math.h>
typedef unsigned char u8;
typedef unsigned short u16;
typedef float f32;
#else
#include "common.h"
#include "input/pad.h"
#include "player/player.h"
#include <math.h>
#endif

#define DEADZONE 0.15f
#define CURVE_STEPS 256
#define DROVE_TURN 1
#define DROVE_LOOK 2

typedef struct { f32 x, y; } AnalogStick;

/* Samples of pow(x, 1.35), generated offline. No EE double or powf call. */
static const u16 camera_curve[CURVE_STEPS + 1] = {
    0, 18, 47, 81, 119, 161, 206, 254, 304, 357, 411, 468,
    526, 586, 648, 711, 776, 842, 910, 979, 1049, 1120, 1193, 1267,
    1342, 1418, 1495, 1573, 1652, 1732, 1813, 1895, 1978, 2062, 2147, 2233,
    2319, 2406, 2495, 2584, 2674, 2764, 2856, 2948, 3041, 3134, 3229, 3324,
    3420, 3516, 3613, 3711, 3810, 3909, 4009, 4110, 4211, 4313, 4415, 4518,
    4622, 4726, 4831, 4937, 5043, 5149, 5257, 5364, 5473, 5582, 5691, 5801,
    5912, 6023, 6134, 6247, 6359, 6473, 6586, 6701, 6815, 6931, 7046, 7163,
    7279, 7397, 7514, 7632, 7751, 7870, 7990, 8110, 8231, 8352, 8473, 8595,
    8717, 8840, 8963, 9087, 9211, 9336, 9461, 9586, 9712, 9838, 9965, 10092,
    10220, 10348, 10476, 10605, 10734, 10863, 10993, 11124, 11255, 11386, 11517, 11649,
    11782, 11914, 12048, 12181, 12315, 12449, 12584, 12719, 12854, 12990, 13126, 13263,
    13399, 13537, 13674, 13812, 13951, 14089, 14228, 14368, 14507, 14647, 14788, 14929,
    15070, 15211, 15353, 15495, 15637, 15780, 15923, 16067, 16211, 16355, 16499, 16644,
    16789, 16935, 17080, 17227, 17373, 17520, 17667, 17814, 17962, 18110, 18258, 18407,
    18556, 18705, 18855, 19005, 19155, 19305, 19456, 19607, 19759, 19910, 20062, 20215,
    20367, 20520, 20673, 20827, 20981, 21135, 21289, 21444, 21599, 21754, 21909, 22065,
    22221, 22378, 22534, 22691, 22849, 23006, 23164, 23322, 23480, 23639, 23798, 23957,
    24116, 24276, 24436, 24596, 24757, 24918, 25079, 25240, 25402, 25564, 25726, 25888,
    26051, 26214, 26377, 26541, 26704, 26868, 27033, 27197, 27362, 27527, 27692, 27858,
    28024, 28190, 28356, 28523, 28689, 28856, 29024, 29191, 29359, 29527, 29696, 29864,
    30033, 30202, 30371, 30541, 30711, 30881, 31051, 31221, 31392, 31563, 31735, 31906,
    32078, 32250, 32422, 32594, 32767,
};

static f32 analog_abs(f32 v) { return v < 0.0f ? -v : v; }
static f32 analog_sign(f32 mag, f32 sign) { return sign < 0.0f ? -mag : mag; }

static f32 curve_response(f32 unit) {
    f32 scaled, fraction;
    int index;
    if (unit <= 0.0f) return 0.0f;
    if (unit >= 1.0f) return 1.0f;
    scaled = unit * (f32)CURVE_STEPS;
    index = (int)scaled;
    if (index >= CURVE_STEPS) return 1.0f;
    fraction = scaled - (f32)index;
    return ((f32)camera_curve[index] +
            fraction * (f32)(camera_curve[index+1] - camera_curve[index])) / 32767.0f;
}

/* Holyland's radial shaping, linear for walking, curved for the view. */
static AnalogStick shape_stick(u8 bx, u8 by, int camera) {
    AnalogStick out;
    f32 x, y, magnitude, unit, scale;
    out.x = out.y = 0.0f;
    x = ((f32)bx - 128.0f) / 127.0f;
    y = ((f32)by - 128.0f) / 127.0f;
    magnitude = sqrtf(x*x + y*y);
    if (magnitude <= DEADZONE) return out;
    unit = (magnitude - DEADZONE) / (1.0f - DEADZONE);
    if (unit > 1.0f) unit = 1.0f;
    scale = (camera ? curve_response(unit) : unit) / magnitude;
    out.x = x * scale;
    out.y = y * scale;
    return out;
}

/* Inverse of retail's diagonal scaling: before Player_Move multiplies strafe
 * by cos(atan2(|walk|,|strafe|)) and walk by sin(...), compensate both axes. */
static AnalogStick walk_for(AnalogStick left, f32 top) {
    AnalogStick out;
    f32 m, across, along;
    out.x = out.y = 0.0f;
    m = sqrtf(left.x*left.x + left.y*left.y);
    if (m <= 0.0f) return out;
    across = analog_abs(left.x) / m;
    along = analog_abs(left.y) / m;
    out.x = analog_sign(m * top * sqrtf(across*(across+along)), left.x);
    out.y = analog_sign(m * top * sqrtf(along*(across+along)), -left.y);
    return out;
}

static u16 axis_bits(f32 value, u16 negative, u16 positive) {
    return value < 0.0f ? negative : value > 0.0f ? positive : 0;
}

static f32 view_speed(f32 stick, f32 top, f32 original, u16 mask, u16 allowed,
                      u8 flag, u8 *drove) {
    if (stick != 0.0f && (allowed & mask)) {
        *drove |= flag;
        return stick * top;
    }
    if ((*drove & flag) && !(allowed & mask)) original = 0.0f;
    *drove &= (u8)~flag;
    return original;
}

#ifndef KF4_ANALOG_HOST_TEST
/* Only this module owns the shaped sticks. Menus continue reading retail PadState. */
static AnalogStick left, right;
static u16 physical_held, physical_pressed, stick_bits;
static u8 active, drove_view;

/* Translate physical bindings into a private, fixed gameplay action word.
 * Movement and camera directions are exclusively synthesized from the sticks.
 * step_left_button is temporary saved storage for Run; UI relabeling follows.
 * PAD_L3 in the private word means Run, not the physical L3 button. */
static u16 map_actions(u16 raw) {
    u16 out = 0;
    if (raw & attack_button) out |= PAD_SQUARE;
    if (raw & magic_button) out |= PAD_TRIANGLE;
    if (raw & action_button) out |= PAD_CROSS;
    if (raw & menu_button) out |= PAD_CIRCLE;
    if (raw & shortcut_button) out |= PAD_SELECT;
    if (raw & step_left_button) out |= PAD_L3;
    return out;
}

u16 KF4Analog_Held(u16 held) {
    PadReport *report;
    active = 0;
    stick_bits = 0;
    physical_held = 0;
    physical_pressed = 0;
    if (pad_state.type == PAD_MODE_NONE) {
        drove_view = 0;
        return 0;
    }
    report = Pad_GetReport(0, 0);
    if (report == NULL || report->status != 0 || (report->type_and_length & 15) < 1) {
        drove_view = 0;
        return 0;
    }
    physical_held = map_actions(held & report->held);
    physical_pressed = map_actions(pad_state.pressed & report->pressed);
    held = physical_held;
    if ((pad_state.type != PAD_MODE_ANALOG && pad_state.type != PAD_MODE_PRESSURE) ||
        (report->type_and_length & 15) < 3) {
        drove_view = 0;
        return held;
    }
    active = 1;
    left = shape_stick(report->left_stick_x, report->left_stick_y, 0);
    right = shape_stick(report->right_stick_x, report->right_stick_y, 1);
    stick_bits = axis_bits(left.y, PAD_UP, PAD_DOWN) |
                 axis_bits(left.x, PAD_L1, PAD_R1) |
                 axis_bits(right.x, PAD_LEFT, PAD_RIGHT) |
                 axis_bits(right.y, PAD_L2, PAD_R2);
    return held | stick_bits;
}

/* Only physical action edges, never stock stick-generated edges. */
u16 KF4Analog_Pressed(u16 pressed) {
    (void)pressed;
    return physical_pressed;
}

/* The dominant LS axis controls ladders; do not restore bits stripped by
   Player_Update's legality masks. Preserve the filtered action buttons. */
u16 KF4Analog_LadderHeld(u16 held) {
    u16 remove, chosen;
    if (!active) return held;
    remove = stick_bits & (PAD_UP | PAD_DOWN | PAD_L1 |
                           PAD_R1 | PAD_LEFT | PAD_RIGHT);
    if (analog_abs(left.y) >= analog_abs(left.x))
        chosen = axis_bits(left.y, PAD_UP, PAD_DOWN);
    else
        chosen = axis_bits(left.x, PAD_L1, PAD_R1);
    return held & (u16)~(remove & (u16)~physical_held & (u16)~chosen);
}

/* Called after retail speed logic, BEFORE camera integration and collisions. */
void KF4Analog_Apply(u16 buttons, f32 top_speed, f32 top_turn, f32 top_look) {
    AnalogStick walk;
    u16 driven;
    if (!active) return;
    walk = walk_for(left, top_speed);
    if (left.y != 0.0f && (buttons & (PAD_UP | PAD_DOWN)))
        player_state.walk_speed = walk.y;
    if (left.x != 0.0f && (buttons & (PAD_L1 | PAD_R1)))
        player_state.strafe_speed = walk.x;
    player_state.turn_speed = view_speed(right.x, top_turn, player_state.turn_speed,
        PAD_LEFT | PAD_RIGHT, buttons, DROVE_TURN, &drove_view);
    /* Do not interfere with retail camera levelling. */
    if (PLAYER_IS_VIEW_LEVELLING(&player_state)) {
        drove_view &= (u8)~DROVE_LOOK;
    } else {
        driven = buttons;
        player_state.look_speed = view_speed(-right.y, top_look, player_state.look_speed,
            PAD_R2 | PAD_L2, driven, DROVE_LOOK, &drove_view);
    }
}
#endif
