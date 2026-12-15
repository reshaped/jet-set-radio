/* pointers into the enemies' data, grouped by the bank or ENEMY.AFS member
 * that holds it. a bank's enemy_rebase entry moves the pointers into its data
 * whenever the bank is read into a slot */
#ifndef JGR_ENEMY_RESOURCES_H
#define JGR_ENEMY_RESOURCES_H

#include "archives/enemy_cache.h"
#include "archives/relocate.h"
#include "textures/texture.h"

/* enemy_effect_motions and enemy_effect_sounds are indexed by EnemyType. a
 * type that starts an effect needs its motion entry set */
extern Motion **enemy_effect_motions[ENEMY_EFFECT_TYPES];
extern int enemy_effect_sounds[ENEMY_EFFECT_TYPES];
extern Vec3 enemy_effect_positions[2];
extern JointPoints *enemy_effect_targets;

/* ENEMY_POLICE's bank */
extern Model *police_models[1];
extern Model *police_lod_model;
extern Model *police_vehicle;
extern Model *police_vehicle_alt;
extern TextureList *police_texture;
extern Motion *police_motions[38];

/* ENEMY_RIOT_POLICE's bank */
extern TextureList *riot_police_texture;
extern Model *riot_police_models[1];
extern Model *riot_police_vehicle;
extern Model *riot_police_model_alt;
extern Model *riot_police_vehicle_alt;
extern Model *riot_police_part_models[2];
extern Model *riot_police_model_pair_b[2];
extern Model *riot_police_model_pair_c[2];
extern Model *riot_police_model_pair_d[2];
extern Motion *riot_police_motions[37];
extern Motion *riot_police_part_motions[3];
extern struct CollisionModel *riot_police_nodes[2];

/* ENEMY_DOG's bank */
extern Model *dog_models[1];
extern Model *dog_model_alt;
extern Model *dog_shadow;
extern TextureList *dog_texture;
extern Motion *dog_motions[15];

/* ENEMY_KILLER's bank */
extern Model *killer_models[1];
extern Model *killer_model_alt;
extern Model *killer_vehicle;
extern Model *killer_vehicle_alt;
extern TextureList *killer_texture;
extern Motion *killer_motions[34];

/* ENEMY_BOMBER's bank */
extern Model *bomb_models[1];
extern Model *bomb_model_a_alt;
extern Model *bomb_model_b;
extern Model *bomb_model_b_alt;
extern Model *bomb_extra_model;
extern TextureList *bomb_texture;
extern Motion *bomb_motions[27];
extern Motion *bomb_extra_motion;

/* ENEMY_STRONGMAN's bank */
extern Model *karate_models[1];
extern Model *karate_lod_model;
extern Model *karate_raised_model;
extern Model *karate_raised_lod_model;
extern Model *karate_low_model;
extern Model *karate_low_lod_model;
extern Model *karate_shadow;
extern Model *karate_extra_model;
extern TextureList *karate_texture;
extern TextureList *karate_extra_texture;
extern Motion *karate_motions[28];
extern Motion *karate_extra_motions[4];

/* ENEMY_PARACHUTIST's bank */
extern TextureList *parachutist_texture;
extern Model *parachutist_models[1];
extern Model *parachutist_model_alt;
extern Model *parachutist_part_models[1];
extern Model *parachutist_part_model_alt;
extern Model *parachutist_extra_models[1];
extern Model *parachutist_extra_model_alt;
extern Model *parachutist_detail_models[1];
extern Model *parachutist_detail_alt;
extern Motion *parachutist_motions[36];
extern Motion *parachutist_part_motion;
extern Motion *parachutist_extra_motion;

/* ENEMY_ROCKET's bank */
extern Model *rocket_model_a;
extern Model *rocket_model_b;
extern Model *rocket_model_c;
extern Model *rocket_model_d;
extern Model *rocket_shadow;
extern Model *rocket_part_model_a;
extern Model *rocket_part_model_b;
extern TextureList *rocket_texture;
extern TextureList *rocket_part_texture;
extern Motion *rocket_motions[22];
extern Motion *rocket_part_motions[4];

/* ENEMY_FLAME's bank */
extern Model *fire_squad_models[1];
extern Model *fire_squad_lod;
extern Model *fire_squad_fast_model;
extern Model *fire_squad_fast_lod;
extern Model *fire_squad_part_models[4];
extern Model *fire_squad_tip_models[5];
extern TextureList *fire_squad_texture;
extern TextureList *fire_squad_part_texture;
extern Motion *fire_squad_motions[36];

/* ENEMY_SNIPER's bank */
extern Model *sniper_model_a;
extern Model *sniper_model_b;
extern TextureList *sniper_texture;
extern Motion *sniper_motions[14];

/* ENEMY_ONISHIMA's bank */
extern Model *onishima_model_a;
extern Model *onishima_model_b;
extern Model *onishima_model_c;
extern Model *onishima_model_d;
extern TextureList *onishima_texture;
extern Motion *onishima_motions[25];

/* ENEMY_TANK's bank */
extern Model *tank_models[1];
extern Model *tank_lod_model;
extern Model *tank_shadow;
extern Model *tank_part_models[1];
extern Model *tank_part_lod_model;
extern Model *tank_first_model;
extern Model *tank_second_model;
extern TextureList *tank_texture;
extern TextureList *tank_part_texture;
extern TextureList *tank_detail_textures[1];
extern TextureList *tank_second_texture;
extern Motion *tank_motions[21];
extern Motion *tank_part_motions[4];
extern Motion *tank_first_motion;
extern Motion *tank_second_motion;
extern struct CollisionModel *tank_nodes[1];
extern struct CollisionModel *tank_second_node;

/* ENEMY_PATROL_CAR's bank. part motion i plays on part model i, and each part
 * table ends in a null entry, where rebase_patrol_car stops */
extern Model *patrol_car_models[1];
extern Model *patrol_car_model_alt;
extern Model *patrol_car_model_detail;
extern Model *patrol_car_model_secondary;
extern Model *patrol_car_shadow;
extern Model *patrol_car_extra_models[1];
extern Model *patrol_car_extra_alt;
extern Model *patrol_car_extra_shadow;
extern Model *patrol_car_part_models[4];
extern Model *patrol_car_detail_model;
extern TextureList *patrol_car_model_textures[1];
extern TextureList *patrol_car_texture_detail;
extern TextureList *patrol_car_extra_texture;
extern TextureList *patrol_car_part_texture;
extern Motion *patrol_car_motions[17];
extern Motion *patrol_car_extra_motion;
extern Motion *patrol_car_part_motions[4];
extern Motion *patrol_car_detail_motion;
extern struct CollisionModel *patrol_car_nodes[1];
extern struct CollisionModel *patrol_car_vehicle_node;
extern struct CollisionModel *patrol_car_trail_node;
extern struct CollisionModel *patrol_car_extra_node;

/* ENEMY_POLICE_BIKE's bank. part motion i plays on part model i, and each
 * part table ends in a null entry, where rebase_police_bike stops */
extern Model *police_bike_models[1];
extern Model *police_bike_model_alt;
extern Model *police_bike_model_detail;
extern Model *police_bike_model_secondary;
extern Model *police_bike_shadow;
extern Model *police_bike_part_models[4];
extern TextureList *police_bike_model_textures[1];
extern TextureList *police_bike_texture_detail;
extern TextureList *police_bike_part_texture;
extern Motion *police_bike_motions[17];
extern Motion *police_bike_part_motions[4];
extern struct CollisionModel *police_bike_nodes[1];
extern struct CollisionModel *police_bike_vehicle_node;

/* ENEMY_HELICOPTER's bank */
extern Model *helicopter_models[1];
extern Model *helicopter_secondary;
extern Model *helicopter_alternate;
extern Model *helicopter_alternate_low;
extern Model *helicopter_shadow;
extern Model *helicopter_detail_model;
extern Model *helicopter_extra_models[1];
extern Model *helicopter_extra_model_1;
extern Model *helicopter_part_models[9];
extern TextureList *helicopter_model_textures[1];
extern TextureList *helicopter_alternate_textures;
extern TextureList *helicopter_detail_texture;
extern TextureList *helicopter_extra_textures[1];
extern TextureList *helicopter_flash_textures;
extern TextureList *helicopter_part_texture;
extern Motion *helicopter_motions[8];
extern Motion *helicopter_extra_motions[3];
extern Motion *helicopter_detail_motion;
extern Motion *helicopter_extra_pair_motions[1];
extern Motion *helicopter_extra_pair_motion_1;
extern Motion *helicopter_part_motions[9];
extern struct CollisionModel *helicopter_nodes[1];
extern struct CollisionModel *helicopter_group_node;

/* ENEMY_SEDAN's bank */
extern Model *sedan_models[1];
extern Model *sedan_model_alt;
extern Model *sedan_model_detail;
extern Model *sedan_model_secondary;
extern Model *sedan_shadow;
extern Model *sedan_part_models[4];
extern Model *sedan_detail_model;
extern TextureList *sedan_model_textures[1];
extern TextureList *sedan_texture_detail;
extern TextureList *sedan_part_texture;
extern Motion *sedan_motions[16];
extern Motion *sedan_part_motions[4];
extern Motion *sedan_detail_motion;
extern struct CollisionModel *sedan_nodes[1];
extern struct CollisionModel *sedan_vehicle_node;

/* ENEMY_HEAVY_HELICOPTER's bank */
extern Model *alternate_helicopter_models[1];
extern Model *alternate_helicopter_secondary;
extern Model *alternate_helicopter_alternate;
extern Model *alternate_helicopter_alternate_low;
extern Model *alternate_helicopter_shadow;
extern Model *alternate_helicopter_detail_model;
extern Model *alternate_helicopter_extra_models[1];
extern Model *alternate_helicopter_extra_model_1;
extern Model *alternate_helicopter_part_models[9];
extern TextureList *alternate_helicopter_model_textures[1];
extern TextureList *alternate_helicopter_alternate_textures;
extern TextureList *alternate_helicopter_detail_texture;
extern TextureList *alternate_helicopter_extra_textures[1];
extern TextureList *alternate_helicopter_flash_textures;
extern TextureList *alternate_helicopter_part_texture;
extern Motion *alternate_helicopter_motions[8];
extern Motion *alternate_helicopter_extra_motions[3];
extern Motion *alternate_helicopter_detail_motion;
extern Motion *alternate_helicopter_extra_pair_motions[1];
extern Motion *alternate_helicopter_extra_pair_motion_1;
extern Motion *alternate_helicopter_part_motions[9];
extern struct CollisionModel *alternate_helicopter_nodes[1];
extern struct CollisionModel *alternate_helicopter_group_node;

/* ENEMY_LOVE_SHOCKERS's bank */
extern Model *love_shockers_first_model;
extern Model *love_shockers_main_model;
extern Model *love_shockers_second_model;
extern Model *love_shockers_third_model;
extern TextureList *love_shockers_model_textures[3];
extern TextureList *love_shockers_extra_texture;
extern Motion *love_shockers_motions[3];

/* ENEMY_POISON_JAM's bank */
extern Model *poison_jam_first_model;
extern Model *poison_jam_main_model;
extern Model *poison_jam_second_model;
extern Model *poison_jam_third_model;
extern TextureList *poison_jam_model_textures[3];
extern TextureList *poison_jam_extra_texture;
extern Motion *poison_jam_motions[3];

/* ENEMY_NOISE_TANKS's bank */
extern Model *noise_tanks_first_model;
extern Model *noise_tanks_main_model;
extern Model *noise_tanks_second_model;
extern Model *noise_tanks_third_model;
extern TextureList *noise_tanks_model_textures[3];
extern TextureList *noise_tanks_extra_texture;
extern Motion *noise_tanks_motions[3];

/* ENEMY_TURBAN's bank */
extern Model *turban_models[1];
extern Model *turban_lod_model;
extern Model *turban_extra_model;
extern TextureList *turban_texture;
extern Motion *turban_motions[32];

/* ENEMY_ELECTRIC's bank */
extern Model *denki_models[1];
extern Model *denki_lod_model;
extern Model *denki_extra_model;
extern Model *denki_part_models[3];
extern Model *denki_detail_model;
extern TextureList *denki_texture;
extern TextureList *denki_part_texture;
extern TextureList *denki_detail_texture;
extern Motion *denki_motions[6];
extern Motion *denki_extra_motions[1];
extern Motion *denki_extra_motion_1;
extern Motion *denki_detail_motion;

/* ENEMY.AFS member 45, which each stage's reads put in enemy_shared_buffer */
extern Model *enemy_shared_shadow;
extern Model *enemy_shared_model;
extern Model *enemy_shared_model_a;
extern Model *enemy_shared_model_b;
extern Model *enemy_shared_model_c;
extern Model *enemy_shared_model_d;
extern Model *enemy_shared_model_e;
extern Model *enemy_shared_extra_model;
extern Model *enemy_shared_part_0_model;
extern Model *enemy_shared_part_1_model;
extern Model *enemy_shared_part_2_model;
extern Model *enemy_shared_part_3_model;
extern Model *enemy_shared_part_models[2];
extern Motion *enemy_shared_motion;
extern Motion *enemy_shared_motion_a;
extern Motion *enemy_shared_motion_b;
extern Motion *enemy_shared_motion_c;
extern Motion *enemy_shared_motion_d;
extern Motion *enemy_shared_motion_e;
extern Motion *enemy_shared_part_0_motion;
extern Motion *enemy_shared_part_1_motion;
extern Motion *enemy_shared_part_2_motion;
extern Motion *enemy_shared_part_3_motion;
extern TextureList *enemy_shared_texture;
extern TextureList *enemy_shared_extra_texture;
extern TextureList *enemy_shared_part_0_texture;
extern TextureList *enemy_shared_part_1_texture;
extern TextureList *enemy_shared_part_2_texture;
extern TextureList *enemy_shared_part_3_texture;
extern TextureList *enemy_shared_part_texture;

/* pedestrians. every crowd's models and motions point into
 * STAGE_ENEMY_BUFFER, where a stage reads one crowd's ENEMY.AFS member. only
 * that crowd's are valid */
extern Model *crowd_a_models[45];
extern TextureList *crowd_a_model_textures[24];
extern Motion *crowd_a_motions[27];
extern Motion *crowd_a_extra_motions[9];

extern Model *crowd_b_models[56];
extern TextureList *crowd_b_model_textures[56];
extern Motion *crowd_b_motions[27];
extern Motion *crowd_b_extra_motions[9];

extern Model *crowd_c_models[59];
extern TextureList *crowd_c_model_textures[59];
extern Motion *crowd_c_motions[27];
extern Motion *crowd_c_extra_motions[9];

extern Model *crowd_e_models[17];
extern TextureList *crowd_e_model_textures[17];
extern Motion *crowd_e_motions[27];
extern Motion *crowd_e_extra_motions[10];

/* rebase_police, rebase_riot_police and rebase_fire_squad fill these with a
 * copy of their bank's motion table, a few entries replaced */
extern Motion *police_vehicle_motions[37];
extern Motion *riot_police_vehicle_motions[36];
extern Motion *fire_squad_fast_motions[35];

#endif
