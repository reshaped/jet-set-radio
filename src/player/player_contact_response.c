#include "player/contact_tags.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "player/player.h"
#include "collision/contact.h"

enum { MAX_CONTACT_PLANES = 10 };

/* the cosines of 20 and of 10 degrees. a contact whose projected normal lies
 * within that angle of a plane's merges into the plane */
#define HORIZONTAL_MERGE_COSINE 0.9397F
#define VERTICAL_MERGE_COSINE 0.98481F
/* a normal with no more than this left after projection is passed over */
#define MIN_PROJECTED_LENGTH 0.1F

/* gather the contact planes of the capsule hits this pass accepts. a plane is
 * a projected unit normal with the deepest depth of the hits it merges. then
 * move the skater out along each normal by radius plus that depth.
 * the vertical pass accepts hit_tag_11 hits, and the horizontal pass
 * secondary_hit_tags hits. a hit of secondary_hits[0] must also be in first,
 * and one of secondary_hits[1] in second. the horizontal pass sets
 * Player.head_on_contact for a normal that opposes the skater's travel within
 * settings->contact_angle. it returns the count of planes */
unsigned resolve_vertical_contacts(Player *player, int *first, int *second,
                                   float radius);
unsigned resolve_horizontal_contacts(Player *player, int *first, int *second,
                                     float radius);

unsigned resolve_player_capsules(Player *player, int *first, int *second,
                                 float radius)
{
    resolve_vertical_contacts(player, first, second, radius);
    return resolve_horizontal_contacts(player, first, second, radius);
}

#pragma opt_common_subs off
#pragma opt_unroll_loops off

/* byte offsets into the tag list, normals and depths. the _end offsets keep
 * where the next plane goes. each hit starts its _normal and _depth offsets
 * from them, and a new plane advances all four */
#define CURSORS(list)                                                          \
    unsigned list##_tag, list##_normal, list##_depth, list##_normal_end,       \
        list##_depth_end
#define AT_OFFSET(type, array, offset) (*(type *)((char *)(array) + (offset)))
#define ADVANCE(offset, type)                                                  \
    ((offset) = (unsigned long)((offset) + sizeof(type)))

/* add direction as a new plane, unless its dot product with a plane's normal
 * passes cosine. that plane then keeps the deeper of the two depths. the port
 * drops a new plane its arrays have no room for */
#ifdef NONMATCHING
#define MERGE_CONTACT(list, cosine)                                            \
    if ((j = 0) < count) {                                                     \
        list##_plane = vec_at(normals, j);                                     \
        do {                                                                   \
            if (vector_dot(&direction, list##_plane) > (cosine))               \
                break;                                                         \
            ++list##_plane;                                                    \
            ++j;                                                               \
        } while (j < count);                                                   \
    }                                                                          \
    if (j == count) {                                                          \
        if (count < sizeof(normals) / sizeof(normals[0])) {                    \
            float depth = contact->depth;                                      \
            AT_OFFSET(Vec3, normals, list##_normal) = direction;               \
            AT_OFFSET(float, depths, list##_depth) = depth;                    \
            ADVANCE(list##_normal, Vec3);                                      \
            ADVANCE(list##_depth, float);                                      \
            ADVANCE(list##_normal_end, Vec3);                                  \
            ADVANCE(list##_depth_end, float);                                  \
            count++;                                                           \
        }                                                                      \
    } else if (contact->depth > depths[j]) {                                   \
        depths[j] = contact->depth;                                            \
    }
#else
#define MERGE_CONTACT(list, cosine)                                            \
    if ((j = 0) < count) {                                                     \
        list##_plane = vec_at(normals, j);                                     \
        do {                                                                   \
            if (vector_dot(&direction, list##_plane) > (cosine))               \
                break;                                                         \
            ++list##_plane;                                                    \
            ++j;                                                               \
        } while (j < count);                                                   \
    }                                                                          \
    if (j == count) {                                                          \
        float depth = contact->depth;                                          \
        AT_OFFSET(Vec3, normals, list##_normal) = direction;                   \
        AT_OFFSET(float, depths, list##_depth) = depth;                        \
        ADVANCE(list##_normal, Vec3);                                          \
        ADVANCE(list##_depth, float);                                          \
        ADVANCE(list##_normal_end, Vec3);                                      \
        ADVANCE(list##_depth_end, float);                                      \
        count++;                                                               \
    } else if (contact->depth > depths[j]) {                                   \
        depths[j] = contact->depth;                                            \
    }
#endif

#define PROJECT_HORIZONTAL() direction.y = 0
#define PROJECT_VERTICAL()                                                     \
    direction.x = 0;                                                           \
    direction.z = 0
#define HEAD_ON_HORIZONTAL()                                                   \
    if (vector_dot(&direction, &travel) <                                      \
        -njCos(player->settings->contact_angle))                               \
    player->head_on_contact = 1
#define HEAD_ON_VERTICAL()

#define COLLECT_CONTACTS(list, allowed, projection, cosine)                    \
    if (has_contact_tag(hit->tag, allowed)) {                                  \
        for (i = 0, list##_tag = 0, list##_normal = list##_normal_end,         \
            list##_depth = list##_depth_end;                                   \
             AT_OFFSET(int, list, list##_tag) >= 0;                            \
             ADVANCE(list##_tag, int), i++) {                                  \
            if (AT_OFFSET(int, list, list##_tag) == hit->tag) {                \
                contact = (CapsuleHit *)hit->data;                             \
                direction = contact->normal;                                   \
                PROJECT_##projection();                                        \
                length = njScalor(&direction);                                 \
                if (length > 0)                                                \
                    njUnitVector(&direction);                                  \
                if (length > MIN_PROJECTED_LENGTH) {                           \
                    HEAD_ON_##projection();                                    \
                    MERGE_CONTACT(list, cosine);                               \
                }                                                              \
            }                                                                  \
        }                                                                      \
    }

#define MOVE_POINT(point, axis)                                                \
    {                                                                          \
        float value = normals[i].axis;                                         \
        player->point.axis += value * offset;                                  \
    }
#define MOVE_HORIZONTAL(point) MOVE_POINT(point, x) MOVE_POINT(point, z)

unsigned resolve_horizontal_contacts(Player *player, int *first, int *second,
                                     float radius)
{
    /* @bug an eleventh plane writes past normals and depths. no more than 18
     * horizontal normals stand 20 degrees apart, and the port holds 18 */
#ifdef NONMATCHING
    Vec3 normals[18];
    float depths[18];
#else
    Vec3 normals[MAX_CONTACT_PLANES];
    float depths[MAX_CONTACT_PLANES];
#endif
    Vec3 direction, travel;
    float length;
    Hit *hit;
    CapsuleHit *contact;
    unsigned i, count;
    unsigned long j;
    Vec3 *second_plane, *first_plane;
    CURSORS(first);
    CURSORS(second);

    if (player->speed >= 0) {
        travel.x = -njSin(player->angle);
        travel.y = 0;
        travel.z = -njCos(player->angle);
    } else {
        travel.x = njSin(player->angle);
        travel.y = 0;
        travel.z = njCos(player->angle);
    }

    count = 0;
    if ((hit = player->secondary_hits[0])) {
        first_normal_end = 0;
        first_depth_end = 0;
        do {
            COLLECT_CONTACTS(first, secondary_hit_tags, HORIZONTAL,
                             HORIZONTAL_MERGE_COSINE);
        } while ((hit = hit->next));
    }
    if ((hit = player->secondary_hits[1])) {
        second_normal_end = ((count << 1) + (unsigned)count) * sizeof(float);
        second_depth_end = count * sizeof(float);
        do {
            COLLECT_CONTACTS(second, secondary_hit_tags, HORIZONTAL,
                             HORIZONTAL_MERGE_COSINE);
        } while ((hit = hit->next));
    }
    for (i = 0; i < count; i++) {
        float offset = radius + depths[i];
        MOVE_HORIZONTAL(position);
        MOVE_HORIZONTAL(contact_points[0]);
        MOVE_HORIZONTAL(contact_points[1]);
        MOVE_HORIZONTAL(contact_points[2]);
        MOVE_HORIZONTAL(previous_probe_position);
    }
    return count;
}

unsigned resolve_vertical_contacts(Player *player, int *first, int *second,
                                   float radius)
{
    /* vertical normals point up or down, so a pass keeps two planes at most */
    Vec3 normals[MAX_CONTACT_PLANES];
    float depths[MAX_CONTACT_PLANES];
    Vec3 direction;
    float length;
    Hit *hit;
    CapsuleHit *contact;
    unsigned i, count = 0;
    unsigned long j;
    Vec3 *second_plane, *first_plane;
    CURSORS(first);
    unsigned tag;
    CURSORS(second);

    if ((hit = player->secondary_hits[0])) {
        first_normal_end = 0;
        first_depth_end = 0;
        do {
            COLLECT_CONTACTS(first, hit_tag_11, VERTICAL,
                             VERTICAL_MERGE_COSINE);
        } while ((hit = hit->next));
    }
    if ((hit = player->secondary_hits[1])) {
        second_normal_end = ((count << 1) + (unsigned)count) * sizeof(float);
        second_depth_end = count * sizeof(float);
        do {
            /* this scan has no effect: COLLECT_CONTACTS resets i and tests
             * the tag itself */
            for (i = 0, tag = 0; AT_OFFSET(int, hit_tag_11, tag) >= 0;
                 ADVANCE(tag, int), i++) {
                if (hit->tag == AT_OFFSET(int, hit_tag_11, tag)) {
                    break;
                }
            }
            COLLECT_CONTACTS(second, hit_tag_11, VERTICAL,
                             VERTICAL_MERGE_COSINE);
        } while ((hit = hit->next));
    }
    for (i = 0; i < count; i++) {
        float offset = radius + depths[i];
        MOVE_POINT(position, y);
        MOVE_POINT(contact_points[0], y);
        MOVE_POINT(contact_points[1], y);
        MOVE_POINT(contact_points[2], y);
        MOVE_POINT(previous_probe_position, y);
    }
    return count;
}
