#include "archives/enemy_cache.h"
#include "archives/read_list.h"
#include "textures/archives.h"

/* the read list of the bank whose textures are member of ENEMY.AFS. the next
 * member holds the bank's models and motions. assign_enemy_slot
 * (enemy/enemy_slots.c) points both reads at the bank's slot. it also sets the
 * first read's group to the slot's texture group */
#define ENEMY_PAIR(member, textures)                                           \
    {TEXTURES(ENEMY, member, 0, textures, ENEMY_TEXTURE_GROUP),                \
     DATA(ENEMY, (member) + 1, 0), END_LIST}

static ArchiveRead enemy_reads[][3] = {
    ENEMY_PAIR(0, police_textures),
    ENEMY_PAIR(2, riot_police_textures),
    ENEMY_PAIR(4, dog_textures),
    ENEMY_PAIR(6, killer_textures),
    ENEMY_PAIR(8, bomb_textures),
    ENEMY_PAIR(10, karate_textures),
    ENEMY_PAIR(12, parachutist_textures),
    ENEMY_PAIR(14, rocket_textures),
    ENEMY_PAIR(16, fire_squad_textures),
    ENEMY_PAIR(18, tank_textures),
    ENEMY_PAIR(20, patrol_car_textures),
    ENEMY_PAIR(22, police_bike_textures),
    ENEMY_PAIR(24, helicopter_textures),
    ENEMY_PAIR(26, sedan_textures),
    ENEMY_PAIR(28, alternate_helicopter_textures),
    ENEMY_PAIR(30, sniper_textures),
    ENEMY_PAIR(32, onishima_textures),
    ENEMY_PAIR(38, love_shockers_textures),
    ENEMY_PAIR(40, poison_jam_textures),
    ENEMY_PAIR(42, noise_tanks_textures),
    ENEMY_PAIR(34, turban_textures),
    ENEMY_PAIR(36, denki_textures),
};

/* by bank ID. IDs 1 and 4 are one bank, and share a list */
ArchiveRead *enemy_loads[] = {
    enemy_reads[0],  enemy_reads[1],  enemy_reads[2],  enemy_reads[3],
    enemy_reads[1],  enemy_reads[4],  enemy_reads[5],  enemy_reads[6],
    enemy_reads[7],  enemy_reads[8],  enemy_reads[9],  enemy_reads[10],
    enemy_reads[11], enemy_reads[12], enemy_reads[13], enemy_reads[14],
    enemy_reads[15], enemy_reads[16], enemy_reads[17], enemy_reads[18],
    enemy_reads[19], enemy_reads[20], enemy_reads[21],
};
