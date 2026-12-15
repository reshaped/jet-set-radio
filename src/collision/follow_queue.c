#include "collision/follow.h"

/* probe copies the probe's point, which nothing reads */
typedef struct {
    PlayerFollow follow;
    Vec3 probe;
} FollowContact;

Vec3 *follow_probes[MAX_FOLLOW_PROBES];
PlayerFollow **follow_results[MAX_FOLLOW_PROBES];
unsigned follow_probe_count;
FollowVolume *follow_volumes[MAX_FOLLOW_VOLUMES];
int *follow_flags[MAX_FOLLOW_VOLUMES];
unsigned follow_volume_count;
FollowContact follow_contacts[MAX_FOLLOW_PROBES];
unsigned follow_contact_count;

void reset_follow_volumes(void)
{
    follow_probe_count = 0;
    follow_volume_count = 0;
}

/* the contact at a byte offset from base. under CodeWarrior, CONTACT_OFFSET
 * spells sizeof(FollowContact), 48, as 3 times 16. CONTACT and CONTACT_FIELD
 * add the offset to base and to each field's address */
#ifdef __MWERKS__
#define CONTACT_OFFSET(i) ((((i) << 1) + (unsigned)(i)) * 16)
#define CONTACT (*(FollowContact *)(offset + (unsigned long)base))
#define CONTACT_FIELD(type, field) (*(type *)((char *)&base[0].field + offset))
#else
#define CONTACT_OFFSET(i) ((i) * sizeof(FollowContact))
#define CONTACT (*(FollowContact *)((char *)base + offset))
#define CONTACT_FIELD(type, field) (CONTACT.field)
#endif

#pragma opt_propagation off
void check_follow_volumes(void)
{
    unsigned i, j, index;
    unsigned offset;
    FollowContact *base;
    FollowVolume *volume;
    Vec3 velocity;

    follow_contact_count = 0;
    for (i = 0; i < follow_volume_count; ++i) {
        for (j = 0; j < follow_probe_count; ++j) {
            if (in_volume(follow_probes[j], &follow_volumes[i]->bounds)) {
                if (follow_results[j]
#ifdef NONMATCHING
                    && follow_contact_count < MAX_FOLLOW_PROBES
#endif
                ) {
                    compute_follow_velocity(&velocity, follow_probes[j],
                                            follow_volumes[i]);
                    index = follow_contact_count;
                    offset = CONTACT_OFFSET(index);
                    base = follow_contacts;
                    CONTACT.follow.velocity = velocity;
                    volume = follow_volumes[i];
                    CONTACT_FIELD(Vec3, follow.position) = volume->center;
                    CONTACT_FIELD(float, follow.offset.x) =
                        volume->position.x - volume->previous.x;
                    CONTACT_FIELD(float, follow.offset.y) =
                        volume->position.y - volume->previous.y;
                    CONTACT_FIELD(float, follow.offset.z) =
                        volume->position.z - volume->previous.z;
                    CONTACT_FIELD(Vec3, probe) = *follow_probes[j];
                    *follow_results[j] = &CONTACT.follow;
                    ++follow_contact_count;
                }
                if (follow_flags[i]) {
                    *follow_flags[i] = 1;
                }
                break;
            }
        }
    }
}
