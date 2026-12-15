#include "save/scene.h"
#include "save/models.h"

/* the x distance from slot 0 to slot 1. slot 0's selected_model and slot 1's
 * idle_model are drawn where the model stands. the other two move by this */
#define SLOT_SPACING 30.51976F

void draw_slot(int status, int slot, float frame)
{
    Model *model;
    Motion *motion;
#ifdef NONMATCHING
    if (status != SELECTED && status != AVAILABLE && status != UNAVAILABLE) {
        return;
    }
#endif
    njPushMatrix(0);
    if (status == SELECTED) {
        model = selected_model;
        motion = selected_motion;
        if (slot == 1) {
            translate(SLOT_SPACING, 0, 0);
        }
    } else if (status == AVAILABLE || status == UNAVAILABLE) {
        model = idle_model;
        motion = 0;
        if (slot == 0) {
            translate(-SLOT_SPACING, 0, 0);
        }
    } else {
        return;
    }
    if (!motion) {
        njCnkEasyDrawObject(model);
    } else {
        int motion_frame = (int)frame;
        if (motion_frame >= motion->frames) {
            motion_frame %= motion->frames;
        }
        draw_motion(model, motion, motion_frame, MESH_EASY);
    }
    njPopMatrix(1);
}
