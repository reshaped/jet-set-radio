#include "motion/vector.h"
#include "enemy/enemy_group.h"
#include "enemy/enemy_tracking.h"

EnemyPath *enemy_route_start;

/* write at path a route from region to target that enters no region twice. at
 * each region it tries the NEIGHBORS_TRIED neighbors whose crossings lie
 * nearest enemy->target, the nearest first. search_enemy_route returns 1 when
 * it finds a route, and zero when it finds none. when the ring runs short of
 * nodes, it returns 1 all the same, with no end node written */
int search_enemy_route(EnemyTask *enemy, EnemyPath *path, int region,
                       int previous, int target)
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
    EnemyPath *scan;

    /* a step writes path and the two nodes after it. when the ring comes
     * back to enemy_route_start sooner, the search returns 1 as if it had
     * arrived. it leaves the nodes from path as they were */
    if (path->next == enemy_route_start ||
        path->next->next == enemy_route_start) {
        return 1;
    }

    for (i = 0; i < count; ++i, ++neighbor) {
        scan = enemy->path;
        if (neighbor->index == previous) {
            continue;
        }
        if (neighbor->index == target) {
            path->next->next->index = target;
            path->next->next->point = &enemy_regions->regions[target].center;
            path->next->next->is_crossing = 0;
            path->next->next->next->index = -1;
            path->next->index = target;
            path->next->point = &neighbor->point;
            path->next->is_crossing = 1;
            path->index = region;
            path->point = &enemy_regions->regions[region].center;
            path->is_crossing = 0;
            return 1;
        }
        /* the route's center nodes, from enemy->path up to path, name the
         * regions it has entered */
        while (scan->index >= 0L) {
            if (scan == path || scan->index == neighbor->index) {
                break;
            }
            scan = scan->next->next;
        }
        if (scan != path && scan->index == neighbor->index) {
            continue;
        }

        x = goal->x - neighbor->point.x;
        y = goal->y - neighbor->point.y;
        z = goal->z - neighbor->point.z;
        distance = x * x + y * y + z * z;
        for (j = 0; j < 3L; ++j) {
            if (distance < weights[j] || weights[j] < 0.0F) {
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
        path->next->index = indices[i];
        path->next->point = points[i];
        path->next->is_crossing = 1;
        path->index = region;
        path->point = &enemy_regions->regions[region].center;
        path->is_crossing = 0;
        if (search_enemy_route(enemy, path->next->next, indices[i], region,
                               target)) {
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
void build_enemy_route(EnemyTask *enemy, int target)
{
    Vec3 current, next;
    EnemyPath *node;
    int previous, index;

    if (enemy->region < 0) {
        return;
    }
    if (!enemy->path->is_crossing && enemy->path->index >= 0) {
        enemy->path = enemy->path->next;
    }
    enemy_route_start = enemy->path;
    previous = -1;
    if (!search_enemy_route(enemy, enemy->path, enemy->region, previous,
                            target)) {
        enemy->path->index = enemy->region;
        index = enemy->region;
        enemy->path->point = &enemy_regions->regions[index].center;
        enemy->path->is_crossing = 0;
        enemy->path->next->index = -1;
        return;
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
}
