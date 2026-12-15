#include "archives/buffers.h"
#include "effect/player_effect_assets.h"
#include "effect/effect_camera.h"

/* an asset at a byte offset in PLAYER.AFS member 16, which is read into
 * player_effect_buffer as plain data. nothing relocates the member */
#define MODEL(offset) ((Model *)(player_effect_buffer + (offset)))
#define MOTION(offset) ((Motion *)(player_effect_buffer + (offset)))

/* entries 20 to 35 are the hit trail's: two models, each in eight entries,
 * with no motions */
Model *player_effect_models[PLAYER_EFFECT_COUNT] = {
    MODEL(0x02d2c), MODEL(0x08a14), MODEL(0x096a0), MODEL(0x05274),
    MODEL(0x0549c), MODEL(0x056c4), MODEL(0x007d8), MODEL(0x05e14),
    MODEL(0x00aec), MODEL(0x0183c), MODEL(0x02288), MODEL(0x01d68),
    MODEL(0x0639c), MODEL(0x0653c), MODEL(0x0504c), MODEL(0x02878),
    MODEL(0x09058), MODEL(0x06140), MODEL(0x0100c), MODEL(0x061fc),
    MODEL(0x04a04), MODEL(0x04a04), MODEL(0x04a04), MODEL(0x04a04),
    MODEL(0x04a04), MODEL(0x04a04), MODEL(0x04a04), MODEL(0x04a04),
    MODEL(0x04abc), MODEL(0x04abc), MODEL(0x04abc), MODEL(0x04abc),
    MODEL(0x04abc), MODEL(0x04abc), MODEL(0x04abc), MODEL(0x04abc),
    MODEL(0x09374), MODEL(0x097d4), MODEL(0x034e4), MODEL(0x0732c),
    MODEL(0x0151c)};

Motion *player_effect_motions[PLAYER_EFFECT_COUNT] = {MOTION(0x0a1c8),
                                                      MOTION(0x0a8e8),
                                                      MOTION(0x0b4f8),
                                                      0,
                                                      0,
                                                      0,
                                                      MOTION(0x09d08),
                                                      MOTION(0x0a500),
                                                      MOTION(0x09dd0),
                                                      MOTION(0x09e98),
                                                      MOTION(0x09f60),
                                                      MOTION(0x0a028),
                                                      MOTION(0x0a5c8),
                                                      MOTION(0x0a690),
                                                      MOTION(0x0dfc8),
                                                      MOTION(0x0a990),
                                                      MOTION(0x0b9f0),
                                                      MOTION(0x0c558),
                                                      MOTION(0x0c620),
                                                      MOTION(0x0c7b0),
                                                      0,
                                                      0,
                                                      0,
                                                      0,
                                                      0,
                                                      0,
                                                      0,
                                                      0,
                                                      0,
                                                      0,
                                                      0,
                                                      0,
                                                      0,
                                                      0,
                                                      0,
                                                      0,
                                                      MOTION(0x0d318),
                                                      MOTION(0x0de70),
                                                      MOTION(0x0e8f4),
                                                      MOTION(0x0f4f4),
                                                      MOTION(0x0c6e8)};

/* four tables of 11 pointers, 44 bytes apart in member 16, each indexed by
 * gesture ID. a graffiti prompt shows gesture_models and gesture_motions, and
 * drop_graffiti_prompt swaps it over to the dropped_ pair */
Model **gesture_models = (Model **)(player_effect_buffer + 0x15654);
Motion **gesture_motions = (Motion **)(player_effect_buffer + 0x15680);
Model **dropped_gesture_models = (Model **)(player_effect_buffer + 0x156ac);
Motion **dropped_gesture_motions = (Motion **)(player_effect_buffer + 0x156d8);

EffectCamera **effect_cameras =
    (EffectCamera **)(player_effect_buffer + 0x190c0);
int effect_cameras_reserved = 0;
