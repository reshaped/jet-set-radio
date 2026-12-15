#include "collision/keyframes.h"

typedef void (*BodyPartKeyWalker)(CollisionModel *, BodyPart **,
                                  BoundingSphere *, KeyState *);

void walk_body_positions(CollisionModel *node, BodyPart **part,
                         BoundingSphere *bounds, KeyState *state);
void walk_body_rotations(CollisionModel *node, BodyPart **part,
                         BoundingSphere *bounds, KeyState *state);
void walk_body_scales(CollisionModel *node, BodyPart **part,
                      BoundingSphere *bounds, KeyState *state);

BodyPartKeyWalker body_key_walkers[KEY_TRACK_COUNT] = {
    walk_body_positions, walk_body_rotations, walk_body_scales};

int transform_body_track(CollisionBody *body, KeyMotion *track, float frame)
{
    KeyState state;
    BodyPart *part;
    int format;
    unsigned first, second;

#ifdef NONMATCHING
    if (!track || !track->tracks || !collision_frame(&frame, track->frames)) {
        return 0;
    }
#else
    body->bounds.radius = -1;
#endif
    if (track->channels < KEY_CHANNEL_COUNT) {
        format = body_track_formats[track->channels];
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
    body->bounds.radius = -1;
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
    part = body->parts;
    body_key_walkers[format](body->model, &part, &body->bounds, &state);
    return 1;
}

/* @bug in this walker and walk_body_rotations, the original moves neither a
 * SHAPE_NONE node's attachments nor its part. the port moves the attachments */
void walk_body_positions(CollisionModel *node, BodyPart **part,
                         BoundingSphere *bounds, KeyState *state)
{
    while (node) {
        PositionTrack *track = state->track;
        VectorKey *position = track->positions;
        njPushMatrixEx();
        key_position(node, position, track->position_count, state);
        njRotateEx(&node->rotation, 0);
        njScaleEx(&node->scale);
        if (node->type != SHAPE_NONE) {
            animate_body_part(node, *part, bounds);
        }
#ifdef NONMATCHING
        else {
            transform_attachments(node->attachments);
        }
#endif
        state->track = (PositionTrack *)state->track + 1;
        ++*part;
        if (node->child) {
            walk_body_positions(node->child, part, bounds, state);
        }
        njPopMatrixEx();
        node = node->sibling;
    }
}

void walk_body_rotations(CollisionModel *node, BodyPart **part,
                         BoundingSphere *bounds, KeyState *state)
{
    while (node) {
        RotationTrack *track = state->track;
        VectorKey *position = track->positions;
        RotationKey *rotation = track->rotations;
        njPushMatrixEx();
        key_position(node, position, track->position_count, state);
        key_rotation(node, rotation, track->rotation_count, state);
        njScaleEx(&node->scale);
        if (node->type != SHAPE_NONE) {
            animate_body_part(node, *part, bounds);
        }
#ifdef NONMATCHING
        else {
            transform_attachments(node->attachments);
        }
#endif
        state->track = (RotationTrack *)state->track + 1;
        ++*part;
        if (node->child) {
            walk_body_rotations(node->child, part, bounds, state);
        }
        njPopMatrixEx();
        node = node->sibling;
    }
}

void walk_body_scales(CollisionModel *node, BodyPart **part,
                      BoundingSphere *bounds, KeyState *state)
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
        animate_body_part(node, *part, bounds);
        state->track = (ScaleTrack *)state->track + 1;
        ++*part;
        if (node->child) {
            walk_body_scales(node->child, part, bounds, state);
        }
        njPopMatrixEx();
        node = node->sibling;
    }
}
