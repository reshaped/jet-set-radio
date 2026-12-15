#include "stages/target_queries.h"
#include "system/member_offset.h"
#include "motion/vector.h"

void reset_target_queries(void)
{
    target_query_count = 0;
    target_contact_count = 0;
    target_object_count = 0;
    target_volume_pending = 0;
}

/* each of the original's loops keeps a byte offset beside its index. it reads
 * its arrays by that offset. SLOT is the entry of type at offset in array.
 * the macros below are each loop's current entries */
#define SLOT(type, array, offset) (*(type *)((char *)(array) + (offset)))
#define TARGET_STATE SLOT(TargetState *, target_objects, object_offset)
#define HIT SLOT(int *, target_hits, object_offset)
#define INCOMPLETE_ONLY SLOT(int, target_incomplete_only, query_offset)
#ifdef __MWERKS__
#define RESULT SLOT(TargetState **, target_results, query_offset)
#else
/* query_offset steps by an int, narrower than the port's pointers, so the
 * port indexes by j */
#define RESULT target_results[j]
#endif
#define CONTACT SLOT(Vec3, target_contacts, contact_offset)
#define VOLUME SLOT(TargetVolume, state->volumes, volume_offset)
#define VOLUME_CONTACT SLOT(Vec3, &state->volumes->contact, volume_offset)

#pragma opt_strength_reduction off
#pragma opt_propagation off
#pragma opt_loop_invariants off
#pragma opt_common_subs off
void check_target_queries(void)
{
    unsigned i, j;
    Vec3 *query;
    unsigned query_offset, object_offset, completed;
    float nearest;

    completed = MEMBER_OFFSET(TargetState, completed);
    for (i = 0, object_offset = i * sizeof(TargetState *);
         i < target_object_count; object_offset += sizeof(TargetState *), ++i) {
        for (j = 0, query = vec_at(target_query_points, j), query_offset = j;
             j < target_query_count;
             ++query, query_offset += sizeof(int), ++j) {
            if (in_volume(query, &TARGET_STATE->bounds) &&
                (!INCOMPLETE_ONLY ||
                 (INCOMPLETE_ONLY && !SLOT(int, TARGET_STATE, completed)))) {
                if (RESULT) {
                    *RESULT = TARGET_STATE;
                }
                if (HIT) {
                    *HIT = 1;
                }
            }
        }
    }

    if (target_volume_pending) {
        Vec3 *contact;
        unsigned contact_offset, volume_offset, volume, point;
        TargetState *state = volume_target;
#ifdef NONMATCHING
        nearest = 0.0F;
#endif

        for (volume = 0, volume_offset = volume * sizeof(TargetVolume);
             volume < state->volume_count;
             ++volume, volume_offset += sizeof(TargetVolume)) {
            for (point = 0, contact = vec_at(target_contacts, point),
                contact_offset = point;
                 point < target_contact_count;
                 ++contact, contact_offset += sizeof(Vec3), ++point) {
                if (in_volume(contact, &VOLUME.bounds) &&
                    target_volume_result) {
                    /* the result holds query_target_volume's -1 until a
                     * contact first lies in a volume */
                    if (*target_volume_result < 0) {
                        nearest = vector_distance(&target_reference, contact);
                        VOLUME_CONTACT = CONTACT;
                        *target_volume_result = volume;
                    } else {
                        float distance =
                            vector_distance(&target_reference, contact);
                        if (distance < nearest) {
                            nearest = distance;
                            VOLUME_CONTACT = CONTACT;
                            *target_volume_result = volume;
                        }
                    }
                }
            }
        }
    }
}
