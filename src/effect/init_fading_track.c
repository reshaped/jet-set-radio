#include "timing.h"
#include "effect/skate_tracks.h"

/* update_skate_tracks clears the strip's count right after creating the
 * track. init copies the strip before then, two vertices a sample */
#ifdef __MWERKS__
#pragma opt_propagation off
#endif
void init_fading_track(Task *task, void *arg)
{
    FadingTrack *trail = (FadingTrack *)task;
    SkateTracks *tracks = (SkateTracks *)task->parent;
    unsigned skate = (unsigned)(unsigned long)arg;
    unsigned i;
    if (tracks) {
        unsigned position_offset, alpha_offset;
        trail->count = tracks->count[skate] * 2;
        i = 0;
        position_offset = 0;
        alpha_offset = 0;
        while (i < trail->count) {
            /* the byte offsets of skate's rows, as shifts. skate * 15 * 32 is
             * skate * TRACK_VERTICES * sizeof(Vec3). skate * 5 * 32 is skate *
             * TRACK_VERTICES * sizeof(unsigned) */
            unsigned position_row = (((int)skate << 4) - skate) << 5;
            unsigned alpha_row = (((int)skate << 2) + skate) << 5;
            *(Vec3 *)((char *)trail->positions + position_offset) =
                *(Vec3 *)((char *)tracks->positions + position_row +
                          position_offset);
            *(unsigned *)((char *)trail->alpha + alpha_offset) =
                *(unsigned *)((char *)tracks->alpha + alpha_row + alpha_offset);
            position_offset += sizeof(Vec3);
            alpha_offset += sizeof(unsigned);
            ++i;
        }
        trail->life = 3 * GAME_TICKS_PER_SECOND;
    } else {
        trail->life = 0;
    }
    /* the original reads the skater's task ID unchecked. the track's parent is
     * always the SkateTracks task that created it, whose parent is the
     * skater's task */
#ifdef NONMATCHING
    trail->player_id =
        (tracks && tracks->task.parent) ? tracks->task.parent->id : -1;
#else
    trail->player_id = tracks->task.parent->id;
#endif
}
