/* initialized data of several owners, in the image's order. the tables at its
 * end hold the game_buffer slots of the HUD's digits, separators and countdown
 * models */
#pragma aligndata8(event_resources)
#pragma aligndata8(event_enabled)
#include "archives/buffers.h"
#include "camera/camera_parent.h"
#include "motion/angles.h"
#include "collision/body_model.h"
#include "draw/sprites.h"
#include "draw/game_buffer.h"

Vec3 stage2_mirror_axis = {1.0F, 0, 0};

/* the collision bodies of a spray can's two variants, each one sphere at the
 * model's origin. the number in a sphere's name is its body's
 * CollisionModel.mask */
#pragma aligndata8(effect_sphere_20)
static BoundingSphere effect_sphere_20 = {{0, 0, 0}, 5.0F};
CollisionModel spray_can_body_0 = {
    SHAPE_SPHERE, 20, &effect_sphere_20, 0, {0, 0, 0}, {0, 0, 0}, {1, 1, 1}};
static BoundingSphere effect_sphere_21 = {{0, 0, 0}, 7.5F};
CollisionModel spray_can_body_1 = {
    SHAPE_SPHERE, 21, &effect_sphere_21, 0, {0, 0, 0}, {0, 0, 0}, {1, 1, 1}};

/* nothing reads effect_scale */
float effect_scale = 0.5F;
Vec3 spray_launch_vector = {0, -10000.0F, 0};
float spray_launch_force = 100.0F;
float spray_spring_stiffness = 0.1F;
int spray_spin_step = 60 * ANGLE_FULL_TURN / 360;

EventData *event_resources = (EventData *)event_buffer;
signed char event_enabled = 1;

/* the address of the pointer at a byte offset in game_buffer */
#define SPRITE_SLOT(offset) ((SpriteSlot)(game_buffer + (offset)))
#define MODEL_SLOT(offset) ((Model **)(game_buffer + (offset)))

/* each digit style's sprites by digit, ending with a null. the third style
 * has an eleventh sprite */
#pragma aligndata8(game_digits_0)
static SpriteSlot game_digits_0[11] = {
    SPRITE_SLOT(0x278),
    SPRITE_SLOT(0x27c),
    SPRITE_SLOT(0x280),
    SPRITE_SLOT(0x284),
    SPRITE_SLOT(0x288),
    SPRITE_SLOT(0x28c),
    SPRITE_SLOT(0x290),
    SPRITE_SLOT(0x294),
    SPRITE_SLOT(0x298),
    SPRITE_SLOT(0x29c),
    0,
};
static SpriteSlot game_digits_1[11] = {
    SPRITE_SLOT(0x248),
    SPRITE_SLOT(0x24c),
    SPRITE_SLOT(0x250),
    SPRITE_SLOT(0x254),
    SPRITE_SLOT(0x258),
    SPRITE_SLOT(0x25c),
    SPRITE_SLOT(0x260),
    SPRITE_SLOT(0x264),
    SPRITE_SLOT(0x268),
    SPRITE_SLOT(0x26c),
    0,
};
static SpriteSlot game_digits_2[12] = {
    SPRITE_SLOT(0x2a0), SPRITE_SLOT(0x2a4), SPRITE_SLOT(0x2a8),
    SPRITE_SLOT(0x2ac), SPRITE_SLOT(0x2b0), SPRITE_SLOT(0x2b4),
    SPRITE_SLOT(0x2b8), SPRITE_SLOT(0x2bc), SPRITE_SLOT(0x2c0),
    SPRITE_SLOT(0x2c4), SPRITE_SLOT(0x2c8), 0,
};
SpriteSlot *digit_sprites[4] = {game_digits_0, game_digits_1, game_digits_2, 0};

/* each style's two separators, the same slots in all three */
static SpriteSlot game_separators[3][3] = {
    {SPRITE_SLOT(0x270), SPRITE_SLOT(0x274), 0},
    {SPRITE_SLOT(0x270), SPRITE_SLOT(0x274), 0},
    {SPRITE_SLOT(0x270), SPRITE_SLOT(0x274), 0}};
SpriteSlot *separator_sprites[4] = {game_separators[0], game_separators[1],
                                    game_separators[2], 0};

/* the timer's place on the screen in each of its modes */
#pragma aligndata8(timer_positions)
Vec3 timer_positions[3] = {
    {600.0F, 32.0F, -0.15F}, {600.0F, 32.0F, -0.15F}, {430.0F, 178.0F, -0.15F}};
/* the four countdown models, ending with a null */
Model **countdown_models[5] = {MODEL_SLOT(0x1bc), MODEL_SLOT(0x1c4),
                               MODEL_SLOT(0x1cc), MODEL_SLOT(0x1d4), 0};
