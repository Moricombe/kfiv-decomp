/* Source-level helpers to keep edited retail functions within their slots. */
#ifndef KF4_SLOTS_HOST_TEST
#include "common.h"
#include "input/pad.h"
#include "core/game.h"
#include "player/player.h"
#include "math/camera.h"
#include <libvu0.h>
#endif

extern int KF4Analog_Move(u16 buttons, f32 top_speed, f32 gain, f32 loss, int allowed);
extern void KF4Fov_Apply(f32 *matrix, int mode);
extern void KF4KeyConfig_ProtectPhysicalActions(void);

void KF4Slots_CopyPad(void) {
    pad_state = pad_states[0];
    KF4KeyConfig_ProtectPhysicalActions();
}

void KF4Slots_CameraTranslate(f32 *dst, f32 *src, f32 *translation, int mode) {
    translation[0] = -camera_state.position[0];
    translation[1] = -camera_state.position[1];
    translation[2] = -camera_state.position[2];
    translation[3] = 0.0f;
    KF4Fov_Apply(view_screen_matrix, mode);
    sceVu0TransMatrix(dst, src, translation);
}

/* Exact walking/strafe ramp extracted from Player_Move (including its
 * original two independent neutral-axis tests). No math changes. */
void KF4Slots_MoveRamp(u16 buttons, f32 top_speed, f32 speed_gain, f32 speed_loss) {
    f32 backward;
    if (!KF4Analog_Move(buttons, top_speed, speed_gain, speed_loss,
        game_status.movement_input_enabled != 0 && player_state.death_timer == 0 &&
        (u16)player_state.timed_flags[1] == 0 && !PLAYER_IS_ON_LADDER(&player_state))) {
        if ((PAD_UP & buttons) && !(PAD_DOWN & buttons)) {
            if (player_state.walk_speed < top_speed) {
                player_state.walk_speed += speed_gain;
                if (player_state.walk_speed > top_speed) {
                    player_state.walk_speed = top_speed;
                }
            } else if (player_state.walk_speed > top_speed) {
                player_state.walk_speed -= speed_loss;
                if (player_state.walk_speed < top_speed) {
                    player_state.walk_speed = top_speed;
                }
            }
        } else if (!(PAD_UP & buttons) && (PAD_DOWN & buttons)) {
            backward = -top_speed;
            if (player_state.walk_speed > backward) {
                player_state.walk_speed -= speed_gain;
                if (player_state.walk_speed < backward) {
                    player_state.walk_speed = backward;
                }
            } else if (player_state.walk_speed < backward) {
                player_state.walk_speed += speed_loss;
                if (player_state.walk_speed > backward) {
                    player_state.walk_speed = backward;
                }
            }
        } else {
            if (player_state.walk_speed > 0.0f) {
                player_state.walk_speed -= speed_loss;
                if (player_state.walk_speed < 0.0f) {
                    player_state.walk_speed = 0.0f;
                }
            }
            if (player_state.walk_speed < 0.0f) {
                player_state.walk_speed += speed_loss;
                if (player_state.walk_speed > 0.0f) {
                    player_state.walk_speed = 0.0f;
                }
            }
        }

        /* stepping sideways */
        if (!(PAD_L1 & buttons) && (PAD_R1 & buttons)) {
            if (player_state.strafe_speed < top_speed) {
                player_state.strafe_speed += speed_gain;
                if (player_state.strafe_speed > top_speed) {
                    player_state.strafe_speed = top_speed;
                }
            } else if (player_state.strafe_speed > top_speed) {
                player_state.strafe_speed -= speed_loss;
                if (player_state.strafe_speed < top_speed) {
                    player_state.strafe_speed = top_speed;
                }
            }
        } else if ((PAD_L1 & buttons) && !(PAD_R1 & buttons)) {
            backward = -top_speed;
            if (player_state.strafe_speed > backward) {
                player_state.strafe_speed -= speed_gain;
                if (player_state.strafe_speed < backward) {
                    player_state.strafe_speed = backward;
                }
            } else if (player_state.strafe_speed < backward) {
                player_state.strafe_speed += speed_loss;
                if (player_state.strafe_speed > backward) {
                    player_state.strafe_speed = backward;
                }
            }
        } else {
            if (player_state.strafe_speed > 0.0f) {
                player_state.strafe_speed -= speed_loss;
                if (player_state.strafe_speed < 0.0f) {
                    player_state.strafe_speed = 0.0f;
                }
            }
            if (player_state.strafe_speed < 0.0f) {
                player_state.strafe_speed += speed_loss;
                if (player_state.strafe_speed > 0.0f) {
                    player_state.strafe_speed = 0.0f;
                }
            }
        }
    }
}
