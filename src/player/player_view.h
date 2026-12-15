/* the camera task that follows a skater, and the keys by which a replay
 * changes its shot */
#ifndef JGR_PLAYER_VIEW_H
#define JGR_PLAYER_VIEW_H

#include "collision/regions.h"
#include "motion/motion.h"

typedef struct {
    Vec3 light;
    float intensity, ambient;
    unsigned color, dark_color;
    float easy_intensity, easy_ambient;
    Vec3 easy_color;
    float simple_intensity, simple_ambient;
    Vec3 simple_color;
    Vec3 position;
    Angles rotation;
    Vec3 target;
} ViewLighting;

typedef struct {
    int type;
    unsigned flags;
    /* a Camera when type is VIEW_CAMERA_FIXED, a KeyAsset when it is
     * VIEW_CAMERA_ANIMATED. camera/view_commands.h has both enumerators */
    void *data;
} ViewCamera;

/* a key's camera holds while the view's elapsed ticks are below end_tick.
 * update_player_view then steps to the next key without looking for an end.
 * a key whose end_tick elapsed can reach needs a readable key after it */
typedef struct {
    unsigned end_tick;
    ViewCamera camera;
} ViewKey;

typedef struct {
    Task task;
    int active, mode, obstructed;
    /* ticks since reset_player_view. update_player_view adds one */
    unsigned elapsed;
    Vec3 position, desired_position;
    Vec3 target, desired_target;
    int stage_mode;
    Vec3 *stage_position, *stage_target;
    int effect_camera;
    float distance;
    int fov, angle, roll, reserved_angle;
    float height_offset, mode_frame;
    float effect_weight, effect_step;
    Vec3 effect_position, effect_target;
    int reserved_effect[3];
    int initial_fov, final_fov;
    int use_alternate;
    Camera alternate, main, current;
    ViewLighting lighting;
    Segment *ground;
    Hit *ground_hits;
    Segment *sight;
    Hit *sight_hits;
    Segment *path;
    Hit *path_hits;
    int probe_active;
    Vec3 probe_direction, probe_position;
    Segment *probe;
    Hit *probe_hits;
    /* the attract replay's current key, or null when no replay plays */
    ViewKey *keys;
    /* the frame at which the current key's animated shot is sampled */
    float frame;
} PlayerView;

/* write the shot view describes to *out, or return at once if out is null.
 * for a type other than VIEW_CAMERA_FIXED and VIEW_CAMERA_ANIMATED, copy
 * *fallback instead. view's flags say whether position moves the shot and
 * which axes of rotation turn it. another flag aims the shot at target.
 * position and rotation may be null. target must not be null when that flag
 * is set. an animated shot is sampled at *frame, so frame must not be null.
 * *frame then advances by MOTION_STEP. at the motion's end it wraps under
 * view's loop flag, and otherwise holds at the last frame. for a fixed or
 * animated shot, apply_view_camera returns with the matrix it pushed still on
 * the stack. neither caller pops it */
void apply_view_camera(Camera *out, Camera *fallback, ViewCamera *view,
                       Vec3 *position, Angles *rotation, Vec3 *target,
                       float *frame);

#endif
