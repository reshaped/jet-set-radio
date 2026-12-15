#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "motion/model_pool.h"

/* a vertex is six floats, a position and a normal. a vertex list adds 3
 * words to its vertices: VERTEX_HEADER_WORDS before them and CHUNK_END
 * after */
#define VERTEX_FLOATS 6
#define GUARD_BYTE 0xa5

enum { MAX_VERTICES = 32, WORDS = VERTEX_FLOATS * MAX_VERTICES + 3 };

typedef struct {
    Model model;
    Mesh mesh;
    int vertices[WORDS];
    short polygons[3];
} Node;

void njMemCopy(void *dst, const void *src, int size)
{
    memcpy(dst, src, size);
}

static void init_node(Node *node, int base, int count)
{
    int i;
    node->model.flags = base;
    node->model.position.x = base;
    node->model.mesh = &node->mesh;
    node->mesh.vertices = node->vertices;
    node->vertices[0] = ((VERTEX_FLOATS * count + 1) << 16) | 0x23;
    node->vertices[1] = (count << 16) | base;
    for (i = 0; i < VERTEX_FLOATS * count; ++i) {
        float value = base - i;
        memcpy(node->vertices + i + VERTEX_HEADER_WORDS, &value, sizeof(value));
    }
    node->vertices[VERTEX_FLOATS * count + VERTEX_HEADER_WORDS] = CHUNK_END;
    node->mesh.polygons = node->polygons;
    node->polygons[0] = CHUNK_TEXTURE;
    node->polygons[1] = base;
    node->polygons[2] = CHUNK_END;
    node->mesh.center = (Vec3){base, base + 1, -base};
    node->mesh.radius = base + 2;
}

static void check_node(Model *out, Node *source, int blended)
{
    Mesh *mesh;
    int count = source->vertices[1] >> 16;
    int i;

    assert(out && out != &source->model);
    assert(out->flags == source->model.flags &&
           out->position.x == source->model.position.x);
    mesh = out->mesh;
    assert(mesh && mesh != &source->mesh && mesh->vertices != source->vertices);
    assert(memcmp(mesh->vertices, source->vertices,
                  VERTEX_HEADER_WORDS * sizeof(int)) == 0);
    for (i = 0; i < VERTEX_FLOATS * count; ++i) {
        float value;
        memcpy(&value, mesh->vertices + i + VERTEX_HEADER_WORDS, sizeof(value));
        assert(value == blended - i);
    }
    assert(mesh->vertices[VERTEX_FLOATS * count + VERTEX_HEADER_WORDS] ==
           CHUNK_END);
    if (source->mesh.polygons) {
        assert(mesh->polygons && mesh->polygons != source->polygons);
        assert(memcmp(mesh->polygons, source->polygons,
                      sizeof(source->polygons)) == 0);
    } else {
        assert(!mesh->polygons);
    }
    assert(mesh->center.x == blended && mesh->center.y == blended + 1);
    assert(mesh->center.z == -blended && mesh->radius == blended + 2);
}

/* advance_model_buffer moves the cursor by the first multiple of
 * MODEL_ALIGNMENT above bytes. an aligned chunk takes MODEL_ALIGNMENT more
 * than its size */
static size_t stride(size_t bytes)
{
    return (bytes / MODEL_ALIGNMENT + 1) * MODEL_ALIGNMENT;
}

static void check_counts(char *arena)
{
    Node root[3] = {0};
    int count, i;
    for (count = 0; count <= MAX_VERTICES; ++count) {
        size_t bytes = (VERTEX_FLOATS * count + 3) * sizeof(int);
        char *cursor = arena;
        char *vertices = arena + stride(sizeof(Model)) + stride(sizeof(Mesh));
        Model *out;

        for (i = 0; i < 3; ++i) {
            init_node(&root[i], i * 8, count);
        }
        root[2].mesh.polygons = NULL;
        memset(vertices, GUARD_BYTE, stride(bytes) + 1);
        out = blend_model_tree(&root[0].model, &root[1].model, &root[2].model,
                               0.25F, 0.5F, 0.25F, &cursor);
        check_node(out, &root[2], 8);
        assert((char *)out->mesh->vertices == vertices);
        assert(cursor == vertices + stride(bytes));
        assert((unsigned char)vertices[bytes] == GUARD_BYTE);
        assert((unsigned char)*cursor == GUARD_BYTE);
    }
}

#ifdef NONMATCHING
_Alignas(MODEL_ALIGNMENT) unsigned char stage_buffer[MODEL_BUFFER_SIZE *
                                                     MODEL_BUFFER_COUNT];

static void check_pool(void)
{
    char *cursor;
    int i;
    Node a = {0}, b = {0};
    int invalid_vertices[] = {-1};
    short invalid_polygons[] = {1, -2};
    Model *copy;
    reset_model_pool();
    for (i = 0; i < MODEL_BUFFER_COUNT; ++i) {
        assert(reserve_model_buffer() == MODEL_BUFFERS[i].storage);
    }
    assert(!reserve_model_buffer());
    assert(!copy_model(&a.model));
    cursor = MODEL_BUFFERS[2].storage;
    release_model_buffer(cursor + MODEL_ALIGNMENT);
    assert(!reserve_model_buffer());
    release_model_buffer(cursor);
    assert(reserve_model_buffer() == cursor);
    advance_model_buffer(&cursor, ~0U);
    assert(!cursor);
    cursor = MODEL_BUFFERS[1].storage;
    advance_model_buffer(&cursor, MODEL_BUFFER_SIZE - 2 * MODEL_ALIGNMENT);
    assert(!cursor);
    assert(!vertex_bytes(invalid_vertices));
    assert(!polygon_bytes(invalid_polygons));

    reset_model_pool();
    init_node(&a, 1, 2);
    init_node(&b, 2, 3);
    assert(!blend_models(&a.model, &b.model, &b.model, 1, 0, 0));
    assert(!MODEL_BUFFERS[0].used);
    copy = copy_model(&a.model);
    check_node(copy, &a, 1);
    free_model(copy);
    assert(!MODEL_BUFFERS[0].used);
    a.mesh.vertices = invalid_vertices;
    assert(!copy_model(&a.model));
    assert(!MODEL_BUFFERS[0].used);
}
#endif

int main(void)
{
    Node root[3] = {0}, child[3] = {0}, sibling[3] = {0};
    Model *out;
#ifdef NONMATCHING
    ModelBuffer *pool = MODEL_BUFFERS;
    check_pool();
#else
    ModelBuffer *pool = aligned_alloc(MODEL_BUFFER_SIZE, MODEL_BUFFER_SIZE);
#endif
    char *arena, *cursor;
    int i;

    assert(pool);
    arena = pool->storage;
    check_counts(arena);
    cursor = arena;
    for (i = 0; i < 3; ++i) {
        init_node(&root[i], 8 * i, 2);
        init_node(&child[i], 8 * i + 30, 1);
        init_node(&sibling[i], 8 * i + 60, 3);
        root[i].model.child = &child[i].model;
        root[i].model.sibling = &sibling[i].model;
    }
    child[2].mesh.polygons = NULL;
    /* the three roots' bases are 0, 8 and 16, which these weights blend to
     * 12. children and siblings add 30 and 60 to every base */
    out = blend_model_tree(&root[0].model, &root[1].model, &root[2].model,
                           0.125F, 0.25F, 0.625F, &cursor);
    assert(out == (Model *)arena);
    check_node(out, &root[2], 12);
    check_node(out->child, &child[2], 42);
    check_node(out->sibling, &sibling[2], 72);
    assert(!out->child->child && !out->sibling->sibling);
    assert((char *)out->child < (char *)out->sibling &&
           (char *)out->sibling < cursor);

    cursor = arena;
    assert(!blend_model_tree(NULL, &root[1].model, &root[2].model, 1, 0, 0,
                             &cursor));
    assert(cursor == arena);
    root[1].mesh.vertices = NULL;
    assert(!blend_model_tree(&root[0].model, &root[1].model, &root[2].model, 1,
                             0, 0, &cursor));
    assert(cursor > arena);
#ifndef NONMATCHING
    free(pool);
#endif
    return 0;
}
