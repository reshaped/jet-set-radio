#include "motion/shadow.h"
#include <assert.h>
#include "camera/camera.h"
#include "motion/camera.h"
#include "motion/angles.h"

void request_camera_rotation(float x, float y, float z);
void request_camera_offset(float x, float y, float z);

int camera_target_enabled, camera_area, camera_cell;
unsigned stage_area_cells[CAMERA_AREA_MAX] = {3, 6, 2, 8, 5, 4};
CameraPoint camera_position;
static CameraTask task;
static int phase, yaw, cell = -1;

Task *find_task(int id)
{
    assert(id == CAMERA_TASK);
    return &task.task;
}

int njPushMatrix(float (*matrix)[16])
{
    assert(!matrix && phase == 0);
    phase = 1;
    return 1;
}

void njUnitMatrix(float matrix[4][4])
{
    assert(!matrix && phase == 1);
    phase = 2;
}

void njRotateEx(Angles *angles, int order)
{
    assert(phase == 2 && !order && !angles->x && !angles->z);
    yaw = angles->y;
    phase = 3;
}

void njCalcVector(void *matrix, Vec3 *input, Vec3 *output)
{
    assert(!matrix && (phase == 3 || phase == 4));
    assert(yaw == 0 || yaw == ANGLE_QUARTER_TURN);
    if (yaw) {
        *output = (Vec3){input->z, input->y, -input->x};
    } else {
        *output = *input;
    }
    ++phase;
}

int njPopMatrix(unsigned count)
{
    assert(count == 1 && phase == 5);
    phase = 0;
    return 1;
}

float njUnitVector(Vec3 *vector)
{
    (void)vector;
    assert(0 && "the motion has no target channel");
    return 0;
}

void set_stage_cell(int global_cell)
{
    assert(camera_target_enabled && !phase);
    cell = global_cell;
}

int main(void)
{
    Camera action = {0};
    VectorKey keys[] = {
        {0, {2, 3, 4}},
        {1, {4, 5, 6}},
        {2, {6, 7, 8}},
        {3, {8, 9, 10}},
        /* sampling frame 3, the motion's last, reads keys 3 and 4 */
        {4, {8, 9, 10}}};
    CameraKeys tracks = {.positions = keys, .position_count = 5};
    CameraMotion motion = {&tracks, 4, CHANNEL_POSITION, 0};
    int expected;

    update_camera(&task);
    assert(task.state == CAM_HOLD && cell == -1 && !phase);
    assert(shadow_projection_scale.x == 300 &&
           shadow_projection_scale.y == 100 &&
           shadow_projection_scale.z == 300);

    action.direction = (Vec3){0, 0, 1};
    request_camera_motion(&action, &motion);
    request_camera_rotation(0, 90, 0);
    request_camera_offset(10, 20, 30);
    update_camera(&task);
    assert(!task.request.flags && task.state == CAM_PLAY_ONCE &&
           task.frame == 1);
    assert(camera_position.valid && camera_position.point.x == 14);
    assert(camera_position.point.y == 23 && camera_position.point.z == 28);
    assert(task.camera.direction.x == 1 && !task.camera.direction.y &&
           !task.camera.direction.z);
    update_camera(&task);
    assert(task.frame == 2 && camera_position.point.x == 16);
    update_camera(&task);
    assert(task.state == CAM_HOLD && !task.frame &&
           camera_position.point.x == 18);

    request_camera_rotation(0, 0, 0);
    request_camera_offset(0, 0, 0);
    request_camera_ping_pong(&action, &motion);
    camera_target_enabled = 1;
    camera_cell = 1;
    expected = camera_cell;
    for (camera_area = 1; camera_area <= 6; ++camera_area) {
        update_camera(&task);
        assert(task.state == CAM_PLAY_PING_PONG && cell == expected);
        expected += stage_area_cells[camera_area - 1];
        if (camera_area == 3) {
            assert(task.reverse && task.frame == 3);
        }
        if (camera_area == 4) {
            assert(task.reverse && task.frame == 2 &&
                   camera_position.point.x == 8);
        }
    }
    assert(!task.reverse && !task.frame && !phase);
    return 0;
}
