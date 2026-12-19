/* The anchor owns the root and the child's siblings. The prop can swap
 * out the child while those parts still draw under the anchor's matrix. */
#include <assert.h>
#include "motion/mesh.h"
#include "motion/motion.h"
#include "stages/reactive_prop.h"

_Alignas(Model) unsigned char stage_buffer[256];
static Model *sibling = (Model *)stage_buffer;
static Mesh root, child;
static float distance;
static int midpoint, culled;

int port_is_midpoint(void)
{
    return midpoint;
}

static int children_drawn, animated, anchors, roots, textures;
static Uint32 control;

int stage_in_range(float x, float z)
{
    (void)x;
    (void)z;
    return 1;
}

int in_view_b(Vec3 *p)
{
    (void)p;
    return !culled;
}

float camera_distance_squared(Vec3 *p)
{
    (void)p;
    return distance;
}

void apply_cell_lighting(void)
{
}

void njControl3D(Uint32 flags)
{
    control = flags;
}

int njSetTexture(TextureList *textures_to_set)
{
    (void)textures_to_set;
    ++textures;
    return 0;
}

void njCnkEasyDrawModel(Mesh *mesh)
{
    if (mesh == &root) {
        assert(!control && anchors > roots);
        ++roots;
    } else {
        assert(mesh == &child && control == 0x4400);
        ++children_drawn;
    }
}

int _njCnkEasyDrawModel(Mesh *mesh)
{
    assert(mesh == &child);
    ++children_drawn;
    return 0;
}

void njCnkEasyDrawMotion(Model *model, KeyMotion *motion, float frame)
{
    (void)model;
    (void)motion;
    (void)frame;
    ++animated;
}

void draw_stage_object(Model *model)
{
    assert(model == sibling && control == 0x4400);
    ++anchors;
}

int draw_motion(Model *model, Motion *motion, float frame, int mode)
{
    (void)model;
    (void)frame;
    assert(mode == MESH_EASY && motion);
    ++animated;
    return 0;
}

int main(void)
{
    Motion motion = {0};
    child.vertices = (int *)(stage_buffer + 128);
    child.polygons = (short *)(stage_buffer + 224);
    Model leaf = {.mesh = &child, .sibling = sibling};
    Model model = {.mesh = &root, .child = &leaf};
    ReactiveProp prop = {.near_model = &model, .track = &motion};
    PropAnchor anchor = {.model = &model};

    draw_reactive_prop(&prop);
    assert(children_drawn == 1);
    draw_prop_anchor(&anchor);
    assert(roots == 1 && anchors == 1 && !control);

    prop.state = REACTIVE_PLAY_MOTION;
    draw_reactive_prop(&prop);
    assert(animated == 1 && children_drawn == 1);

    prop.state = REACTIVE_IDLE;
    draw_reactive_prop(&prop);
    draw_prop_anchor(&anchor);
    assert(children_drawn == 2 && anchors == 2 && roots == 2);

    /* The far LOD can be empty. Keep the texture and control changes. */
    distance = 90000.0F;
    draw_reactive_prop(&prop);
    assert(!prop.model);
    anchor.model = prop.model;
    draw_prop_anchor(&anchor);
    assert(textures == 7 && !control && anchors == 2 && roots == 2);

    /* Some stage models have an anchor but no drawable child. */
    distance = 0;
    leaf.mesh = 0;
    draw_reactive_prop(&prop);
    anchor.model = prop.model;
    draw_prop_anchor(&anchor);
    assert(anchors == 3 && roots == 3 && !control && children_drawn == 2);

    /* At the LOD boundary the midpoint may show the distant model even if
     * the final picture culls it. */
    assert(prop.model == &model);
    distance = 90000.0F;
    midpoint = 1;
    draw_reactive_prop(&prop);
    midpoint = 0;
    culled = 1;
    draw_reactive_prop(&prop);
    ReactiveCommand command = {0};
    init_reactive_command(&prop, &command);
    assert(command.model == &model && prop.model == &model);

    /* The intermediate draw still uses its own visible model. */
    culled = 0;
    draw_reactive_prop(&prop);
    assert(!prop.model);
    prop.state = REACTIVE_PLAY_MOTION;
    distance = 0;
    midpoint = 1;
    draw_reactive_prop(&prop);
    assert(animated == 2 && !prop.model);
    midpoint = 0;
    draw_reactive_prop(&prop);
    assert(animated == 3 && prop.model == &model);
    return 0;
}
