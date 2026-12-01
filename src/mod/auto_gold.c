/* Always-on enemy gold auto-loot, inspired by HolyLand patches/game/item.patch.
 * The retail caller retains the original amount calculation and RNG calls. */
#include "item/gold.h"
#include "player/player.h"
#include "ui/message.h"

int KF4Gold_DropFromEntity(Vector4 *position, Vector4 *rotation, Entity *entity, int amount) {
    if (entity->flags & ENTITY_FLAG_HIT_SOURCE_MASK) {
        player_state.gold += amount;
        if (player_state.gold >= 999999) {
            player_state.gold = 999999;
        }
        Message_ShowNotice(0, 0, 0, 0, 0x2D, MSG_GOLD, amount);
        return TRUE;
    }
    return Gold_Drop(position, rotation, entity->group_id, amount, 0, TRUE, TRUE);
}
