#include "archives/buffers.h"
#include "enemy/enemy_resources.h"
#include "textures/enemy.h"
#include "archives/relocate.h"
#include "archives/enemy_cache.h"

static EnemyPart enemy_parts[] = {
    {&enemy_shared_model_a, &enemy_shared_texture, &enemy_shared_motion_a},
    {&enemy_shared_model_b, &enemy_shared_texture, &enemy_shared_motion_b},
    {&enemy_shared_model_c, &enemy_shared_texture, &enemy_shared_motion_c},
    {&enemy_shared_model_c, &enemy_shared_texture, &enemy_shared_motion_c},
    {&riot_police_part_models[0], 0, &riot_police_part_motions[0]},
    {&riot_police_model_pair_b[0], 0, &riot_police_part_motions[1]},
    {&riot_police_model_pair_c[0], 0, &riot_police_part_motions[0]},
    {&riot_police_model_pair_d[0], 0, &riot_police_part_motions[1]},
    {&enemy_shared_part_0_model, &enemy_shared_part_0_texture,
     &enemy_shared_part_0_motion},
    {&enemy_shared_part_1_model, &enemy_shared_part_1_texture,
     &enemy_shared_part_1_motion},
    {&enemy_shared_part_2_model, &enemy_shared_part_2_texture,
     &enemy_shared_part_2_motion},
    {&enemy_shared_part_3_model, &enemy_shared_part_3_texture,
     &enemy_shared_part_3_motion},
    {&enemy_shared_part_models[0], &enemy_shared_part_texture, 0},
    {&enemy_shared_part_models[1], &enemy_shared_part_texture, 0},
    {&enemy_shared_model_b, &enemy_shared_texture, &enemy_shared_motion_b},
    {&parachutist_part_models[0], &parachutist_texture,
     &parachutist_part_motion},
    {&enemy_shared_model_b, &enemy_shared_texture, &enemy_shared_motion_b},
    {&rocket_part_model_a, &rocket_part_texture, &rocket_part_motions[0]},
    {&fire_squad_part_models[0], &fire_squad_part_texture, 0},
    {&fire_squad_part_models[1], &fire_squad_part_texture, 0},
    {&fire_squad_part_models[2], &fire_squad_part_texture, 0},
    {&fire_squad_part_models[3], &fire_squad_part_texture, 0},
    {&fire_squad_tip_models[0], &fire_squad_part_texture, 0},
    {&fire_squad_tip_models[1], &fire_squad_part_texture, 0},
    {&denki_part_models[0], &denki_part_texture, 0},
    {&denki_detail_model, &denki_detail_texture, &denki_detail_motion},
};

EnemyResources enemy_resources[] = {
    {&police_models[0], &police_texture, &enemy_shared_shadow, 0, 0},
    {&riot_police_models[0], &riot_police_texture, &enemy_shared_shadow, 0, 0},
    {&dog_models[0], &dog_texture, &dog_shadow, 0, 0},
    {&riot_police_vehicle, &riot_police_texture, &enemy_shared_shadow, 5,
     &enemy_parts[3]},
    {&killer_models[0], &killer_texture, &enemy_shared_shadow, 0, 0},
    {&bomb_model_b, &bomb_texture, &enemy_shared_shadow, 4, &enemy_parts[8]},
    {&karate_models[0], &karate_texture, &karate_shadow, 0, 0},
    {&parachutist_models[0], &parachutist_texture, &enemy_shared_shadow, 2,
     &enemy_parts[14]},
    {&rocket_model_a, &rocket_texture, &rocket_shadow, 2, &enemy_parts[16]},
    {&fire_squad_models[0], &fire_squad_texture, &enemy_shared_shadow, 6,
     &enemy_parts[18]},
    {&tank_models[0], &tank_texture, &tank_shadow, 0, 0},
    {&patrol_car_models[0], &patrol_car_model_textures[0], &patrol_car_shadow,
     0, 0},
    {&police_bike_models[0], &police_bike_model_textures[0],
     &police_bike_shadow, 0, 0},
    {&helicopter_models[0], &helicopter_model_textures[0], &helicopter_shadow,
     0, 0},
    {&sedan_models[0], &sedan_model_textures[0], &sedan_shadow, 0, 0},
    {&alternate_helicopter_models[0], &alternate_helicopter_model_textures[0],
     &alternate_helicopter_shadow, 0, 0},
    {&sniper_model_a, &sniper_texture, &enemy_shared_shadow, 1,
     &enemy_parts[2]},
    {&onishima_model_a, &onishima_texture, &enemy_shared_shadow, 1,
     &enemy_parts[0]},
    {&love_shockers_main_model, &love_shockers_model_textures[0],
     &enemy_shared_shadow, 0, 0},
    {&poison_jam_main_model, &poison_jam_model_textures[0],
     &enemy_shared_shadow, 0, 0},
    {&noise_tanks_main_model, &noise_tanks_model_textures[0],
     &enemy_shared_shadow, 0, 0},
    {&turban_models[0], &turban_texture, &enemy_shared_shadow, 0, 0},
    {&denki_models[0], &denki_texture, &enemy_shared_shadow, 2,
     &enemy_parts[24]},
    {&bomb_models[0], &bomb_texture, &enemy_shared_shadow, 4, &enemy_parts[8]},
    {&rocket_model_c, &rocket_texture, &rocket_shadow, 2, &enemy_parts[16]},
    {&fire_squad_fast_model, &fire_squad_texture, &enemy_shared_shadow, 0, 0},
};

/* get_enemy_resources returns this for ENEMY_CHAIN, which loads no bank. its
 * six parts all lie in ENEMY.AFS member 45 */
EnemyResources enemy_shared_parts = {0, 0, 0, 6, &enemy_parts[8]};

/* indexed by EnemyType. enemy_resources keeps ENEMY_RIOT_WIDE's entry before
 * ENEMY_KILLER's. get_enemy_resources reads entry 32 for
 * ENEMY_HEAVY_HELICOPTER_ALT, past the end. in the original that is
 * police_motions[0], the sixth pointer defined below */
EnemyResources *enemy_by_type[] = {
    &enemy_resources[0],  &enemy_resources[1],  &enemy_resources[2],
    &enemy_resources[4],  &enemy_resources[3],  &enemy_resources[5],
    &enemy_resources[6],  &enemy_resources[7],  &enemy_resources[8],
    &enemy_resources[9],  &enemy_resources[10], &enemy_resources[11],
    &enemy_resources[12], &enemy_resources[13], &enemy_resources[14],
    &enemy_resources[15], &enemy_resources[16], &enemy_resources[17],
    &enemy_resources[18], &enemy_resources[19], &enemy_resources[20],
    &enemy_resources[21], &enemy_resources[22], &enemy_resources[23],
    &enemy_resources[24], &enemy_resources[25], 0,
};

/* MODEL, MOTION and NODE address a bank's data as read to slot 0, at the
 * start of enemy_buffer. the bank's enemy_rebase entry moves them to the slot
 * it is read into */
#define MODEL(offset) ((Model *)(enemy_buffer + (offset)))
#define MOTION(offset) ((Motion *)(enemy_buffer + (offset)))
#define NODE(offset) ((struct CollisionModel *)(enemy_buffer + (offset)))

Model *police_models[1] = {MODEL(0x02d18)};
Model *police_lod_model = MODEL(0x048e4);
Model *police_vehicle = MODEL(0x07a34);
Model *police_vehicle_alt = MODEL(0x09858);
TextureList *police_texture = &police_set_000;
Motion *police_motions[38] = {
#include "content/police_motions.inc"
};

TextureList *riot_police_texture = &riot_police_set_000;
Model *riot_police_models[1] = {MODEL(0x0317c)};
Model *riot_police_vehicle = MODEL(0x08700);
Model *riot_police_model_alt = MODEL(0x050e4);
Model *riot_police_vehicle_alt = MODEL(0x0a924);
Motion *riot_police_motions[37] = {
#include "content/riot_police_motions.inc"
};
Model *riot_police_part_models[2] = {MODEL(0x0b198), MODEL(0x0b454)};
Model *riot_police_model_pair_b[2] = {MODEL(0x0e08c), MODEL(0x0eeec)};
Model *riot_police_model_pair_c[2] = {MODEL(0x0ac00), MODEL(0x0aebc)};
Model *riot_police_model_pair_d[2] = {MODEL(0x0c340), MODEL(0x0d1a0)};
Motion *riot_police_part_motions[3] = {MOTION(0x234c8), MOTION(0x27610), 0};
struct CollisionModel *riot_police_nodes[2] = {NODE(0x2778c), NODE(0x27944)};

Model *dog_models[1] = {MODEL(0x0211c)};
Model *dog_model_alt = MODEL(0x03878);
TextureList *dog_texture = &dog_set_000;
Motion *dog_motions[15] = {
#include "content/dog_motions.inc"
};
Model *dog_shadow = MODEL(0x02240);

Model *killer_models[1] = {MODEL(0x02f24)};
Model *killer_model_alt = MODEL(0x04c8c);
Model *killer_vehicle = MODEL(0x08224);
Model *killer_vehicle_alt = MODEL(0x0a35c);
TextureList *killer_texture = &killer_set_000;
Motion *killer_motions[34] = {
#include "content/killer_motions.inc"
};

Model *bomb_models[1] = {MODEL(0x040ac)};
Model *bomb_model_a_alt = MODEL(0x07c10);
Model *bomb_model_b = MODEL(0x0b5b8);
Model *bomb_model_b_alt = MODEL(0x0db40);
TextureList *bomb_texture = &bomb_set_000;
Motion *bomb_motions[27] = {
#include "content/bomb_motions.inc"
};
Model *bomb_extra_model = MODEL(0x051d0);
Motion *bomb_extra_motion = MOTION(0x1bcd4);

Model *karate_models[1] = {MODEL(0x047b0)};
Model *karate_lod_model = MODEL(0x16554);
Model *karate_raised_model = MODEL(0x09288);
Model *karate_raised_lod_model = MODEL(0x0c188);
Model *karate_low_model = MODEL(0x10974);
Model *karate_low_lod_model = MODEL(0x13764);
TextureList *karate_texture = &karate_set_000;
Model *karate_shadow = MODEL(0x048ec);
Motion *karate_motions[28] = {
#include "content/karate_motions.inc"
};
TextureList *karate_extra_texture = &karate_set_006;
Model *karate_extra_model = MODEL(0x16a0c);
Motion *karate_extra_motions[4] = {MOTION(0x28494), MOTION(0x293d0),
                                   MOTION(0x2a3ec), 0};

TextureList *parachutist_texture = &parachutist_set_000;
Model *parachutist_models[1] = {MODEL(0x03898)};
Model *parachutist_model_alt = MODEL(0x05aec);
Motion *parachutist_motions[36] = {
#include "content/parachutist_motions.inc"
};
Model *parachutist_part_models[1] = {MODEL(0x070b4)};
Model *parachutist_part_model_alt = MODEL(0x078e0);
Motion *parachutist_part_motion = MOTION(0x174b8);
Model *parachutist_extra_models[1] = {MODEL(0x0869c)};
Model *parachutist_extra_model_alt = MODEL(0x090e8);
Motion *parachutist_extra_motion = MOTION(0x18a3c);
Model *parachutist_detail_models[1] = {MODEL(0x09e84)};
Model *parachutist_detail_alt = MODEL(0x06540);

Model *rocket_model_a = MODEL(0x0b170);
Model *rocket_model_b = MODEL(0x0d3ec);
Model *rocket_model_c = MODEL(0x04ad0);
Model *rocket_model_d = MODEL(0x0799c);
TextureList *rocket_texture = &rocket_set_000;
Model *rocket_shadow = MODEL(0x04bf4);
Motion *rocket_motions[22] = {
#include "content/rocket_motions.inc"
};
TextureList *rocket_part_texture = &rocket_set_005;
Model *rocket_part_model_a = MODEL(0x0de84);
Model *rocket_part_model_b = MODEL(0x0db78);
Motion *rocket_part_motions[4] = {MOTION(0x16cc4), MOTION(0x1789c),
                                  MOTION(0x18690), 0};

Model *fire_squad_models[1] = {MODEL(0x0d410)};
Model *fire_squad_lod = MODEL(0x0feec);
Model *fire_squad_fast_model = MODEL(0x05a80);
Model *fire_squad_fast_lod = MODEL(0x090d0);
TextureList *fire_squad_texture = &fire_squad_set_009;
Motion *fire_squad_motions[36] = {
#include "content/fire_squad_motions.inc"
};
TextureList *fire_squad_part_texture = &fire_squad_set_002;
Model *fire_squad_part_models[4] = {
    MODEL(0x001f4),
    MODEL(0x002ac),
    MODEL(0x00084),
    MODEL(0x0013c),
};
Model *fire_squad_tip_models[5] = {
    MODEL(0x0058c), MODEL(0x00644), MODEL(0x0041c),
    MODEL(0x004d4), MODEL(0x00364),
};

Model *sniper_model_a = MODEL(0x03754);
Model *sniper_model_b = MODEL(0x05c4c);
TextureList *sniper_texture = &sniper_set_000;
Motion *sniper_motions[14] = {
#include "content/sniper_motions.inc"
};

Model *onishima_model_a = MODEL(0x04c08);
Model *onishima_model_b = MODEL(0x09828);
Model *onishima_model_c = MODEL(0x0f7a0);
Model *onishima_model_d = MODEL(0x0c7d0);
TextureList *onishima_texture = &onishima_set_001;
Motion *onishima_motions[25] = {
#include "content/onishima_motions.inc"
};

Model *tank_models[1] = {MODEL(0x0549c)};
Model *tank_lod_model = MODEL(0x0ccec);
TextureList *tank_texture = &tank_set_000;
Model *tank_shadow = MODEL(0x057a0);
Motion *tank_motions[21] = {
#include "content/tank_motions.inc"
};
struct CollisionModel *tank_nodes[1] = {NODE(0x149d0)};
struct CollisionModel *tank_second_node = NODE(0x14ff8);
Model *tank_part_models[1] = {MODEL(0x08010)};
Model *tank_part_lod_model = MODEL(0x098a8);
TextureList *tank_part_texture = &tank_set_001;
Motion *tank_part_motions[4] = {MOTION(0x0f9a4), MOTION(0x0fec0),
                                MOTION(0x10630), 0};
TextureList *tank_detail_textures[1] = {&tank_set_004};
TextureList *tank_second_texture = &tank_set_005;
Model *tank_first_model = MODEL(0x0d004);
Motion *tank_first_motion = MOTION(0x13c10);
Model *tank_second_model = MODEL(0x0ebe4);
Motion *tank_second_motion = MOTION(0x14968);

Model *patrol_car_models[1] = {MODEL(0x08c78)};
Model *patrol_car_model_alt = MODEL(0x0fe24);
Model *patrol_car_model_detail = MODEL(0x0baac);
Model *patrol_car_model_secondary = MODEL(0x0dbb0);
TextureList *patrol_car_model_textures[1] = {&patrol_car_set_005};
TextureList *patrol_car_texture_detail = &patrol_car_set_006;
Model *patrol_car_shadow = MODEL(0x08d70);
Motion *patrol_car_motions[17] = {
#include "content/patrol_car_motions.inc"
};
struct CollisionModel *patrol_car_nodes[1] = {NODE(0x1a50c)};
struct CollisionModel *patrol_car_vehicle_node = NODE(0x1a7b0);
struct CollisionModel *patrol_car_trail_node = NODE(0x1aa0c);
TextureList *patrol_car_extra_texture = &patrol_car_set_003;
Model *patrol_car_extra_models[1] = {MODEL(0x042dc)};
Model *patrol_car_extra_alt = MODEL(0x06004);
Model *patrol_car_extra_shadow = MODEL(0x0190c);
Motion *patrol_car_extra_motion = MOTION(0x1a438);
struct CollisionModel *patrol_car_extra_node = NODE(0x1ab48);
TextureList *patrol_car_part_texture = &patrol_car_set_000;
Model *patrol_car_part_models[4] = {MODEL(0x016b4), MODEL(0x01818),
                                    MODEL(0x01550), 0};
Motion *patrol_car_part_motions[4] = {MOTION(0x19ec8), MOTION(0x1a218),
                                      MOTION(0x19b78), 0};
Model *patrol_car_detail_model = MODEL(0x0132c);
Motion *patrol_car_detail_motion = MOTION(0x1a2d0);

Model *police_bike_models[1] = {MODEL(0x05694)};
Model *police_bike_model_alt = MODEL(0x12520);
Model *police_bike_model_detail = MODEL(0x0b25c);
Model *police_bike_model_secondary = MODEL(0x0eb58);
TextureList *police_bike_model_textures[1] = {&police_bike_set_000};
TextureList *police_bike_texture_detail = &police_bike_set_004;
Model *police_bike_shadow = MODEL(0x05900);
Motion *police_bike_motions[17] = {
#include "content/police_bike_motions.inc"
};
struct CollisionModel *police_bike_nodes[1] = {NODE(0x23854)};
struct CollisionModel *police_bike_vehicle_node = NODE(0x23a40);
TextureList *police_bike_part_texture = &police_bike_set_001;
Model *police_bike_part_models[4] = {MODEL(0x05a60), MODEL(0x05bc0),
                                     MODEL(0x057c0), 0};
Motion *police_bike_part_motions[4] = {MOTION(0x23478), MOTION(0x23780),
                                       MOTION(0x23170), 0};

Model *helicopter_models[1] = {MODEL(0x1ade4)};
Model *helicopter_secondary = MODEL(0x24014);
Model *helicopter_alternate = MODEL(0x1e3d4);
Model *helicopter_alternate_low = MODEL(0x207fc);
TextureList *helicopter_model_textures[1] = {&helicopter_set_006};
TextureList *helicopter_alternate_textures = &helicopter_set_007;
Model *helicopter_shadow = MODEL(0x1aef0);
Motion *helicopter_motions[8] = {
#include "content/helicopter_motions.inc"
};
Motion *helicopter_extra_motions[3] = {MOTION(0x0a180), MOTION(0x0a8c0), 0};
struct CollisionModel *helicopter_nodes[1] = {NODE(0x0b674)};
struct CollisionModel *helicopter_group_node = NODE(0x0ba5c);
TextureList *helicopter_detail_texture = &helicopter_set_003;
Model *helicopter_detail_model = MODEL(0x154c4);
Motion *helicopter_detail_motion = MOTION(0x094a0);
TextureList *helicopter_extra_textures[1] = {&helicopter_set_005};
TextureList *helicopter_flash_textures = &helicopter_set_004;
Model *helicopter_extra_models[1] = {MODEL(0x156b8)};
Model *helicopter_extra_model_1 = MODEL(0x15cac);
Motion *helicopter_extra_pair_motions[1] = {MOTION(0x09658)};
Motion *helicopter_extra_pair_motion_1 = MOTION(0x097e8);
TextureList *helicopter_part_texture = &helicopter_set_000;
Model *helicopter_part_models[9] = {
#include "content/helicopter_part_models.inc"
};
Motion *helicopter_part_motions[9] = {
#include "content/helicopter_part_motions.inc"
};

Model *sedan_models[1] = {MODEL(0x045d8)};
Model *sedan_model_alt = MODEL(0x0bdc8);
Model *sedan_model_detail = MODEL(0x078fc);
Model *sedan_model_secondary = MODEL(0x09b70);
TextureList *sedan_model_textures[1] = {&sedan_set_003};
TextureList *sedan_texture_detail = &sedan_set_004;
Model *sedan_shadow = MODEL(0x046d0);
Motion *sedan_motions[16] = {
#include "content/sedan_motions.inc"
};
struct CollisionModel *sedan_nodes[1] = {NODE(0x1621c)};
struct CollisionModel *sedan_vehicle_node = NODE(0x164e0);
TextureList *sedan_part_texture = &sedan_set_000;
Model *sedan_part_models[4] = {MODEL(0x016b4), MODEL(0x01818), MODEL(0x01550),
                               0};
Motion *sedan_part_motions[4] = {MOTION(0x0c30c), MOTION(0x0c65c),
                                 MOTION(0x0bfbc), 0};
Model *sedan_detail_model = MODEL(0x0132c);
Motion *sedan_detail_motion = MOTION(0x0beac);

Model *alternate_helicopter_models[1] = {MODEL(0x1ade4)};
Model *alternate_helicopter_secondary = MODEL(0x24014);
Model *alternate_helicopter_alternate = MODEL(0x1e3d4);
Model *alternate_helicopter_alternate_low = MODEL(0x207fc);
TextureList *alternate_helicopter_model_textures[1] = {
    &alternate_helicopter_set_006};
TextureList *alternate_helicopter_alternate_textures =
    &alternate_helicopter_set_007;
Model *alternate_helicopter_shadow = MODEL(0x1aef0);
Motion *alternate_helicopter_motions[8] = {
#include "content/alternate_helicopter_motions.inc"
};
Motion *alternate_helicopter_extra_motions[3] = {MOTION(0x0a180),
                                                 MOTION(0x0a8c0), 0};
struct CollisionModel *alternate_helicopter_nodes[1] = {NODE(0x0b674)};
struct CollisionModel *alternate_helicopter_group_node = NODE(0x0ba5c);
TextureList *alternate_helicopter_detail_texture =
    &alternate_helicopter_set_003;
Model *alternate_helicopter_detail_model = MODEL(0x154c4);
Motion *alternate_helicopter_detail_motion = MOTION(0x094a0);
TextureList *alternate_helicopter_extra_textures[1] = {
    &alternate_helicopter_set_005};
TextureList *alternate_helicopter_flash_textures =
    &alternate_helicopter_set_004;
Model *alternate_helicopter_extra_models[1] = {MODEL(0x156b8)};
Model *alternate_helicopter_extra_model_1 = MODEL(0x15cac);
Motion *alternate_helicopter_extra_pair_motions[1] = {MOTION(0x09658)};
Motion *alternate_helicopter_extra_pair_motion_1 = MOTION(0x097e8);
TextureList *alternate_helicopter_part_texture = &alternate_helicopter_set_000;
Model *alternate_helicopter_part_models[9] = {
#include "content/alternate_helicopter_part_models.inc"
};
Motion *alternate_helicopter_part_motions[9] = {
#include "content/alternate_helicopter_part_motions.inc"
};

Model *love_shockers_first_model = MODEL(0x16974);
Model *poison_jam_first_model = MODEL(0x13a30);
Model *noise_tanks_first_model = MODEL(0x12ec0);
Model *love_shockers_main_model = MODEL(0x0ab88);
Model *poison_jam_main_model = MODEL(0x096e8);
Model *noise_tanks_main_model = MODEL(0x08dd8);
Model *love_shockers_second_model = MODEL(0x190f4);
Model *poison_jam_second_model = MODEL(0x163b0);
Model *noise_tanks_second_model = MODEL(0x15bf0);
Model *love_shockers_third_model = MODEL(0x1b738);
Model *poison_jam_third_model = MODEL(0x18bf4);
Model *noise_tanks_third_model = MODEL(0x182bc);
TextureList *love_shockers_model_textures[3] = {
    &love_shockers_set_003,
    &love_shockers_set_000,
    &love_shockers_set_002,
};
TextureList *poison_jam_model_textures[3] = {
    &poison_jam_set_003,
    &poison_jam_set_000,
    &poison_jam_set_002,
};
TextureList *noise_tanks_model_textures[3] = {
    &noise_tanks_set_003,
    &noise_tanks_set_000,
    &noise_tanks_set_002,
};
TextureList *love_shockers_extra_texture = &love_shockers_set_004;
TextureList *poison_jam_extra_texture = &poison_jam_set_004;
TextureList *noise_tanks_extra_texture = &noise_tanks_set_004;
Motion *love_shockers_motions[3] = {MOTION(0x1d71c), MOTION(0x1e62c),
                                    MOTION(0x1f638)};

Motion *poison_jam_motions[3] = {MOTION(0x1abd8), MOTION(0x1bae8),
                                 MOTION(0x1caf4)};

Motion *noise_tanks_motions[3] = {MOTION(0x1a2a0), MOTION(0x1c0e0),
                                  MOTION(0x1b2ac)};

Model *turban_models[1] = {MODEL(0x03078)};
Model *turban_lod_model = MODEL(0x04ec0);
TextureList *turban_texture = &turban_set_000;
Motion *turban_motions[32] = {
#include "content/turban_motions.inc"
};
Model *turban_extra_model = MODEL(0x05150);

Model *denki_models[1] = {MODEL(0x04df8)};
Model *denki_lod_model = MODEL(0x07890);
TextureList *denki_texture = &denki_set_005;
Motion *denki_motions[6] = {
    MOTION(0x0825c), MOTION(0x084ac), MOTION(0x0896c),
    MOTION(0x08bbc), MOTION(0x09250), 0,
};
Model *denki_extra_model = MODEL(0x00b84);
TextureList *denki_part_texture = &denki_set_003;
Motion *denki_extra_motions[1] = {MOTION(0x0945c)};
Motion *denki_extra_motion_1 = MOTION(0x094d4);
Model *denki_part_models[3] = {MODEL(0x00114), MODEL(0x0025c), MODEL(0x003a4)};
Model *denki_detail_model = MODEL(0x00c88);
TextureList *denki_detail_texture = &denki_set_004;
Motion *denki_detail_motion = MOTION(0x0951c);

/* ENEMY.AFS member 45, which each stage's reads put in enemy_shared_buffer.
 * no bank holds it, and no enemy_rebase entry moves these */
#define SHARED_MODEL(offset) ((Model *)(enemy_shared_buffer + (offset)))
#define SHARED_MOTION(offset) ((Motion *)(enemy_shared_buffer + (offset)))

Model *enemy_shared_shadow = SHARED_MODEL(0x03a84);
Model *enemy_shared_model = SHARED_MODEL(0x05780);
Motion *enemy_shared_motion = SHARED_MOTION(0x06f8c);
TextureList *enemy_shared_texture = &enemy_fx_set_004;
Model *enemy_shared_model_a = SHARED_MODEL(0x03e7c);
Motion *enemy_shared_motion_a = SHARED_MOTION(0x05ee0);
Model *enemy_shared_model_b = SHARED_MODEL(0x04b0c);
Motion *enemy_shared_motion_b = SHARED_MOTION(0x060e0);
Model *enemy_shared_model_c = SHARED_MODEL(0x050ec);
Motion *enemy_shared_motion_c = SHARED_MOTION(0x062d8);
Model *enemy_shared_model_d = SHARED_MODEL(0x045ac);
Motion *enemy_shared_motion_d = SHARED_MOTION(0x0691c);
Model *enemy_shared_model_e = SHARED_MODEL(0x04d74);
Motion *enemy_shared_motion_e = SHARED_MOTION(0x076c8);
TextureList *enemy_shared_extra_texture = &enemy_fx_set_009;
Model *enemy_shared_extra_model = SHARED_MODEL(0x04bc4);
TextureList *enemy_shared_part_0_texture = &enemy_fx_set_000;
Model *enemy_shared_part_0_model = SHARED_MODEL(0x021ec);
Motion *enemy_shared_part_0_motion = SHARED_MOTION(0x0a1ec);
TextureList *enemy_shared_part_1_texture = &enemy_fx_set_006;
Model *enemy_shared_part_1_model = SHARED_MODEL(0x04718);
Motion *enemy_shared_part_1_motion = SHARED_MOTION(0x0a2b8);
TextureList *enemy_shared_part_2_texture = &enemy_fx_set_001;
Model *enemy_shared_part_2_model = SHARED_MODEL(0x03948);
Motion *enemy_shared_part_2_motion = SHARED_MOTION(0x0b000);
TextureList *enemy_shared_part_3_texture = &enemy_fx_set_007;
Model *enemy_shared_part_3_model = SHARED_MODEL(0x04884);
Motion *enemy_shared_part_3_motion = SHARED_MOTION(0x0b0c0);
TextureList *enemy_shared_part_texture = &enemy_fx_set_002;
Model *enemy_shared_part_models[2] = {SHARED_MODEL(0x03b3c),
                                      SHARED_MODEL(0x03bf4)};

Model *crowd_a_models[45] = {
#include "content/crowd_a_models.inc"
};
/* init_crowd_a reads this and crowd_a_models at one index. a crowd A model
 * past 23 takes its texture list from past this table's end */
TextureList *crowd_a_model_textures[24] = {
    &crowd_a_set_000,
    &crowd_a_set_001,
    &crowd_a_set_002,
    &crowd_a_set_003,
    &crowd_a_set_004,
    &crowd_a_set_005,
    &crowd_a_set_006,
    &crowd_a_set_007,
    &crowd_a_set_008,
    &crowd_a_set_009,
    &crowd_a_set_010,
    &crowd_a_set_011,
    &crowd_a_set_012,
    &crowd_a_set_013,
    0,
    0,
    0,
    &crowd_a_set_014,
    &crowd_a_set_015,
    &crowd_a_set_016,
    &crowd_a_set_017,
    &crowd_a_set_018,
    &crowd_a_set_019,
    &crowd_a_set_020,
};
Motion *crowd_a_motions[27] = {
#include "content/crowd_a_motions.inc"
};
Motion *crowd_a_extra_motions[9] = {
#include "content/crowd_a_extra_motions.inc"
};

Model *crowd_b_models[56] = {
#include "content/crowd_b_models.inc"
};
TextureList *crowd_b_model_textures[56] = {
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
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    &crowd_b_set_000,
    &crowd_b_set_001,
    &crowd_b_set_002,
    &crowd_b_set_003,
    &crowd_b_set_004,
    &crowd_b_set_005,
    &crowd_b_set_006,
    &crowd_b_set_007,
    0,
    0,
    0,
    0,
    0,
    &crowd_b_set_008,
    &crowd_b_set_009,
    0,
    0,
    0,
    0,
    0,
    0,
    &crowd_b_set_010,
    &crowd_b_set_011,
    &crowd_b_set_012,
    0,
    &crowd_b_set_013,
    0,
    0,
    &crowd_b_set_014,
    &crowd_b_set_015,
    &crowd_b_set_016,
    &crowd_b_set_017,
};
Motion *crowd_b_motions[27] = {
#include "content/crowd_b_motions.inc"
};
Motion *crowd_b_extra_motions[9] = {
#include "content/crowd_b_extra_motions.inc"
};

Model *crowd_c_models[59] = {
#include "content/crowd_c_models.inc"
};
TextureList *crowd_c_model_textures[59] = {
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
    0,
    &crowd_c_set_000,
    &crowd_c_set_001,
    &crowd_c_set_002,
    &crowd_c_set_003,
    &crowd_c_set_004,
    &crowd_c_set_005,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    &crowd_c_set_006,
    &crowd_c_set_007,
    &crowd_c_set_008,
    &crowd_c_set_009,
    &crowd_c_set_010,
    &crowd_c_set_011,
    &crowd_c_set_012,
    0,
    0,
    &crowd_c_set_013,
    &crowd_c_set_014,
    &crowd_c_set_015,
    &crowd_c_set_016,
    0,
    0,
    0,
    0,
    0,
    &crowd_c_set_017,
    0,
    &crowd_c_set_018,
    &crowd_c_set_019,
    0,
    0,
    0,
    0,
    &crowd_c_set_020,
    &crowd_c_set_021,
    &crowd_c_set_022,
};
Motion *crowd_c_motions[27] = {
#include "content/crowd_c_motions.inc"
};
Motion *crowd_c_extra_motions[9] = {
#include "content/crowd_c_extra_motions.inc"
};

Model *crowd_e_models[17] = {
#include "content/crowd_e_models.inc"
};
TextureList *crowd_e_model_textures[17] = {
    &crowd_e_set_000, &crowd_e_set_001, &crowd_e_set_002, &crowd_e_set_003,
    &crowd_e_set_004, &crowd_e_set_005, &crowd_e_set_006, &crowd_e_set_007,
    &crowd_e_set_008, &crowd_e_set_009, &crowd_e_set_010, &crowd_e_set_011,
    &crowd_e_set_012, &crowd_e_set_013, &crowd_e_set_014, &crowd_e_set_015,
    &crowd_e_set_016,
};
Motion *crowd_e_motions[27] = {
#include "content/crowd_e_motions.inc"
};
Motion *crowd_e_extra_motions[10] = {
#include "content/crowd_e_extra_motions.inc"
};
