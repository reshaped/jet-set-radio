/* a task queues each segment it moves along with query_player_contact.
 * resolve_plane_contacts zeroes the offset in that task's work. it then
 * copies in the offset of the first registered plane the segment crosses.
 * that plane also sets the work's secondary to the inverse offset. when
 * that task's ID is TASK_PLAYER, resolve_plane_contacts also copies the
 * offset into draw_offset. only a segment moving against a plane's normal
 * crosses it */
#include "stages/stage_cells.h"
#include "collision/contact.h"
#include "motion/vector.h"
#include "task/draw.h"

typedef struct {
    Vec3 start, end;
    Line line;
    BoundingSphere bounds;
    int id;
} ContactSweep;

enum { SWEEP_LIMIT = 10, PLANE_LIMIT = 20 };
static StagePlane hits[SWEEP_LIMIT];
static unsigned hit_count;
static StagePlane **destinations[SWEEP_LIMIT];
static ContactSweep sweeps[SWEEP_LIMIT];
static unsigned sweep_count;
static StagePlane planes[PLANE_LIMIT];
static unsigned plane_count;

static StagePlane *test_sweep(ContactSweep *sweep, StagePlane *plane);
static int crosses_triangle(ContactSweep *sweep, Plane *plane, Vec3 *tri);

void reset_plane_contacts(void)
{
    plane_count = 0;
    sweep_count = 0;
    hit_count = 0;
}

/* SWEEP_OFFSET(i) is i * sizeof(ContactSweep), a 17-word struct.
 * PLANE_AT(array, i) is &array[i], for a 112-byte StagePlane. both spell
 * the multiply in shifts, as the original computes it */
#define SWEEP_OFFSET(i) ((((i) << 4) + (unsigned)(i)) * sizeof(int))
#define PLANE_AT(array, i)                                                     \
    ((StagePlane *)((char *)(array) + (((i) << 3) - (unsigned)(i)) * 16))
#define SWEEP_ID (*(int *)((char *)&sweeps->id + offset))
#define DESTINATION (*(StagePlane ***)((char *)destinations + slot))

#pragma opt_propagation off
#pragma opt_common_subs off
#pragma opt_strength_reduction off
#pragma opt_loop_invariants off
void resolve_plane_contacts(void)
{
    unsigned offset;
    ContactSweep *sweep;
    unsigned slot, i, j;
    StagePlane *plane;
    Task *task;

    for (i = 0, offset = SWEEP_OFFSET(i),
        sweep = (ContactSweep *)((char *)sweeps + offset), slot = i;
         i < sweep_count; offset += sizeof(ContactSweep), ++sweep,
        slot += sizeof(StagePlane **), ++i) {
        task = find_task(SWEEP_ID);
        if (task && task->work) {
            task->work->offset.x = 0;
            task->work->offset.y = 0;
            task->work->offset.z = 0;
        }
        for (j = 0, plane = PLANE_AT(planes, j); j < plane_count;
             ++plane, ++j) {
            *DESTINATION = test_sweep(sweep, plane);
            if (*DESTINATION) {
                task = find_task(SWEEP_ID);
                if (task && task->work) {
                    task->work->offset = (*DESTINATION)->offset;
                    task->work->secondary.x = -task->work->offset.x;
                    task->work->secondary.y = -task->work->offset.y;
                    task->work->secondary.z = -task->work->offset.z;
                    if (SWEEP_ID == TASK_PLAYER) {
                        draw_offset = task->work->offset;
                    }
                }
                break;
            }
        }
    }
}

#pragma opt_propagation reset
#pragma opt_common_subs reset
#pragma opt_strength_reduction reset
#pragma opt_loop_invariants reset

void register_stage_plane(StagePlane *plane)
{
    if (plane_count < PLANE_LIMIT) {
        *PLANE_AT(planes, plane_count) = *plane;
        ++plane_count;
    } else {
        for (;;) {
        }
    }
}

/* *dest stays null for a segment that doesn't move. a plane that
 * resolve_plane_contacts puts there is a copy, valid until the next
 * reset_plane_contacts */
void query_player_contact(Vec3 *start, Vec3 *end, StagePlane **dest, int id)
{
    ContactSweep *sweep;
    *dest = 0;
    if (start->x == end->x && start->y == end->y && start->z == end->z) {
        return;
    }
    /* @bug the original checks PLANE_LIMIT, so sweeps 11 to 20 run past the
     * ends of sweeps, destinations and hits. the port checks SWEEP_LIMIT */
#ifdef NONMATCHING
    if (sweep_count < SWEEP_LIMIT) {
#else
    if (sweep_count < PLANE_LIMIT) {
#endif
        sweep = (ContactSweep *)((char *)sweeps + SWEEP_OFFSET(sweep_count));
        sweep->start = *start;
        sweep->end = *end;
        make_line(&sweep->line, start, end);
        sweep->bounds.center.x = (end->x + start->x) * 0.5F;
        sweep->bounds.center.y = (end->y + start->y) * 0.5F;
        sweep->bounds.center.z = (end->z + start->z) * 0.5F;
        sweep->bounds.radius = vector_distance(start, end) * 0.5F + 1.0F;
        normalize_vector(&sweep->line.direction);
        sweep->id = id;
        destinations[sweep_count] = dest;
        ++sweep_count;
    } else {
        for (;;) {
        }
    }
}

static StagePlane *test_sweep(ContactSweep *sweep, StagePlane *plane)
{
    Plane side;
    StagePlane *result;
    if (bounds_overlap(&sweep->bounds, (Bounds *)plane) &&
        segment_overlaps(&sweep->start, &sweep->end, (Bounds *)plane)) {
        side.normal.x = plane->normal.x;
        side.normal.y = plane->normal.y;
        side.normal.z = plane->normal.z;
        side.point.x = plane->corners[0].x;
        side.point.y = plane->corners[0].y;
        side.point.z = plane->corners[0].z;
        if (crosses_triangle(sweep, &side, &plane->corners[0])) {
            result = PLANE_AT(hits, hit_count);
            *result = *plane;
            ++hit_count;
            return result;
        }
        side.point.x = plane->corners[1].x;
        side.point.y = plane->corners[1].y;
        side.point.z = plane->corners[1].z;
        if (crosses_triangle(sweep, &side, &plane->corners[1])) {
            result = PLANE_AT(hits, hit_count);
            *result = *plane;
            ++hit_count;
            return result;
        }
    }
    return 0;
}

static int crosses_triangle(ContactSweep *sweep, Plane *plane, Vec3 *tri)
{
    Vec3 point, offsets[3], normals[3];
    float a, b, c;
    if (vector_dot(&sweep->line.direction, &plane->normal) > 0) {
        return 0;
    }
    if (njDistanceP2PL(&sweep->bounds.center, plane, 0) >
        sweep->bounds.radius) {
        return 0;
    }
    if (njDistanceL2PL(&sweep->line, plane, &point) != 0) {
        return 0;
    }
    difference(&offsets[0], &point, &sweep->start);
    difference(&offsets[1], &point, &sweep->end);
    if (vector_dot(&offsets[0], &offsets[1]) > 0) {
        return 0;
    }
    difference(&offsets[0], &tri[0], &point);
    difference(&offsets[1], &tri[1], &point);
    difference(&offsets[2], &tri[2], &point);
    if (njOuterProduct(&offsets[1], &offsets[2], &normals[0]) == 0) {
        goto accepted;
    }
    if (njOuterProduct(&offsets[2], &offsets[0], &normals[1]) == 0) {
        goto accepted;
    }
    if (njOuterProduct(&offsets[0], &offsets[1], &normals[2]) == 0) {
        goto accepted;
    }
    a = vector_dot(&normals[0], &normals[1]);
    b = vector_dot(&normals[1], &normals[2]);
    c = vector_dot(&normals[2], &normals[0]);
    if ((a > 0 || b > 0 || c > 0) && (a < 0 || b < 0 || c < 0)) {
        return 0;
    }
accepted:
    return 1;
}
