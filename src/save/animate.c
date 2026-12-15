#include "save/models.h"
#include "motion/sampling.h"

/* the z offset at which animate_raised and animate_range draw the model they
 * animate */
#define RAISE_Z 0.25F

#define WRAP_FRAME(frame, motion)                                              \
    do {                                                                       \
        if ((frame) >= (motion)->frames) {                                     \
            (frame) %= (motion)->frames;                                       \
        }                                                                      \
    } while (0)

#ifdef NONMATCHING
static inline int can_animate(Motion **entry, float frame)
{
    return entry && *entry && (*entry)->frames && finite_float(frame) &&
           frame >= 0 && frame < 0x1p31F;
}
#else
#define can_animate(entry, frame) (entry)
#endif

int animate_once(Model ***models, Motion ***motions, float frame)
{
    int done = 0;
    while (*models && *motions) {
#ifdef NONMATCHING
        if (can_animate(*motions, frame) && frame < (**motions)->frames) {
#else
        if (frame < (**motions)->frames) {
#endif
            draw_motion(**models, **motions, frame, MESH_EASY);
            done = 0;
        } else {
            njCnkEasyDrawObject(**models);
            done = 1;
        }
        models++;
        motions++;
    }
    return done;
}

int animate_loop(Model ***models, Motion ***motions, float frame)
{
    int still = 0;
    while (*models) {
        if (can_animate(*motions, frame)) {
            int motion_frame = (int)frame;
            WRAP_FRAME(motion_frame, **motions);
            draw_motion(**models, **motions, motion_frame, MESH_EASY);
            still = 0;
        } else {
            njCnkEasyDrawObject(**models);
            still = 1;
        }
        motions++;
        models++;
    }
    return still;
}

int animate_selection(Model ***models, Motion ***motions, float frame,
                      int selected)
{
    int still = 0;
    int model_index = 0;
    while (*models) {
        if (can_animate(*motions, frame) && model_index == selected) {
            int motion_frame = (int)frame;
            WRAP_FRAME(motion_frame, **motions);
            draw_motion(**models, **motions, motion_frame, MESH_EASY);
            still = 0;
        } else {
            njCnkEasyDrawObject(**models);
            still = 1;
        }
        motions++;
        models++;
        model_index++;
    }
    return still;
}

int animate_raised(Model ***models, Motion ***motions, float frame,
                   int selected)
{
    int motion_frame;
    int still = 0;
    int model_index = 0;
    while (*models) {
        if (can_animate(*motions, frame) && model_index == selected) {
            motion_frame = (int)frame;
            WRAP_FRAME(motion_frame, **motions);
            njPushMatrix(0);
            translate(0, 0, RAISE_Z);
            draw_motion(**models, **motions, motion_frame, MESH_EASY);
            njPopMatrix(1);
            still = 0;
        } else {
            njCnkEasyDrawObject(**models);
            still = 1;
        }
        motions++;
        models++;
        model_index++;
    }
    return still;
}

int animate_range(Model ***models, Motion ***motions, float frame, int selected,
                  int start, int count)
{
    int motion_frame;
    int still = 0;
    int model_index = start, drawn = 0;
#ifdef NONMATCHING
    int i;
    if (start < 0 || count <= 0) {
        return 0;
    }
    for (i = 0; i < start; ++i) {
        if (!models[i]) {
            return 0;
        }
    }
#endif
    models += start;
    motions += start;
#ifdef NONMATCHING
    while (drawn < count && *models) {
#else
    while (*models && drawn < count) {
#endif
        if (can_animate(*motions, frame) && model_index == selected) {
            motion_frame = (int)frame;
            WRAP_FRAME(motion_frame, **motions);
            njPushMatrix(0);
            translate(0, 0, RAISE_Z);
            draw_motion(**models, **motions, motion_frame, MESH_EASY);
            njPopMatrix(1);
            still = 0;
        } else {
            njCnkEasyDrawObject(**models);
            still = 1;
        }
        motions++;
        models++;
        model_index++;
        drawn++;
    }
    return still;
}
