#include "effect/player_effects.h"
#include "effect/skate_tracks.h"

void create_skate_tracks(Task *parent)
{
    if (!(((Player *)parent)->flags & PLAYER_SECONDARY)) {
        int id = find_free_task_id(TASK_PLAYER_EFFECT_FIRST,
                                   TASK_PLAYER_EFFECT_LAST);
        if (id >= 0) {
            create_task(parent, update_skate_tracks,
                        (TaskCallback)draw_skate_tracks, 0, 0,
                        sizeof(SkateTracks), id, 0);
        }
    }
}
