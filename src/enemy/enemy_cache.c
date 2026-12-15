#include "archives/buffers.h"
#include "enemy/enemy_banks.h"
#include "archives/enemy_cache.h"

#define UNLOADED {0, -1, -1, 0}
static EnemyBank banks[ENEMY_BANK_COUNT] = {
    UNLOADED, UNLOADED, UNLOADED, UNLOADED, UNLOADED, UNLOADED,
    UNLOADED, UNLOADED, UNLOADED, UNLOADED, UNLOADED, UNLOADED,
    UNLOADED, UNLOADED, UNLOADED, UNLOADED, UNLOADED, UNLOADED,
    UNLOADED, UNLOADED, UNLOADED, UNLOADED, UNLOADED};

/* ENEMY_RIOT_WIDE shares ENEMY_RIOT_POLICE's bank, as it shares its entry of
 * enemy_loads. nothing reads or writes banks[ENEMY_RIOT_WIDE] */
EnemyBank *enemy_banks[ENEMY_BANK_COUNT] = {
    &banks[0],  &banks[1],  &banks[2],  &banks[3],  &banks[1],  &banks[5],
    &banks[6],  &banks[7],  &banks[8],  &banks[9],  &banks[10], &banks[11],
    &banks[12], &banks[13], &banks[14], &banks[15], &banks[16], &banks[17],
    &banks[18], &banks[19], &banks[20], &banks[21], &banks[22],
};

/* a slot's offset into enemy_buffer never changes. touch_enemy_slot reorders
 * enemy_slot_order instead */
#define SLOT(i) {(i), 0, 0, 0, (i) * ENEMY_SLOT_BYTES}
EnemySlot enemy_slots[ENEMY_SLOT_COUNT] = {SLOT(0), SLOT(1), SLOT(2), SLOT(3),
                                           SLOT(4)};
EnemySlot *enemy_slot_order[ENEMY_SLOT_COUNT] = {
    &enemy_slots[0], &enemy_slots[1], &enemy_slots[2], &enemy_slots[3],
    &enemy_slots[4]};

int player_region = -1;
int enemy_reset_points = 1;

EnemySetup enemy_setup[ENEMY_TYPE_COUNT] = {
    setup_police,
    setup_riot_police_squad,
    setup_pack_formation,
    setup_killer_squad,
    setup_riot_police_wide,
    setup_bomb_squad,
    setup_enemy_guard,
    setup_parachutist_squad,
    setup_rocket_squad,
    setup_fire_squad,
    setup_tank_group,
    setup_patrol_car,
    setup_police_bike,
    setup_helicopter,
    setup_sedan,
    setup_helicopter,
    setup_beam_task,
    setup_onishima,
    setup_scene_trio,
    setup_scene_trio,
    setup_scene_trio,
    setup_turban,
    setup_denki,
    setup_bomb_squad,
    setup_rocket_squad,
    setup_fire_squad,
    setup_patrol_car_squad,
    setup_riot_police_vehicle_group,
    setup_parachutist_vehicle_group,
    setup_killer_vehicle_group,
    setup_tank_vehicles,
    setup_chain_group,
    setup_helicopter,
};

EnemyRebase enemy_rebase[ENEMY_BANK_COUNT] = {
    rebase_police,        rebase_riot_police,
    rebase_pack_assets,   rebase_killer,
    rebase_riot_police,   rebase_bomb,
    rebase_enemy_guard,   rebase_parachutist,
    rebase_rocket,        rebase_fire_squad,
    rebase_tank,          rebase_patrol_car,
    rebase_police_bike,   rebase_helicopter,
    rebase_sedan,         rebase_alternate_helicopter,
    rebase_beam,          rebase_onishima,
    rebase_love_shockers, rebase_poison_jam,
    rebase_noise_tanks,   rebase_turban,
    rebase_denki,
};
