#ifndef JGR_STAGE3_BREAKABLE_H
#define JGR_STAGE3_BREAKABLE_H

#include "stages/motion_prop.h"

/* create_stage3_breakable's flags. PROP_GROUP5 takes the model from group
 * 5's tables instead of group 3's. PROP_STATIC draws it without a motion and
 * keeps it after a hit. PROP_LOOP loops the motion until a hit */
enum { PROP_STATIC = 16, PROP_LOOP = 32, PROP_GROUP5 = 128 };

enum BreakableState {
    BREAKABLE_INIT,
    BREAKABLE_IDLE,
    BREAKABLE_HIT,
    BREAKABLE_REMOVE
};

typedef struct {
    Task task;
    int state;
    unsigned flags;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures;
    Model *model;
    Motion *motion;
    float frame;
    UvAnimation *uv;
    CollisionBody *body;
    Hit *hits;
    Stage3Placement *placement;
} Stage3Breakable;

Task *create_stage3_breakable(Task *parent, Stage3Placement *placement,
                              int flags);

void init_stage3_breakable(Task *task);
void update_stage3_breakable(Task *task);
void draw_stage3_breakable(Task *task);
void destroy_stage3_breakable(Task *task);

#endif
