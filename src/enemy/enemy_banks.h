#ifndef JGR_ENEMY_ENEMY_BANKS_H
#define JGR_ENEMY_ENEMY_BANKS_H

#include "enemy/enemy_group.h"

/* init_group_enemy calls its type's setup with the enemy's task and its
 * spawn. spawn->data has the layout that setup reads */
typedef void (*EnemySetup)(Task *task, EnemySpawn *spawn);
/* indexed by EnemyType. types that share a setup are told apart by
 * spawn->type */
extern EnemySetup enemy_setup[ENEMY_TYPE_COUNT];
void setup_police(Task *task, EnemySpawn *spawn);
void setup_riot_police_squad(Task *task, EnemySpawn *spawn);
void setup_pack_formation(Task *task, EnemySpawn *spawn);
void setup_killer_squad(Task *task, EnemySpawn *spawn);
void setup_riot_police_wide(Task *task, EnemySpawn *spawn);
void setup_bomb_squad(Task *task, EnemySpawn *spawn);
void setup_enemy_guard(Task *task, EnemySpawn *spawn);
void setup_parachutist_squad(Task *task, EnemySpawn *spawn);
void setup_rocket_squad(Task *task, EnemySpawn *spawn);
void setup_fire_squad(Task *task, EnemySpawn *spawn);

/* each keeps spawn->data as its route of spawn->count points */
void setup_tank_group(Task *task, EnemySpawn *spawn);
void setup_patrol_car(Task *task, EnemySpawn *spawn);
void setup_police_bike(Task *task, EnemySpawn *spawn);
void setup_helicopter(Task *task, EnemySpawn *spawn);
void setup_sedan(Task *task, EnemySpawn *spawn);

void setup_beam_task(Task *task, EnemySpawn *spawn);
void setup_onishima(Task *task, EnemySpawn *spawn);
/* the setup of all three rival crews */
void setup_scene_trio(Task *task, EnemySpawn *spawn);
void setup_turban(Task *task, EnemySpawn *spawn);
void setup_denki(Task *task, EnemySpawn *spawn);

/* each makes a vehicle group and its squad action task from the VehicleSpawn
 * entries in spawn->data */
void setup_patrol_car_squad(Task *task, EnemySpawn *spawn);
void setup_riot_police_vehicle_group(Task *task, EnemySpawn *spawn);
void setup_parachutist_vehicle_group(Task *task, EnemySpawn *spawn);
void setup_killer_vehicle_group(Task *task, EnemySpawn *spawn);
void setup_tank_vehicles(Task *task, EnemySpawn *spawn);

/* spawn->data is one Vec3 for each of spawn->count nodes */
void setup_chain_group(Task *task, EnemySpawn *spawn);

/* the entries of enemy_rebase. the arguments are a bank's last slot offset,
 * zero when it had none, and its new one */
void rebase_police(unsigned, unsigned);
void rebase_riot_police(unsigned, unsigned);
void rebase_pack_assets(unsigned, unsigned);
void rebase_killer(unsigned, unsigned);
void rebase_bomb(unsigned, unsigned);
void rebase_enemy_guard(unsigned, unsigned);
void rebase_parachutist(unsigned, unsigned);
void rebase_rocket(unsigned, unsigned);
void rebase_fire_squad(unsigned, unsigned);
void rebase_tank(unsigned, unsigned);
void rebase_patrol_car(unsigned, unsigned);
void rebase_police_bike(unsigned, unsigned);
void rebase_helicopter(unsigned, unsigned);
void rebase_sedan(unsigned, unsigned);
void rebase_alternate_helicopter(unsigned, unsigned);
void rebase_beam(unsigned, unsigned);
void rebase_onishima(unsigned, unsigned);
void rebase_love_shockers(unsigned, unsigned);
void rebase_poison_jam(unsigned, unsigned);
void rebase_noise_tanks(unsigned, unsigned);
void rebase_turban(unsigned, unsigned);
void rebase_denki(unsigned, unsigned);

#endif
