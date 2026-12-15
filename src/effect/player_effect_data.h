#ifndef JGR_PLAYER_EFFECT_DATA_H
#define JGR_PLAYER_EFFECT_DATA_H

#include "task/trail.h"

typedef struct {
    short u, v;
} TextureCoord;

/* a flag for each frame, 0 to 27, of the skating motions ACTION_SKATE and
 * ACTION_SPRINT */
enum { SKATE_FRAME_COUNT = 28 };
typedef struct {
    unsigned char active[SKATE_FRAME_COUNT];
} EffectFrames;

enum { HIT_TRAIL_FRAMES = 16, HIT_SPAWNS = 4 };

/* skate_spark_frames holds, by skate, the frames on which a boost throws
 * sparks. skate_track_frames holds those on which the skate extends its
 * track. a track ends on any other frame */
extern EffectFrames skate_spark_frames[2], skate_track_frames[2];
/* by skate, the indices in Player.points of the four corners of the quad
 * draw_skate_tracks draws for it */
extern int skate_track_corners[2][4];
/* the bits of a grind_skate_masks entry. skate 1's is the low bit, and skate
 * 0's the high */
#define GRIND_SKATE_1 1
#define GRIND_SKATE_0 2
#define GRIND_BOTH_SKATES 3
/* by grind trick, the GRIND_ bits of the skates on the rail */
extern int grind_skate_masks[15];
/* by ribbon, the indices in Player.points of the two points whose paths
 * make its edges. ribbon_uv holds the texture coordinates at the ends of
 * the edges. 0 and 1 end the first edge, and 2 and 3 the second */
extern int ribbon_endpoints[4];
extern TextureCoord ribbon_uv[4];
/* hit_trail_models lists the hit trail's models, one a tick, as indices of
 * player_effect_models and the effect textures. hit_spawn_ages lists the
 * ages, in ticks, at which a hit sequence creates its hit effects */
extern int hit_trail_models[HIT_TRAIL_FRAMES], hit_spawn_ages[HIT_SPAWNS];
/* the player trails' settings, which init_player_trails copies and gives
 * the skater's texture list */
extern TrailSettings player_trail_settings;

#endif
