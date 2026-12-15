#ifndef JGR_CAMERA_H
#define JGR_CAMERA_H

#include "stages/stage_time.h"
#include "task/task.h"
#include "motion/motion.h"

/* the scripted camera's task ID. draw_frame calls this task's draw callback
 * while queue_busy is set, and TASK_CAMERA's otherwise */
enum { CAMERA_TASK = TASK_BUSY_CAMERA };

typedef KeyMotion CameraMotion;

/* a new camera leaves CAM_INIT for CAM_HOLD at its first update. CAM_HOLD
 * samples no clip. CAM_PLAY_ONCE returns to CAM_HOLD when its frame reaches
 * the clip's last. CAM_PLAY_PING_PONG turns around at the first and last
 * frames */
enum CameraState { CAM_INIT, CAM_HOLD, CAM_PLAY_ONCE, CAM_PLAY_PING_PONG };

typedef struct {
    int valid;
    Vec3 point;
} CameraPoint;

/* update_effect_setting looks camera_position up in the effect volumes.
 * update_camera_cell looks camera_target up in the stage's camera cells.
 * valid marks a point set since its last reset */
extern CameraPoint camera_position, camera_target;

/* bits of CameraRequest.flags. each marks the members its setter has filled */
enum {
    CAM_PLAY = 1,
    CAM_POSITION = 2,
    CAM_DIRECTION = 4,
    CAM_REPLACE = 8,
    CAM_OFFSET = 16,
    CAM_ROTATE = 32,
    CAM_PING_PONG = 64
};

/* the setters' requests since the camera's last update, which
 * apply_camera_request applies */
typedef struct {
    unsigned flags;
    Camera *base_camera;
    CameraMotion *motion;
    float frame;
    Camera camera;
    Vec3 offset;
    Angles rotation;
    int reverse;
} CameraRequest;

/* the scripted camera. camera is its pose. every update turns that pose by
 * rotation about the world origin, then moves the eye by offset */
typedef struct {
    Task task;
    int state, unused;
    /* each sample of the clip copies this pose, then replaces the members
     * the clip has a channel for */
    Camera *base_camera;
    CameraMotion *motion;
    /* the frame of motion to sample. each tick moves it by MOTION_STEP */
    float frame;
    Camera camera;
    Vec3 offset;
    Angles rotation;
    CameraRequest request;
    int reverse; /* nonzero while a ping-pong plays backward */
} CameraTask;

/* each creates the scripted camera unless one exists, so the first call
 * chooses its parent. ensure_camera makes it a child of the camera parent, or
 * of the root when there is none */
void ensure_camera(void);
void create_camera(Task *parent);

/* each setter files a request for the scripted camera's next update, which
 * apply_camera_request applies. without a scripted camera it does nothing.
 * request_camera_rotation takes degrees */
void request_camera_position(float x, float y, float z);
void request_camera_direction(float x, float y, float z);
void request_camera_settings(Camera *camera);
void request_camera_offset(float x, float y, float z);
void request_camera_rotation(float x, float y, float z);
/* ask the camera parent to give the player view this camera's pose when the
 * cleanup script ends. a camera parent must exist: the original dereferences
 * a missing one, and the port does nothing */
void request_camera_to_player_view(void);

/* each plays motion from frame zero: request_camera_motion once, and
 * request_camera_ping_pong forward and back without end. camera supplies each
 * member that motion has no channel for. camera and motion must outlive the
 * playback. a ping-pong samples frame motion->frames - 1, which reads key
 * motion->frames. a channel needs motion->frames + 1 keys, or the original
 * reads past its last */
void request_camera_motion(Camera *camera, CameraMotion *motion);
void request_camera_ping_pong(Camera *camera, CameraMotion *motion);
/* apply the members of task->request that its flags mark, then clear
 * flags. the order is fixed, whatever order the setters ran in. position,
 * direction and settings come first, and each sets CAM_HOLD. a
 * request_camera_motion clip follows, then a ping-pong, and each sets its own
 * state. the last of these that flags marks thus decides the state. offset
 * and rotation set none */
void apply_camera_request(CameraTask *task);

#if defined(JGR_EU) || defined(JGR_JP)
/* 0 where the clip cuts between the key at floor(frame) and the next, and 1
 * where it can interpolate between them. a cut moves the eye or target over
 * 30 units, or the field of view over 30 degrees. update_camera then samples
 * the earlier key alone */
int can_interpolate_camera(CameraTask *task, float frame);
#endif

void init_camera_cells(void);
/* clear camera_target.valid. draw_frame calls it before the camera's draw
 * callback, which may set the target, and calls update_camera_cell after */
void reset_camera_target(void);
/* look camera_target up in the stage's camera map. a cell contains a point
 * inside its bounds and one include volume, and outside every exclude volume.
 * the first cell that contains the target sets camera_area and camera_cell.
 * with no valid target, no map or no such cell, both keep their values */
void update_camera_cell(void);
void set_camera_position(Vec3 *point);
void set_camera_target(Vec3 *point);
/* transform light_source by the current matrix into a unit vector, so set
 * the camera first. that vector becomes the shadows' light vector, and what
 * get_light_direction returns */
void update_light_direction(void);
void get_light_direction(Vec3 *out);
/* both read the stage's tables at the camera's cell. select_camera_cell_light
 * selects that cell's light. apply_camera_lighting selects its colors, then
 * gives the chunk renderer the light's direction, intensity and colors */
void select_camera_cell_light(void);
void apply_camera_lighting(void);

/* the scripted camera's task callbacks. update_camera applies the request and
 * leaves the tick's pose in task->camera. draw_camera makes that pose
 * current_camera. while camera_target_enabled is set, it also sets
 * camera_target one direction vector ahead of the eye. while request_end_busy
 * is set, camera_target takes the position of the player view, if any,
 * instead */
void update_camera(CameraTask *task);
void draw_camera(CameraTask *task);
void init_camera(CameraTask *task);
void destroy_camera(Task *task);

#endif
