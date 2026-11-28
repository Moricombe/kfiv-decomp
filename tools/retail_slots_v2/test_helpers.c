#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef uint16_t u16;
typedef float f32;
#define PAD_UP 0x0010
#define PAD_DOWN 0x0040
#define PAD_L1 0x0400
#define PAD_R1 0x0800
#define PLAYER_IS_ON_LADDER(p) ((p)->ladder)
static struct { f32 walk_speed,strafe_speed; int death_timer,timed_flags[2],ladder; } player_state;
static struct { int movement_input_enabled; } game_status;
static struct { unsigned char bytes[16]; } pad_state,pad_states[2];
static int analog_result, analog_calls, last_allowed, stage;
static f32 view_screen_matrix[16];
static struct { f32 position[4]; } camera_state;
static f32 expected_translation[4];
static f32 *expected_dst, *expected_src, *expected_tv;
static int KF4Analog_Move(u16 buttons,f32 top,f32 gain,f32 loss,int allowed) {
    (void)buttons;(void)gain;(void)loss;
    ++analog_calls;last_allowed=allowed;
    if(analog_result){player_state.walk_speed=top;player_state.strafe_speed=-top;}
    return analog_result;
}
static void KF4Fov_Apply(f32 *matrix,int mode) { assert(matrix==view_screen_matrix);assert(stage==0);assert(memcmp(expected_tv,expected_translation,sizeof expected_translation)==0);stage=1;matrix[0]=(f32)mode; }
static void sceVu0TransMatrix(void *dst,void *src,void *tv) { assert(stage==1);stage=2;assert(dst==expected_dst && src==expected_src && tv==expected_tv);assert(memcmp(tv,expected_translation,sizeof expected_translation)==0); }
static void KF4KeyConfig_ProtectPhysicalActions(void) { assert(stage==0);stage=1;assert(memcmp(&pad_state,&pad_states[0],sizeof pad_state)==0); }
#define KF4_SLOTS_HOST_TEST
#include "slot_helpers.c"
static void reference(u16 buttons,f32 top_speed,f32 speed_gain,f32 speed_loss) {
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
int main(void) {
    unsigned int mask;int state,k;unsigned long checks=0;
    for(mask=0;mask<65536;++mask)for(state=0;state<32;++state){
        f32 w,s,expected_w,expected_s;int allowed;
        analog_result=state&1;game_status.movement_input_enabled=(state>>1)&1;
        player_state.death_timer=(state>>2)&1;player_state.timed_flags[1]=(state>>3)&1;player_state.ladder=(state>>4)&1;
        w=(f32)((int)(mask%31)-15)*0.5f;s=(f32)((int)(mask%43)-21)*0.25f;
        player_state.walk_speed=w;player_state.strafe_speed=s;analog_calls=0;
        reference((u16)mask,6.0f,1.2f,0.6f);expected_w=player_state.walk_speed;expected_s=player_state.strafe_speed;allowed=last_allowed;
        assert(analog_calls==1);player_state.walk_speed=w;player_state.strafe_speed=s;analog_calls=0;
        KF4Slots_MoveRamp((u16)mask,6.0f,1.2f,0.6f);
        assert(analog_calls==1 && last_allowed==allowed);
        assert(memcmp(&expected_w,&player_state.walk_speed,4)==0 && memcmp(&expected_s,&player_state.strafe_speed,4)==0);++checks;
    }
    for(k=0;k<16;k++)pad_states[0].bytes[k]=(unsigned char)(k*13);
    stage=0;KF4Slots_CopyPad();assert(stage==1);
    for(state=0;state<1024;state++)for(k=-1;k<4;k++){
        f32 d[16],s[16],t[4];int j;
        camera_state.position[0]=(state&1)?-0.0f:0.0f;
        camera_state.position[1]=(f32)(state-512)*1.25f;
        camera_state.position[2]=(f32)(511-state)*0.125f;
        camera_state.position[3]=999.0f;
        for(j=0;j<3;j++)expected_translation[j]=-camera_state.position[j];
        expected_translation[3]=0.0f;
        for(j=0;j<4;j++)t[j]=12345.0f;
        expected_dst=d;expected_src=s;expected_tv=t;
        stage=0;KF4Slots_CameraTranslate(d,s,t,k);
        assert(stage==2 && view_screen_matrix[0]==(f32)k);
        assert(memcmp(t,expected_translation,sizeof t)==0);
    }
    puts("PASS: 5120 camera translation vectors, signed zero, mode and call order");
    printf("PASS: %lu movement comparisons; copy/protection and FOV/translation call order\n",checks);return 0;
}
