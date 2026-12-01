#include "item/gold.h"
#include "player/player.h"
#include "ui/message.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

PlayerState player_state;
static int drops, notices, calls, drop_result, last_amount;
static Vector4 last_position, last_rotation;
static int values[4] = {0, 536870912, 1073741824, 1610612736};
int rand(void) { assert(calls < 4); return values[calls++]; }
int Gold_Drop(Vector4 *p, Vector4 *r, int map, int amount, int object_id, int on_ground, int other_map) {
    assert(map == 1 && object_id == 0 && on_ground == TRUE && other_map == TRUE);
    drops++; last_amount = amount; last_position = *p; last_rotation = *r;
    return drop_result;
}
void Message_ShowNotice(int x, int y, int font, int kind, int frames, int id, ...) {
    va_list ap;
    assert(x == 0 && y == 0 && font == 0 && kind == 0 && frames == 0x2D && id == MSG_GOLD);
    va_start(ap, id); last_amount = va_arg(ap, int); va_end(ap); notices++;
}
static void reset(void) { drops = notices = calls = last_amount = 0; player_state.gold = 100; }
int main(void) {
    Entity entity; EntityParams params; EntityModel model;
    int source, reward, ret, amount, roll;
    memset(&entity, 0, sizeof(entity)); memset(&params, 0, sizeof(params)); memset(&model, 0, sizeof(model));
    entity.params = &params; entity.model = &model; entity.radius = 40; entity.group_id = 1;
    model.position[0] = 100; model.position[1] = 200; model.position[2] = 300;
    for (reward = 1; reward <= 65535; reward += reward < 10 ? 1 : 997) {
        params.gold = reward;
        for (roll = 0; roll < 3; roll++) {
            values[0] = roll * 1073741760;
            reset(); entity.flags = 0x8000000000000001ULL; drop_result = 7;
            ret = Gold_DropFromEntity(&entity); amount = last_amount;
            assert(ret == 7 && drops == 1 && notices == 0 && player_state.gold == 100);
            assert(calls == (reward == 1 ? 3 : 4));
            assert(amount >= reward - reward/2 && amount <= reward);
            assert(fabsf(last_position.y - 180) < 0.001f && last_rotation.x == 0 && last_rotation.z == 0);
            for (source = 1; source <= 3; source++) {
                reset(); entity.flags = 0x8000000000000001ULL | ((u64)source << 38);
                assert(Gold_DropFromEntity(&entity) == TRUE);
                assert(drops == 0 && notices == 1 && last_amount == amount && player_state.gold == 100 + amount);
                assert(calls == (reward == 1 ? 3 : 4));
                reset(); player_state.gold = 999998;
                assert(Gold_DropFromEntity(&entity) == TRUE && player_state.gold == 999999 && notices == 1 && drops == 0);
            }
        }
    }
    params.gold = 0; reset(); Gold_DropFromEntity(&entity);
    assert(calls == 0 && notices == 0 && drops == 0 && player_state.gold == 100);
    params.gold = 1; reset(); entity.flags = 0; drop_result = FALSE;
    assert(Gold_DropFromEntity(&entity) == FALSE && drops == 1 && notices == 0);
    puts("PASS: original reward and RNG calls, all hit-source values, cap, native notice, no-drop path, zero reward and fallback failure");
    return 0;
}
