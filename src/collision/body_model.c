#include "collision/body_model.h"

/* the bytes of n parts. under CodeWarrior, BODY_BYTES spells
 * sizeof(BodyPart), 48, as 3 times 16 */
#ifdef __MWERKS__
#define BODY_BYTES(n) ((((n) << 1) + (unsigned)(n)) * 16)
#else
#define BODY_BYTES(n) ((n) * sizeof(BodyPart))
#endif

CollisionBody *create_body(int mask, int accepts, int tag,
                           CollisionModel *model)
{
    BodyPart *part;
    unsigned count = 0;
    unsigned size = 0;
    char *data;
    CollisionBody *body;

    size += sizeof(CollisionBody);
    count_collision_parts(model, &count);
#ifdef NONMATCHING
    if (!model || count > (~0U - size) / sizeof(BodyPart)) {
        return 0;
    }
#endif
    size += BODY_BYTES(count);
    size_body_parts(model, &size);
#ifdef NONMATCHING
    if (!size) {
        return 0;
    }
#endif
#if defined(DREAMCAST) && defined(NONMATCHING)
    data = allocate_collision_bytes(size, COLLISION_KIND_body_model);
#else
    data = syMalloc(size);
#ifdef NONMATCHING
    if (!data) {
        return 0;
    }
#endif
#endif
    body = (CollisionBody *)data;
    data += sizeof(CollisionBody);
    body->mask = mask;
    body->accepts = accepts;
    body->tag = tag;
    body->model = model;
    body->parts = (BodyPart *)data;
    data += BODY_BYTES(count);
    body->count = count;
    part = body->parts;
    init_body_parts(model, &part, &data);
    attachment_positions = 0;
    /* a second placing makes each part's previous equal its position */
    transform_body(body->model, body->parts, &body->bounds);
    transform_body(body->model, body->parts, &body->bounds);
    return body;
}

void init_body_parts(CollisionModel *node, BodyPart **part, char **data)
{
    while (node) {
        switch (node->type) {
        case SHAPE_SPHERE:
            (*part)->shape = *data;
            *data += sizeof(BoundingSphere);
            break;
        case SHAPE_CAPSULE:
            (*part)->shape = *data;
            *data += sizeof(CapsuleBounds);
            break;
        case SHAPE_BOX:
            (*part)->shape = *data;
            *data += sizeof(BodyBox);
            break;
        case SHAPE_NONE:
            (*part)->shape = 0;
            break;
        default:
#ifdef NONMATCHING
            return;
#else
            for (;;) {
            }
#endif
        }
        (*part)->type = node->type;
        (*part)->part = node->mask;
        ++*part;
        init_body_parts(node->child, part, data);
        node = node->sibling;
    }
}

void size_body_parts(CollisionModel *node, unsigned *size)
{
    while (node) {
#ifdef NONMATCHING
        unsigned previous = *size;
        if (node->type != SHAPE_NONE && !node->shape) {
            *size = 0;
            return;
        }
#endif
        switch (node->type) {
        case SHAPE_SPHERE:
            *size += sizeof(BoundingSphere);
            break;
        case SHAPE_CAPSULE:
            *size += sizeof(CapsuleBounds);
            break;
        case SHAPE_BOX:
            *size += sizeof(BodyBox);
            break;
        case SHAPE_NONE:
            break;
        default:
#ifdef NONMATCHING
            *size = 0;
            return;
#else
            for (;;) {
            }
#endif
        }
#ifdef NONMATCHING
        if (*size < previous) {
            *size = 0;
            return;
        }
#endif
        size_body_parts(node->child, size);
#ifdef NONMATCHING
        if (!*size) {
            return;
        }
#endif
        node = node->sibling;
    }
}
