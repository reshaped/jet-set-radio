/* an image is an archive member as read into memory. a link is a pointer the
 * image holds. as read, a link holds its target's address less base. when
 * base is the image's address, a link is an offset from its start. relocating
 * a link adds base to it, once after each read of the image.
 *
 * a ref is a pointer into an image that may have been relocated already. a
 * ref holds its target's address less base, plus old_base. old_base is the
 * base the ref was last relocated by, or 0 before its first relocation.
 * relocating a ref adds base less old_base to it. a model, motion or target
 * ref of -1 points at nothing, and stays -1 */
#ifndef JGR_RELOCATE_H
#define JGR_RELOCATE_H

#include "motion/mesh.h"

#ifdef NONMATCHING
#include <stdint.h>
typedef uintptr_t AssetAddress;
#else
typedef unsigned AssetAddress;
#endif

struct CollisionModel;
struct StageObject;
struct TargetPaint;

typedef struct {
    void *data;
    KeyMotion *motion;
} KeyAsset;

/* relocate *ref, then the links of the model tree it points at */
void relocate_model_ref(Model **ref, AssetAddress old_base, AssetAddress base);
/* relocate *ref, then the motion's link to its tracks, and a track for each of
 * model's nodes (relocate_tracks) */
void relocate_motion_ref(Model *model, Motion **ref, AssetAddress old_base,
                         AssetAddress base);
/* relocate *ref, then the links of the collision tree it points at */
void relocate_collision_ref(struct CollisionModel **ref, AssetAddress old_base,
                            AssetAddress base);
/* relocate *ref. the object's points, volumes, model and paint are relocated
 * as refs too, with the same old_base. then relocate the links of the model
 * and paint trees */
void relocate_target_ref(struct StageObject **ref, AssetAddress old_base,
                         AssetAddress base);
/* relocate *ref, then the motion's link to its tracks. then relocate the key
 * arrays of a track for each of model's nodes, in preorder. a null model has
 * one track. the low 4 bits of interpolation count a track's key arrays. a
 * count outside 1 to 5 relocates none */
void relocate_keys(Model *model, KeyMotion **ref, AssetAddress old_base,
                   AssetAddress base);
/* relocate *ref, then the asset's data and motion as links. then relocate the
 * keys of the motion's one track (relocate_keys) */
void relocate_key_asset(KeyAsset **ref, AssetAddress old_base,
                        AssetAddress base);
/* relocate the links of a model tree. they are each node's mesh, child and
 * sibling, and each mesh's vertices and polygons. a mesh two nodes share, or a
 * node two trees share, has its links relocated twice */
void relocate_model(Model *model, AssetAddress base);
/* relocate the links of a track for each of model's nodes, in preorder.
 * *tracks is the first track, and is left past the last */
void relocate_tracks(Model *model, MotionTrack **tracks, AssetAddress base);
/* relocate the links of a collision tree. a mesh's vertices, faces and each
 * face's indices, and an attachment list's points, are relocated even when
 * null */
void relocate_collision_tree(struct CollisionModel *node, AssetAddress base);
void relocate_target_paint(struct TargetPaint *link, AssetAddress base);

#endif
