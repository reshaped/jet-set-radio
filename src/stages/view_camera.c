#include "motion/math.h"
#include "stages/view.h"
#include "stages/group.h"
#include "draw/matrix.h"
#include "stages/draw.h"
#include "motion/vector.h"

/* while queue_busy is set, stage_detail_scale takes BUSY_DETAIL_SCALE. each
 * view's origin then lies BUSY_ORIGIN_SCALE times as far behind the camera */
#define BUSY_DETAIL_SCALE 6.0F
#define BUSY_ORIGIN_SCALE 3.0F

#define VIEW_ORIGIN(view)                                                      \
    do {                                                                       \
        distance = view##_offset * scale;                                      \
        view##_origin.x = x - direction.x * distance;                          \
        view##_origin.y = y - direction.y * distance;                          \
        view##_origin.z = z - direction.z * distance;                          \
    } while (0)

/* each njRotateY adds to the turn before it. so edge_b turns angle / 2 -
 * angle in all, half the span the other way */
#define VIEW_EDGES(view)                                                       \
    do {                                                                       \
        angle = camera->angle + view##_angle;                                  \
        njPushMatrix(0);                                                       \
        njUnitMatrix(0);                                                       \
        njRotateY(0, angle / 2);                                               \
        njCalcPoint(0, &direction, &view##_edge_a);                            \
        njRotateY(0, -angle);                                                  \
        njCalcPoint(0, &direction, &view##_edge_b);                            \
        njPopMatrix(1);                                                        \
    } while (0)

void update_stage_view(Camera *camera)
{
    float x, y, z;
    Vec3 direction;
    float scale, distance;
    int angle;

    x = camera->position.x;
    y = camera->position.y;
    z = camera->position.z;
    direction.x = camera->direction.x;
    direction.y = camera->direction.y;
    direction.z = camera->direction.z;

    stage_detail_scale = queue_busy ? BUSY_DETAIL_SCALE : 1.0F;
    scale = queue_busy ? BUSY_ORIGIN_SCALE : 1.0F;
    VIEW_ORIGIN(view_a);
    VIEW_ORIGIN(view_b);
    VIEW_ORIGIN(view);
    VIEW_EDGES(view_a);
    VIEW_EDGES(view_b);
    VIEW_EDGES(view);

    stage_camera_position.x = x;
    stage_camera_position.y = y;
    stage_camera_position.z = z;
    stage_camera_direction.x = direction.x;
    stage_camera_direction.y = direction.y;
    stage_camera_direction.z = direction.z;

    distance = njSqrt(direction.x * direction.x + direction.z * direction.z);
    direction.x /= distance;
    direction.z /= distance;
    range_a_x = direction.x * range_a_offset + x;
    range_a_z = direction.z * range_a_offset + z;
    stage_range_x = direction.x * stage_range_offset + x;
    stage_range_z = direction.z * stage_range_offset + z;
    range_c_x = direction.x * range_c_offset + x;
    range_c_z = direction.z * range_c_offset + z;
}
