#ifndef DC_CROWD_H
#define DC_CROWD_H

#include <stdint.h>

/* The compiler proves joint order, branch saves and the layout of the
 * active bank's keys. Both animation samples still use the live frames. */
typedef struct CrowdBody CrowdBody;
const CrowdBody *crowd_model(unsigned bank, unsigned slot, const void *motion,
                             unsigned frames, unsigned *clip_index);
_Bool begin_crowd_pose(const CrowdBody *body, const void *model);
_Bool end_crowd_pose(void);

typedef struct {
    uint16_t words;
    uint8_t joints, frames, index;
} CrowdClip;

enum {
    CROWD_PARENT = 3,
    CROWD_RESTORE = 4,
    CROWD_SCALE = 8,
    CROWD_TRANSLATE = 16
};

typedef struct {
    const void *source;
    uint8_t count, flags;
    uint16_t start;
} CrowdJoint;

/* A partial walk never submits packets. A successful one is published
 * with the surrounding model stream. */
void project_crowd_joint(const CrowdJoint *joint);

typedef struct {
    uint32_t blend, sampling;
    unsigned texture, textured; /* slot + 1, or zero to inherit */
    float diffuse[4];
} CrowdPaint;

typedef struct {
    const CrowdPaint *paint;
    uint16_t count, triangles;
} CrowdRun;

/* The close view uses the original signed strips. A run can span many
 * joints, including joints that overwrite an earlier point slot. */
enum {
    CROWD_NEW_PAINT = 1,
    CROWD_END_JOINT = 2,
    CROWD_LOCAL = 4,
    CROWD_UVN = 8
};

typedef struct {
    int16_t words; /* halfwords from joint.source to the first strip length */
    uint8_t strips, flags;
} CrowdSurface;
_Static_assert(sizeof(CrowdSurface) == 4,
               "eight crowd surfaces per cache line");

/* Quarter units from the actor origin. X and Z are symmetric. */
typedef struct {
    uint8_t x, below, above, z;
} CrowdBounds;

struct CrowdBody {
    const void *model;
    const CrowdJoint *joints;
    const CrowdRun *runs;
    const struct ShineLitSample *corners;
    uint8_t joint_count, run_count;
    uint16_t corner_count;
    /* Easy resets on the chunk's continuation bit, Cel on start == 0. */
    uint8_t clip_count, depth, cel_clip_count;
    const CrowdSurface *surfaces;
    const CrowdBounds *bounds;
};

_Bool cull_crowd_pose(const CrowdBody *body, unsigned clip_index, _Bool easy);

_Bool begin_crowd_cel(const CrowdBody *body);
void draw_crowd_cel_joint(const CrowdJoint *joint);
void end_crowd_cel(void);
#endif
