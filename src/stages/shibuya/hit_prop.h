#ifndef JGR_STAGE1_HIT_PROP_H
#define JGR_STAGE1_HIT_PROP_H

#include "event/attract.h"
#include "draw/matrix.h"
#include "stages/motion_prop.h"
#include "collision/bodies.h"

typedef struct {
    Task task;
    StageObjectPlacement *placement;
    int state;
    Vec3 position;
    Angles rotation;
    float scale_z;
    Model *model;
    TextureList *textures;
    /* a hit at rest sets track to first or second. the update turns its axis
     * by the prop's yaw. the side of it the hitting body's direction lies on
     * picks the track */
    KeyMotion *track, *first, *second;
    CollisionBody *body;
    Hit *hits;
    float frame, speed;
    SoundEffect *sound;
    int reserved;
    int sound_id;
} Stage1Swing;

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
    KeyMotion *track;
    float frame;
} Stage1SwingCommand;

extern KeyMotion *stage1_swing_0, *stage1_swing_1, *stage1_swing_2,
    *stage1_swing_3;
extern KeyMotion *stage1_swing_4, *stage1_swing_5, *stage1_swing_6,
    *stage1_swing_7;
/* the axis update_stage1_swing turns by the prop's yaw */
extern Vec3 stage1_swing_axis;

void init_stage1_swing(Stage1Swing *prop, StageObjectPlacement *placement);
void destroy_stage1_swing(Stage1Swing *prop);
/* a hit at rest plays first or second to its last frame. the prop holds that
 * frame until the stage reference is over 200 units away. then it plays the
 * track back to its first frame */
void update_stage1_swing(Stage1Swing *prop);
void draw_stage1_swing(Stage1Swing *prop);
void prepare_stage1_swing(Stage1Swing *prop);
void init_stage1_swing_command(Stage1Swing *prop, Stage1SwingCommand *cmd);
void destroy_stage1_swing_command(Stage1SwingCommand *cmd);
void draw_stage1_swing_command(Stage1SwingCommand *cmd);

static inline void place_stage1_swing(Stage1Swing *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
}

/* the axis update_stage1_gate turns by the gate's yaw */
extern Vec3 stage1_gate_axis;

#endif
