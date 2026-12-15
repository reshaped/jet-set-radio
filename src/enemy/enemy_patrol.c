#include "motion/vector.h"
#include "enemy/enemy_group.h"
#include "enemy/enemy_tracking.h"

#define PATROL_CROSSINGS 3

/* write at path a route from region that ends after PATROL_CROSSINGS crossings.
 * depth counts those made already. it never crosses straight back into
 * previous. at each region it tries the NEIGHBORS_TRIED neighbors whose
 * crossings lie farthest from enemy->target, the farthest first. the center of
 * the last region becomes enemy->target. search_enemy_patrol returns 1 when it
 * finds such a route, and zero when it finds none */
int search_enemy_patrol(EnemyTask *enemy, EnemyPath *path, int region,
                        int previous, int depth)
{
    EnemyRegion *area = &enemy_regions->regions[region];
    int i, j, slot;
    Vec3 *goal = enemy->target;
    unsigned count = area->count;
    EnemyNeighbor *neighbor = area->neighbors;
    float weights[NEIGHBORS_TRIED] = {-1, -1, -1};
    int indices[NEIGHBORS_TRIED];
    Vec3 *points[NEIGHBORS_TRIED];
    float x, y, z, distance;

    if (depth >= PATROL_CROSSINGS) {
        path->next->index = -1;
        path->index = region;
        path->point = enemy->target = &area->center;
        path->is_crossing = 0;
        return 1;
    }

    for (i = 0; i < count; ++i, ++neighbor) {
        if (neighbor->index == previous) {
            continue;
        }

        x = goal->x - neighbor->point.x;
        y = goal->y - neighbor->point.y;
        z = goal->z - neighbor->point.z;
        distance = x * x + y * y + z * z;
        for (j = 0; j < 3L; ++j) {
            if (distance > weights[j] || weights[j] < 0.0F) {
                for (slot = 1; slot >= j; --slot) {
                    weights[slot + 1] = weights[slot];
                    indices[slot + 1] = indices[slot];
                    points[slot + 1] = points[slot];
                }
                weights[j] = distance;
                indices[j] = neighbor->index;
                points[j] = &neighbor->point;
                break;
            }
        }
    }

    /* @bug the original tests weights[i] before the bound, so after
     * NEIGHBORS_TRIED failed searches it reads one past the array. the value
     * decides nothing, since the bound then fails. the port tests the bound
     * first */
#ifdef NONMATCHING
    for (i = 0; i < NEIGHBORS_TRIED && weights[i] >= 0.0F; ++i) {
#else
    for (i = 0; weights[i] >= 0.0F && i < NEIGHBORS_TRIED; ++i) {
#endif
        if (search_enemy_patrol(enemy, path->next->next, indices[i], region,
                                depth + 1)) {
            path->next->index = indices[i];
            path->next->point = points[i];
            path->next->is_crossing = 1;
            path->index = region;
            path->point = &enemy_regions->regions[region].center;
            path->is_crossing = 0;
            return 1;
        }
    }
    return 0;
}

#pragma opt_propagation off
#pragma opt_common_subs off
int build_enemy_patrol(EnemyTask *enemy)
{
    Vec3 current, next;
    EnemyPath *node;
    int previous, index;

    enemy->region = find_enemy_region(enemy_regions, &enemy->position);
    if (enemy->region < 0) {
        return 0;
    }
    previous = -1;
    if (!search_enemy_patrol(enemy, enemy->path, enemy->region, previous, 0)) {
        enemy->path->index = enemy->region;
        index = enemy->region;
        enemy->path->point = &enemy_regions->regions[index].center;
        enemy->path->is_crossing = 0;
        enemy->path->next->index = -1;
        return 0;
    }

    /* the route's first node is the center of the enemy's region, and its
     * second the first crossing. the route skips the first when the two,
     * seen from the enemy, lie over a quarter turn apart */
    node = enemy->path;
    current.x = node->point->x - enemy->position.x;
    current.y = node->point->y - enemy->position.y;
    current.z = node->point->z - enemy->position.z;
    node = node->next;
    next.x = node->point->x - enemy->position.x;
    next.y = node->point->y - enemy->position.y;
    next.z = node->point->z - enemy->position.z;
    if (vector_dot(&current, &next) < 0.0F) {
        enemy->path = enemy->path->next;
    }
    return 1;
}
