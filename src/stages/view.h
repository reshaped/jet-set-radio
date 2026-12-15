#ifndef JGR_STAGES_VIEW_H
#define JGR_STAGES_VIEW_H

#include "camera/view.h"

/* a view is a wedge in the XZ plane, and a range is a circle in it. the
 * angles and offsets set here take effect at the next update_stage_view. a
 * range's radius takes effect at once */
void set_view_a(int angle, float offset);
void set_view_b(int angle, float offset);
void set_stage_view(int angle, float offset);
void set_range_a(float radius, float offset);
void set_range_c(float radius, float offset);
void set_stage_range(float radius, float offset);
/* camera->direction must have a nonzero X or Z, since update_stage_view
 * divides by the length of its XZ part. stage_detail_scale becomes 6 while
 * queue_busy is set, and 1 otherwise */
void update_stage_view(Camera *camera);

/* each returns whether x, z lies inside its range's circle */
int in_range_a(float x, float z);
int in_range_c(float x, float z);
int stage_in_range(float x, float z);
/* each returns whether position lies inside its view's wedge. every
 * position does while the Y of stage_camera_direction is below -STEEP_DOWN
 * or above STEEP_UP */
#define STEEP_DOWN 0.4F
#define STEEP_UP 0.3F
int in_view_a(Vec3 *position);
int in_view_b(Vec3 *position);
int stage_in_view(Vec3 *position);
/* point's squared distance from stage_camera_position, in all three axes */
float camera_distance_squared(Vec3 *point);

/* the stage's reference is a position, with a velocity and a speed. every
 * district's update but the extra stage's sets them from the skater while
 * there is one. reset_stage_cells starts the reference at
 * stage_spawn_position */
void set_stage_reference(Vec3 *position);
void set_stage_velocity(Vec3 *velocity, float speed);
Vec3 *get_stage_reference(void);
Vec3 *get_stage_velocity(void);
float get_stage_speed(void);
/* position's squared distance from the reference, in all three axes */
float stage_reference_distance_sq(Vec3 *position);
/* the reach within which a prop registers its body or collision group, and
 * so takes hits: 30 units from the stage reference */
#define PROP_HIT_DISTANCE_SQ 900.0F
/* the reach within which a prop queues its draw: 50 units from the stage
 * reference. the flying, blinking and Bantam swing props, and Benten's knock
 * and breakable props, register their body within it too */
#define PROP_DRAW_DISTANCE_SQ 2500.0F

/* stage_camera_position and stage_camera_direction are the camera's at the
 * last update_stage_view. stage_previous_reference is the reference at the
 * last update_stage_quads */
extern Vec3 stage_camera_position, stage_camera_direction;
extern Vec3 stage_reference_point, stage_previous_reference;
extern Vec3 stage_reference_velocity;
extern float stage_reference_speed;

/* a view's wedge spans the camera's field of view plus its angle, in
 * 1/65536 turns. the wedge's apex is its origin. the origin lies offset
 * behind the camera's position along its direction. it lies three times as
 * far back while queue_busy is set. edge_a and edge_b are the camera's
 * direction turned half the span each way about Y */
extern int view_a_angle;
extern float view_a_offset;
extern Vec3 view_a_origin, view_a_edge_a, view_a_edge_b;

extern int view_b_angle;
extern float view_b_offset;
extern Vec3 view_b_origin, view_b_edge_a, view_b_edge_b;

extern int view_angle;
extern float view_offset;
extern Vec3 view_origin, view_edge_a, view_edge_b;

/* a range's center is its x and z, offset units ahead of the camera in the
 * XZ plane. its limit is its radius squared */
extern float range_a_limit, range_a_offset, range_a_x, range_a_z;
extern float stage_distance_limit, stage_range_offset, stage_range_x,
    stage_range_z;
extern float range_c_limit, range_c_offset, range_c_x, range_c_z;

#endif
