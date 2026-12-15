#include "effect/player_effects.h"
#include "event/attract.h"

void create_player_marker(Task *parent)
{
    if (!attract_playback && !(((Player *)parent)->flags & PLAYER_SECONDARY)) {
        int id = find_free_task_id(TASK_PLAYER_EFFECT_FIRST,
                                   TASK_PLAYER_EFFECT_LAST);
        if (id >= 0) {
            create_task(parent, update_player_marker, draw_player_marker,
                        init_player_marker, 0, sizeof(PlayerMarker), id, 0);
        }
    }
}
