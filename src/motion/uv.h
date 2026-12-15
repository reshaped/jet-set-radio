#ifndef JGR_MOTION_UV_H
#define JGR_MOTION_UV_H

#include "motion/mesh.h"

/* where a step ends, its track's texture shifts by u and v, each truncated
 * to an integer. a step lasts duration ticks */
typedef struct {
    float u, v;
    int duration, reserved;
} UvStep;

/* a track's count steps shift the strips of texture, a texture chunk's
 * number. timer counts the track's ticks */
typedef struct {
    int texture;
    UvStep *steps;
    int count, timer;
} UvTrack;

typedef struct {
    UvTrack *tracks;
    int count;
} UvAnimation;

/* advance each of animation's tracks a tick, on model. a step ends where the
 * timer equals the total of its duration and those before it. the texture
 * shifts then. the timer then steps, and past the track's total it goes back to
 * 0. a pass of a track therefore takes a tick more than its total */
void update_uv_animation(Model *model, UvAnimation *animation);
/* each adds u and v, in place, to the coordinates of the strips drawn with
 * texture. shift_mesh_uv shifts mesh's strips, and shift_model_uv those of
 * model, its siblings and every joint below them. shift_object_uv is
 * shift_model_uv. each returns 1, or 0 for a null model or mesh. each never
 * returns at a polygon chunk of a type uv.c doesn't name */
int shift_object_uv(Model *model, int u, int v, int texture);
int shift_model_uv(Model *model, int u, int v, int texture);
int shift_mesh_uv(Mesh *mesh, int u, int v, int texture);
/* the total of track's step durations, or 0 for a count of 0 or less */
int uv_track_duration(UvTrack *track);

#endif
