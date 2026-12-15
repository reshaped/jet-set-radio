#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "motion/mesh.h"
#include "ninja_memory.h"
#include "stages/stage_targets.h"
#include "task/pool.h"

static int fail, allocations;

void *syMalloc(unsigned size)
{
    ++allocations;
    if (fail) {
        return 0;
    }
    return memset(malloc(size), 0xa5, size);
}

void njMemCopy(void *dst, const void *src, int size)
{
    memcpy(dst, src, size);
}

/* the syMalloc stub fills each block with 0xa5. the port clears flashing
 * before the transform */
void transform_target(TargetState *state)
{
    assert(!state->flashing);
}

void refresh_target_paint(TargetState *state)
{
    paint_target_model(state, state->model, state->object->paint);
}

static void paint(void)
{
    /* each list holds one vertex, colored 123 in vertices and 456 in
     * detail_vertices */
    int vertices[] = {TARGET_XYZ_COLOR, 1 << TARGET_COUNT_SHIFT, [5] = 123,
                      255};
    int detail_vertices[] = {TARGET_XYZ_NORMAL_COLOR, 1 << TARGET_COUNT_SHIFT,
                             [8] = 456, 255};
    short polygons[] = {255};
    /* a paint word keeps its stroke in the upper half. the lower half is the
     * progress where the vertex starts to fade in. an alternate target paints
     * stroke 25 at once */
    unsigned stroke = 8, alternate_stroke = 25 << 16;
    Mesh mesh = {.vertices = vertices, .polygons = polygons};
    Mesh detail = {.vertices = detail_vertices};
    Model sibling = {0}, child = {.mesh = &detail};
    Model root = {.mesh = &mesh, .child = &child, .sibling = &sibling};
    TargetPaint branch = {.vertices = &alternate_stroke};
    TargetPaint colors = {.vertices = &stroke, .child = &branch};
    TargetPoint point;
    TargetVolume volume;
    StageObject object = {.model = &root,
                          .paint = &colors,
                          .points = &point,
                          .point_count = 1,
                          .volumes = &volume,
                          .volume_count = 1};
    TargetState *state = create_target_instance(&object, 1);
    assert(state && state->model != &root);
    assert(state->points != &point && state->volumes != &volume);
    assert(state->model->mesh != &mesh &&
           state->model->mesh->polygons == polygons);
    assert(state->model->mesh->vertices[5] == 0);
    assert(state->model->child->mesh->vertices[8] == -1);
    assert(state->model->sibling && !state->model->sibling->mesh);
    /* the fade runs 32 units from progress 8. at 24 the alpha is 127, and at
     * 40 the vertex is opaque white. root's child now has no paint, and the
     * port skips it */
    state->progress = 24;
    colors.child = 0;
    refresh_target_paint(state);
    assert(state->model->mesh->vertices[5] == 0x7fffffff);
    state->progress = 40;
    refresh_target_paint(state);
    assert(state->model->mesh->vertices[5] == -1);
    assert(vertices[5] == 123 && detail_vertices[8] == 456);
    free(state);
}

static void invalid(void)
{
    int vertices[] = {0, 1 << TARGET_COUNT_SHIFT};
    Mesh mesh = {.vertices = vertices};
    Model child = {.mesh = &mesh}, root = {.child = &child};
    StageObject object = {.model = &root};
    TargetPoint point;
    TargetVolume volume;
    unsigned size = ~0U;
    allocations = 0;
    /* the port sizes a model to 0 when a vertex list's type is unknown. the
     * original loops forever on that type */
    size_target_model(&root, &size);
    assert(!size);
    assert(!create_target_instance(0, 0));
    assert(!create_target_instance(&object, 0));
    /* the port refuses an object whose points or volumes are missing, or
     * whose size overflows. it refuses each before syMalloc */
    object.model = 0;
    object.point_count = 1;
    assert(!create_target_instance(&object, 0));
    object.points = &point;
    object.point_count = ~0U;
    assert(!create_target_instance(&object, 0));
    object.point_count = 1;
    object.volumes = &volume;
    object.volume_count = ~0U;
    assert(!create_target_instance(&object, 0));
    assert(!allocations);
    object.volume_count = 1;
    fail = 1;
    assert(!create_target_instance(&object, 0));
    assert(allocations == 1);
}

int main(void)
{
    paint();
    invalid();
    return 0;
}
