#include "archives/relocate.h"
#include "collision/model.h"
#include "stages/stage_targets.h"

/* REBASE relocates a ref, and RELOCATE a link (relocate.h) */
#define REBASE(ptr) ((ptr) = (void *)((AssetAddress)(ptr) + base - old_base))
#define RELOCATE(ptr) ((ptr) = (void *)((AssetAddress)(ptr) + base))

/* the bits of a KeyMotion's interpolation that count a track's key arrays */
enum { KEY_TRACK_WIDTH_MASK = 0xf };

#define TRACK_LAYOUT(n)                                                        \
    typedef struct {                                                           \
        void *keys[n];                                                         \
        unsigned counts[n];                                                    \
    } KeyTrack##n;                                                             \
    void relocate_keys_##n(Model *model, KeyTrack##n **tracks,                 \
                           AssetAddress base)

TRACK_LAYOUT(1);
TRACK_LAYOUT(2);
TRACK_LAYOUT(3);
TRACK_LAYOUT(4);
TRACK_LAYOUT(5);

void relocate_model_ref(Model **ref, AssetAddress old_base, AssetAddress base)
{
    if (*ref != (Model *)-1) {
        REBASE(*ref);
        relocate_model(*ref, base);
    }
}

void relocate_motion_ref(Model *model, Motion **ref, AssetAddress old_base,
                         AssetAddress base)
{
    MotionTrack *tracks;
    if (*ref != UNUSED_MOTION) {
        REBASE(*ref);
        RELOCATE((*ref)->tracks);
        tracks = (*ref)->tracks;
        relocate_tracks(model, &tracks, base);
    }
}

void relocate_collision_ref(CollisionModel **ref, AssetAddress old_base,
                            AssetAddress base)
{
    REBASE(*ref);
    relocate_collision_tree(*ref, base);
}

void relocate_target_ref(StageObject **ref, AssetAddress old_base,
                         AssetAddress base)
{
    if (*ref != (StageObject *)-1) {
        REBASE(*ref);
        REBASE((*ref)->points);
        REBASE((*ref)->volumes);
        relocate_model_ref(&(*ref)->model, old_base, base);
        REBASE((*ref)->paint);
        relocate_target_paint((*ref)->paint, base);
    }
}

void relocate_keys(Model *model, KeyMotion **ref, AssetAddress old_base,
                   AssetAddress base)
{
    Model single;
    union {
        void *raw;
        KeyTrack1 *one;
        KeyTrack2 *two;
        KeyTrack3 *three;
        KeyTrack4 *four;
        KeyTrack5 *five;
    } tracks;
    unsigned width;
    REBASE(*ref);
    RELOCATE((*ref)->tracks);
    tracks.raw = (*ref)->tracks;
    width = (*ref)->interpolation & KEY_TRACK_WIDTH_MASK;
    if (!model) {
        single.child = single.sibling = 0;
        model = &single;
    }
    switch (width) {
    case 1:
        relocate_keys_1(model, &tracks.one, base);
        break;
    case 2:
        relocate_keys_2(model, &tracks.two, base);
        break;
    case 3:
        relocate_keys_3(model, &tracks.three, base);
        break;
    case 4:
        relocate_keys_4(model, &tracks.four, base);
        break;
    case 5:
        relocate_keys_5(model, &tracks.five, base);
        break;
    }
}

void relocate_key_asset(KeyAsset **ref, AssetAddress old_base,
                        AssetAddress base)
{
    REBASE(*ref);
    RELOCATE((*ref)->data);
    relocate_keys(0, &(*ref)->motion, 0, base);
}

void relocate_model(Model *model, AssetAddress base)
{
    while (model) {
        if (model->mesh) {
            RELOCATE(model->mesh);
            if (model->mesh->vertices) {
                RELOCATE(model->mesh->vertices);
            }
            if (model->mesh->polygons) {
                RELOCATE(model->mesh->polygons);
            }
        }
        if (model->child) {
            RELOCATE(model->child);
            relocate_model(model->child, base);
        }
        if (model->sibling) {
            RELOCATE(model->sibling);
        }
        model = model->sibling;
    }
}

void relocate_tracks(Model *model, MotionTrack **tracks, AssetAddress base)
{
    while (model) {
        if ((*tracks)->positions) {
            RELOCATE((*tracks)->positions);
        }
        if ((*tracks)->rotations) {
            RELOCATE((*tracks)->rotations);
        }
        if ((*tracks)->scales) {
            RELOCATE((*tracks)->scales);
        }
        ++*tracks;
        if (model->child) {
            relocate_tracks(model->child, tracks, base);
        }
        model = model->sibling;
    }
}

void relocate_collision_tree(CollisionModel *node, AssetAddress base)
{
    while (node) {
        if (node->shape) {
            RELOCATE(node->shape);
            if (node->type == COLLISION_MESH) {
                Geometry *mesh = node->shape;
                Face *face;
                unsigned short i;
                RELOCATE(mesh->vertices);
                RELOCATE(mesh->faces);
                face = mesh->faces;
                for (i = 0; i < mesh->face_count; ++i, ++face) {
                    RELOCATE(face->indices);
                }
            }
        }
        if (node->attachments) {
            RELOCATE(node->attachments);
            RELOCATE(node->attachments->points);
        }
        if (node->child) {
            RELOCATE(node->child);
            relocate_collision_tree(node->child, base);
        }
        if (node->sibling) {
            RELOCATE(node->sibling);
        }
        node = node->sibling;
    }
}

void relocate_target_paint(TargetPaint *link, AssetAddress base)
{
    while (link) {
        if (link->vertices) {
            RELOCATE(link->vertices);
        }
        if (link->child) {
            RELOCATE(link->child);
            relocate_target_paint(link->child, base);
        }
        if (link->sibling) {
            RELOCATE(link->sibling);
        }
        link = link->sibling;
    }
}

#define FIX_KEY(i)                                                             \
    if ((*tracks)->keys[i])                                                    \
        RELOCATE((*tracks)->keys[i]);
#define RELOCATE_KEYS(n, fields)                                               \
    void relocate_keys_##n(Model *model, KeyTrack##n **tracks,                 \
                           AssetAddress base)                                  \
    {                                                                          \
        while (model) {                                                        \
            fields;                                                            \
            ++*tracks;                                                         \
            if (model->child)                                                  \
                relocate_keys_##n(model->child, tracks, base);                 \
            model = model->sibling;                                            \
        }                                                                      \
    }

RELOCATE_KEYS(1, FIX_KEY(0))
RELOCATE_KEYS(2, FIX_KEY(0) FIX_KEY(1))
RELOCATE_KEYS(3, FIX_KEY(0) FIX_KEY(1) FIX_KEY(2))
RELOCATE_KEYS(4, FIX_KEY(0) FIX_KEY(1) FIX_KEY(2) FIX_KEY(3))
RELOCATE_KEYS(5, FIX_KEY(0) FIX_KEY(1) FIX_KEY(2) FIX_KEY(3) FIX_KEY(4))
