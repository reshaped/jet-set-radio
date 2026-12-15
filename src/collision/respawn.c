#include "collision/respawn.h"

/* the floor. while respawn_floor_enabled is set, a probe that no volume holds
 * and whose y is below respawn_floor takes floor_respawn. *floor_contact then
 * gets a copy of its point. nothing writes these four but
 * reset_respawn_volumes, which clears respawn_floor_enabled */
float respawn_floor;
Vec3 **floor_contact;
PlayerRespawn floor_respawn;
int respawn_floor_enabled;
ConvexVolume respawn_volumes[MAX_RESPAWN_VOLUMES];
PlayerRespawn respawn_parameters[MAX_RESPAWN_VOLUMES];
Vec3 **respawn_contacts[MAX_RESPAWN_VOLUMES];
unsigned respawn_volume_count;
Vec3 respawn_hits[MAX_RESPAWN_VOLUMES];
unsigned respawn_hit_count;
Vec3 player_probes[MAX_PLAYER_PROBES];
PlayerRespawn **player_results[MAX_PLAYER_PROBES];
unsigned player_probe_count;
PlayerRespawn player_respawns[MAX_PLAYER_PROBES];
unsigned player_respawn_count;

/* under CodeWarrior, ARRAY_AT spells an entry's byte offset with a shift
 * and an add. the offset is index times 12 for a Vec3, 36 for a PlayerRespawn
 * and 144 for a ConvexVolume */
#ifdef __MWERKS__
#define ARRAY_AT(type, array, index, shift, size)                              \
    (*(type *)((char *)(array) +                                               \
               (((index) << (shift)) + (unsigned)(index)) * (size)))
#define VECTOR_AT(array, index) ARRAY_AT(Vec3, array, index, 1, 4)
#define RESPAWN_AT(array, index) ARRAY_AT(PlayerRespawn, array, index, 3, 4)
#define VOLUME_AT(index) ARRAY_AT(ConvexVolume, respawn_volumes, index, 3, 16)
#else
#define VECTOR_AT(array, index) ((array)[index])
#define RESPAWN_AT(array, index) ((array)[index])
#define VOLUME_AT(index) (respawn_volumes[index])
#endif

/* the probe and its result at a byte offset, by which check_respawn_volumes
 * steps */
#define PROBE_AT(offset) (*(Vec3 *)((char *)player_probes + (offset)))
#define RESULT_AT(offset)                                                      \
    (*(PlayerRespawn ***)((char *)player_results + (offset)))

void reset_respawn_volumes(void)
{
    respawn_floor_enabled = 0;
    respawn_volume_count = 0;
    player_probe_count = 0;
}

#pragma opt_propagation off
#pragma opt_strength_reduction off
#pragma opt_loop_invariants off
void check_respawn_volumes(void)
{
    unsigned i, j;
    Vec3 *point;
    unsigned offset, result_offset;
    ConvexVolume *volume;
    Vec3 **contact;
    PlayerRespawn **respawn;

    respawn_hit_count = 0;
    player_respawn_count = 0;
    i = 0;
    point = &VECTOR_AT(player_probes, i);
    offset = 0;
    result_offset = 0;
    for (; i < player_probe_count; ++point, offset += sizeof(Vec3),
                                   result_offset += sizeof(void *), ++i) {
        j = 0;
        volume = &VOLUME_AT(j);
        for (; j < respawn_volume_count; ++volume, ++j) {
            if (in_volume(point, volume)) {
                if ((contact = respawn_contacts[j]) != 0) {
                    unsigned index = respawn_hit_count;
                    VECTOR_AT(respawn_hits, index) = PROBE_AT(offset);
                    *contact = &VECTOR_AT(respawn_hits, index);
                    ++respawn_hit_count;
                }
                if ((respawn = RESULT_AT(result_offset)) != 0) {
                    unsigned index = player_respawn_count;
                    RESPAWN_AT(player_respawns, index) =
                        RESPAWN_AT(respawn_parameters, j);
                    *respawn = &RESPAWN_AT(player_respawns, index);
                    ++player_respawn_count;
                }
                break;
            }
        }
        if (j == respawn_volume_count && respawn_floor_enabled &&
#ifdef NONMATCHING
            point->y < respawn_floor
#else
            *(float *)((char *)&player_probes[0].y + offset) < respawn_floor
#endif
        ) {
            if ((contact = floor_contact) != 0
#ifdef NONMATCHING
                && respawn_hit_count < MAX_RESPAWN_VOLUMES
#endif
            ) {
                unsigned index = respawn_hit_count;
                VECTOR_AT(respawn_hits, index) = PROBE_AT(offset);
                *contact = &VECTOR_AT(respawn_hits, index);
                ++respawn_hit_count;
            }
            if ((respawn = RESULT_AT(result_offset)) != 0
#ifdef NONMATCHING
                && player_respawn_count < MAX_PLAYER_PROBES
#endif
            ) {
                unsigned index = player_respawn_count;
                RESPAWN_AT(player_respawns, index) = floor_respawn;
                *respawn = &RESPAWN_AT(player_respawns, index);
                ++player_respawn_count;
            }
        }
    }
}

#pragma opt_propagation reset
#pragma opt_strength_reduction reset
#pragma opt_loop_invariants reset
void register_respawn_volume(ConvexVolume *volume, PlayerRespawn *parameters,
                             Vec3 **contact)
{
    unsigned index;
    if (contact) {
        *contact = 0;
    }
    index = respawn_volume_count;
#ifdef NONMATCHING
    if (index >= MAX_RESPAWN_VOLUMES) {
        return;
    }
#endif
    VOLUME_AT(index) = *volume;
    RESPAWN_AT(respawn_parameters, index) = *parameters;
    respawn_contacts[index] = contact;
    ++respawn_volume_count;
}

void register_player_probe(Vec3 *point, PlayerRespawn **result)
{
    unsigned index;
    if (result) {
        *result = 0;
    }
    index = player_probe_count;
#ifdef NONMATCHING
    if (index >= MAX_PLAYER_PROBES) {
        return;
    }
#endif
    VECTOR_AT(player_probes, index) = *point;
    player_results[index] = result;
    ++player_probe_count;
}
