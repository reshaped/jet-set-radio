#ifndef JGR_AREA_PICKUP_H
#define JGR_AREA_PICKUP_H

#include "object/area_spawns.h"
#include "stages/motion_prop.h"
#include "effect/effect_motion.h"
#include "player/player_assets.h"

enum SprayCanState { SPRAY_CAN_ACTIVE, SPRAY_CAN_RESPAWN, SPRAY_CAN_REMOVE };

enum PickupState { PICKUP_ACTIVE, PICKUP_REMOVE };

/* the part of an effect task that a pickup reads, its finished flag. no
 * pickup has one: the inits clear pickup->effect, and nothing sets it */
typedef struct {
    Task task;
    unsigned char effect_work[0xa8 - 0x6c];
    int finished;
} PickupEffect;

typedef struct {
    Task task;
    union {
        HealthSpawn *item;
        GraffitiSpawn *graffiti;
    } spawn;
    int state;
    unsigned variant;
    union {
        int graffiti_id;
        int temporary;
    } value;
    Model *models[2];
    TextureList *textures[2];
    Motion *motions[2];
    Model *model;
    TextureList *texture;
    Motion *motion;
    Model *extra_model;
    Motion *extra_motion;
    Vec3 position;
    float scale, frame;
    CollisionBody *body;
    Hit *hit;
    PickupEffect *effect;
    int reserved, active;
} AreaPickup;

typedef struct {
    Task task;
    int state, variant, transient;
    Model *far_model, *near_model;
    TextureList *far_textures, *near_textures;
    Motion *far_motion, *near_motion;
    Model *model;
    TextureList *textures;
    Motion *motion;
    Model *extra_model;
    Motion *extra_motion;
    Vec3 position;
    float scale, frame;
    unsigned timer;
    CollisionBody *body;
    Hit *hits;
    SoundEffect *sound;
    int reserved, sound_id;
} SprayCan;

/* collision spheres. a graffiti pickup takes graffiti_bodies[variant], or
 * graffiti_bodies[0] past 2. a health pickup takes small_health_body for
 * variant 0 and large_health_body for any other */
extern CollisionModel *graffiti_bodies[3];
extern CollisionModel small_health_body, large_health_body;

/* collect spawn's design: its area no longer starts it, and commit_graffiti
 * unlocks it. spawn may be null */
void collect_graffiti(GraffitiSpawn *spawn);
void register_graffiti_pickup(AreaPickup *pickup);
void register_item_pickup(AreaPickup *pickup);

/* a collected can comes back after two minutes, but a transient one, as
 * emit_spray_can drops, is deleted */
void init_spray_can(SprayCan *item, SprayCanSpawn *spawn);
void init_transient_spray_can(SprayCan *item, SprayCanSpawn *spawn);
void update_spray_can(SprayCan *item);
void draw_spray_can(SprayCan *item);
void destroy_spray_can(SprayCan *item);
void init_item_pickup(AreaPickup *pickup, HealthSpawn *spawn);
void init_temporary_item(AreaPickup *pickup, HealthSpawn *spawn);
void update_item_pickup(AreaPickup *pickup);
void draw_item_pickup(AreaPickup *pickup);
void destroy_item_pickup(AreaPickup *pickup);
void init_graffiti_pickup(AreaPickup *pickup, GraffitiSpawn *spawn);
void update_graffiti_pickup(AreaPickup *pickup);
void draw_graffiti_pickup(AreaPickup *pickup);
void destroy_graffiti_pickup(AreaPickup *pickup);

/* put player effect asset id in the models, textures and motions of the
 * AreaPickup named pickup. each array takes it at index 0 and 1. clear its
 * extra model and motion. nothing reads index 1 of the three arrays */
#define SET_PICKUP_ASSETS(id)                                                  \
    pickup->models[0] = player_effect_models[id];                              \
    pickup->models[1] = player_effect_models[id];                              \
    pickup->extra_model = 0;                                                   \
    pickup->textures[0] = effect_texture(id);                                  \
    pickup->textures[1] = effect_texture(id);                                  \
    pickup->motions[0] = player_effect_motions[id];                            \
    pickup->motions[1] = player_effect_motions[id];                            \
    pickup->extra_motion = 0

/* a spray can's sphere: spray_can_body_0 for variant 0, spray_can_body_1 for
 * any other */
extern CollisionModel spray_can_body_0, spray_can_body_1;

#endif
