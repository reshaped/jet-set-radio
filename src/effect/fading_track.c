#pragma opt_common_subs off
#include "draw/rectangle.h"
#include "timing.h"
#include "effect/skate_tracks.h"

/* opacity is in 256ths, so TRACK_OPACITY_FULL is 1 */
enum { TRACK_OPACITY_SHIFT = 8, TRACK_OPACITY_FULL = 1 << TRACK_OPACITY_SHIFT };

/* the track moves by its skater's position_delta, the offset of the surface
 * the skater stands on. it fades out over its last GAME_TICKS_PER_SECOND
 * ticks */
void update_fading_track(Task *task)
{
    FadingTrack *trail = (FadingTrack *)task;
    Player *player = (Player *)find_task(trail->player_id);
    unsigned i;
    if (player) {
        for (i = 0; i < trail->count; ++i) {
            trail->positions[i].x += player->position_delta.x;
            trail->positions[i].y += player->position_delta.y;
            trail->positions[i].z += player->position_delta.z;
        }
    }
    if (trail->life < GAME_TICKS_PER_SECOND) {
        trail->opacity =
            (trail->life << TRACK_OPACITY_SHIFT) / GAME_TICKS_PER_SECOND;
    } else {
        trail->opacity = TRACK_OPACITY_FULL;
    }
    trail->life--;
    if (trail->life < 0) {
        delete_task(task);
    }
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
}

#ifdef __MWERKS__
void draw_fading_track(FadingTrack *trail)
{
#else
void draw_fading_track(Task *task)
{
    FadingTrack *trail = (FadingTrack *)task;
#endif
    TrackPolygon polygon;
    unsigned colors[TRACK_VERTICES];
    unsigned i;
    if (sphere_visible(trail->positions, 100, 500)) {
        for (i = 0; i < trail->count; ++i) {
            colors[i] =
                ((trail->alpha[i] * trail->opacity) >> TRACK_OPACITY_SHIFT)
                << 24;
        }
        polygon.colors = colors;
        polygon.uv = 0;
        polygon.count = trail->count;
        polygon.positions = trail->positions;
        njDrawPolygon3D(&polygon, trail->count, NJD_TRANSPARENT | NJD_FILL);
    }
}
