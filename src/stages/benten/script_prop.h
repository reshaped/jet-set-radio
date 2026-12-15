#ifndef JGR_STAGE3_SCRIPT_PROP_H
#define JGR_STAGE3_SCRIPT_PROP_H

#include "stages/motion_prop.h"

enum { SCRIPT_PROP_ENABLED = 1 };

enum ScriptPropState {
    SCRIPT_PROP_INIT,
    SCRIPT_PROP_START,
    SCRIPT_PROP_ACTIVE,
    SCRIPT_PROP_REMOVE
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
    CollisionGroup *collision;
    Hit *hits;
    Stage3Placement *placement;
} Stage3ScriptProp;

/* the script prop create_stage3_script_prop made last. destroying any
 * script prop sets it to null */
extern Stage3ScriptProp *stage3_script_prop;

Task *create_stage3_script_prop(Task *parent, Stage3Placement *placement);
/* set SCRIPT_PROP_ENABLED on stage3_script_prop, unless it is null.
 * draw_stage3_script_prop draws a script prop, and update_stage3_script_prop
 * registers its collision, only once it is enabled */
void enable_stage3_script_prop(void);
void init_stage3_script_prop(Stage3ScriptProp *prop, void *arg);
void update_stage3_script_prop(Stage3ScriptProp *prop);
void draw_stage3_script_prop(Stage3ScriptProp *prop);
void destroy_stage3_script_prop(Stage3ScriptProp *prop);

#endif
