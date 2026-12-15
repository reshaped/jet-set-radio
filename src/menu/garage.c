#include "archives/buffers.h"
#include "menu/garage_assets.h"
#include "textures/interface.h"
#include "motion/motion.h"
#include "textures/texture.h"

/* the garage archive's data loads into demo_buffer. these tables point at
 * its slots */
#define MODEL(offset) ((Model **)(demo_buffer + (offset)))
#define MOTION(offset) ((Motion **)(demo_buffer + (offset)))
#define TRACK(offset) ((KeyMotion **)(demo_buffer + (offset)))
#define TEX(id) (&garage_02_set_##id)

Model **garage_room_model = MODEL(0x000);
TextureList *garage_texture = TEX(008);
KeyMotion **garage_room_motion = TRACK(0x004);

Camera garage_camera = {
#include "content/garage_camera.inc"
};

static Camera character_cameras[11] = {
#include "content/garage_character_cameras.inc"
};

Camera garage_challenge_camera = {
#include "content/garage_alt_camera.inc"
};

TextureList *garage_character_textures[GARAGE_SKATERS] = {
    TEX(004), TEX(009), TEX(003), TEX(002), TEX(001),
    TEX(013), TEX(021), TEX(000), TEX(022), TEX(015),
    TEX(012), TEX(010), TEX(011), TEX(006), TEX(017),
};

TextureList *garage_challenge_textures[GARAGE_SKATERS] = {
    TEX(004), TEX(009), TEX(003), TEX(002), TEX(001),
    TEX(013), TEX(021), TEX(000), TEX(022), TEX(015),
    TEX(012), TEX(010), TEX(014), TEX(006), TEX(017),
};

/* a skater without a model, motion or track points at empty, which reads as
 * null */
static union {
    Model *model;
    Motion *motion;
    KeyMotion *track;
} empty = {0};

Model **garage_origins[GARAGE_SKATERS] = {
    MODEL(0x1c4), MODEL(0x1c8), MODEL(0x1cc), MODEL(0x1d0), MODEL(0x1d4),
    MODEL(0x1d8), MODEL(0x1dc), MODEL(0x1e0), MODEL(0x1e4), MODEL(0x1e8),
    MODEL(0x1ec), MODEL(0x1f0), MODEL(0x1f4), &empty.model, MODEL(0x098),
};

Model **garage_character_models[GARAGE_SKATERS] = {
    MODEL(0x1f8), MODEL(0x1fc), MODEL(0x200), MODEL(0x204), MODEL(0x208),
    MODEL(0x20c), MODEL(0x210), MODEL(0x214), MODEL(0x218), MODEL(0x21c),
    MODEL(0x220), MODEL(0x224), MODEL(0x228), MODEL(0x22c), MODEL(0x230),
};

Model **garage_challenge_models[GARAGE_SKATERS] = {
    MODEL(0x1f8), MODEL(0x1fc), MODEL(0x200), MODEL(0x204), MODEL(0x208),
    MODEL(0x20c), MODEL(0x210), MODEL(0x214), MODEL(0x218), MODEL(0x21c),
    MODEL(0x220), MODEL(0x224), MODEL(0x234), MODEL(0x22c), MODEL(0x230),
};

Model **garage_overlay_models[GARAGE_SKATERS] = {
    MODEL(0x238), MODEL(0x23c), MODEL(0x240), MODEL(0x244), MODEL(0x248),
    MODEL(0x24c), MODEL(0x250), MODEL(0x254), MODEL(0x258), MODEL(0x25c),
    &empty.model, &empty.model, &empty.model, &empty.model, MODEL(0x260),
};

Motion **garage_idle_motions_a[GARAGE_SKATERS] = {
    MOTION(0x268), MOTION(0x26c), MOTION(0x270), MOTION(0x274), MOTION(0x278),
    MOTION(0x27c), MOTION(0x280), MOTION(0x284), MOTION(0x288), MOTION(0x28c),
    &empty.motion, &empty.motion, &empty.motion, &empty.motion, MOTION(0x2b8),
};

Motion **garage_idle_motions_b[GARAGE_SKATERS] = {
    MOTION(0x290), MOTION(0x294), MOTION(0x298), MOTION(0x29c), MOTION(0x2a0),
    MOTION(0x2a4), MOTION(0x2a8), MOTION(0x2ac), MOTION(0x2b0), MOTION(0x2b4),
    &empty.motion, &empty.motion, &empty.motion, &empty.motion, MOTION(0x2b8),
};

Motion **garage_select_motions[GARAGE_SKATERS] = {
    MOTION(0x2bc), MOTION(0x2c0), MOTION(0x2c4), MOTION(0x2c8), MOTION(0x2cc),
    MOTION(0x2d0), MOTION(0x2d4), MOTION(0x2d8), MOTION(0x2dc), MOTION(0x2e0),
    &empty.motion, &empty.motion, &empty.motion, &empty.motion, MOTION(0x2e4),
};

Motion **garage_challenge_motions[GARAGE_SKATERS] = {
    MOTION(0x2e8), MOTION(0x2ec), MOTION(0x2f0), MOTION(0x2f4), MOTION(0x2f8),
    MOTION(0x2fc), MOTION(0x300), MOTION(0x304), MOTION(0x308), MOTION(0x30c),
    &empty.motion, &empty.motion, MOTION(0x310), &empty.motion, &empty.motion,
};

Motion **garage_active_motions[GARAGE_SKATERS] = {0};
float garage_frames[GARAGE_SKATERS] = {0};

Camera *garage_character_cameras[GARAGE_SKATERS] = {&character_cameras[0],
                                                    &character_cameras[1],
                                                    &character_cameras[2],
                                                    &character_cameras[3],
                                                    &character_cameras[4],
                                                    &character_cameras[5],
                                                    &character_cameras[6],
                                                    &character_cameras[7],
                                                    &character_cameras[8],
                                                    &character_cameras[9],
                                                    0,
                                                    0,
                                                    0,
                                                    0,
                                                    &character_cameras[10]};

KeyMotion **garage_camera_tracks[GARAGE_SKATERS] = {
    TRACK(0x314), TRACK(0x318), TRACK(0x31c), TRACK(0x320), TRACK(0x324),
    TRACK(0x328), TRACK(0x32c), TRACK(0x330), TRACK(0x334), TRACK(0x338),
    &empty.track, &empty.track, &empty.track, &empty.track, TRACK(0x33c),
};
