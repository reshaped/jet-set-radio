#include "collision/keyframes.h"

typedef void (*CollisionPartKeyWalker)(CollisionModel *, CollisionPart **,
                                       Bounds *, KeyState *);

void walk_collision_positions(CollisionModel *node, CollisionPart **part,
                              Bounds *bounds, KeyState *state);
void walk_collision_rotations(CollisionModel *node, CollisionPart **part,
                              Bounds *bounds, KeyState *state);
void walk_collision_scales(CollisionModel *node, CollisionPart **part,
                           Bounds *bounds, KeyState *state);

CollisionPartKeyWalker collision_key_walkers[KEY_TRACK_COUNT] = {
    walk_collision_positions, walk_collision_rotations, walk_collision_scales};

int transform_collision_track(CollisionGroup *group, KeyMotion *track,
                              float frame)
{
    KeyState state;
    CollisionPart *part;
    int format;
    unsigned first, second;

#ifdef NONMATCHING
    if (!track || !track->tracks || !collision_frame(&frame, track->frames)) {
        return 0;
    }
#else
    group->bounds.min.x = UNSET_BOUND;
#endif
    if (track->channels < KEY_CHANNEL_COUNT) {
        format = group_track_formats[track->channels];
    }
#if defined(NONMATCHING) || !defined(__SH4__)
    else {
        return 0; /* the original has no else, and leaves format unset */
    }
#endif
#ifdef NONMATCHING
    if (format < 0 || format >= KEY_TRACK_COUNT) {
        return 0;
    }
    group->bounds.min.x = UNSET_BOUND;
#endif
    first = floorf(frame);
    second = ceil(frame);
    if (second >= track->frames) {
        second = 0;
    }
    state.track = track->tracks;
    state.first = first;
    state.second = second;
    state.weight = njFraction(frame);
    part = group->parts;
    collision_key_walkers[format](group->model, &part, &group->bounds, &state);
    return 1;
}

/* @bug in this walker and walk_collision_rotations, the original never moves
 * a COLLISION_TRANSFORM node's attachments. the port does */
void walk_collision_positions(CollisionModel *node, CollisionPart **part,
                              Bounds *bounds, KeyState *state)
{
    while (node) {
        PositionTrack *track = state->track;
        VectorKey *position = track->positions;
        njPushMatrixEx();
        key_position(node, position, track->position_count, state);
        njRotateEx(&node->rotation, 0);
        njScaleEx(&node->scale);
        if (node->type != COLLISION_TRANSFORM) {
            animate_collision_part(node, *part, bounds);
        }
#ifdef NONMATCHING
        else {
            transform_attachments(node->attachments);
        }
#endif
        state->track = (PositionTrack *)state->track + 1;
        ++*part;
        if (node->child) {
            walk_collision_positions(node->child, part, bounds, state);
        }
        njPopMatrixEx();
        node = node->sibling;
    }
}

void walk_collision_rotations(CollisionModel *node, CollisionPart **part,
                              Bounds *bounds, KeyState *state)
{
    while (node) {
        RotationTrack *track = state->track;
        VectorKey *position = track->positions;
        RotationKey *rotation = track->rotations;
        njPushMatrixEx();
        key_position(node, position, track->position_count, state);
        key_rotation(node, rotation, track->rotation_count, state);
        njScaleEx(&node->scale);
        if (node->type != COLLISION_TRANSFORM) {
            animate_collision_part(node, *part, bounds);
        }
#ifdef NONMATCHING
        else {
            transform_attachments(node->attachments);
        }
#endif
        state->track = (RotationTrack *)state->track + 1;
        ++*part;
        if (node->child) {
            walk_collision_rotations(node->child, part, bounds, state);
        }
        njPopMatrixEx();
        node = node->sibling;
    }
}

void walk_collision_scales(CollisionModel *node, CollisionPart **part,
                           Bounds *bounds, KeyState *state)
{
    while (node) {
        ScaleTrack *track = state->track;
        VectorKey *position = track->positions;
        RotationKey *rotation = track->rotations;
        VectorKey *scale = track->scales;
        njPushMatrixEx();
        key_position(node, position, track->position_count, state);
        key_rotation(node, rotation, track->rotation_count, state);
        key_scale(node, scale, track->scale_count, state);
        animate_collision_part(node, *part, bounds);
        state->track = (ScaleTrack *)state->track + 1;
        ++*part;
        if (node->child) {
            walk_collision_scales(node->child, part, bounds, state);
        }
        njPopMatrixEx();
        node = node->sibling;
    }
}
