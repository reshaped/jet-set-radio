#include <assert.h>
#include <math.h>
#include "camera/camera.h"
#include "event/demo_sequence.h"
#include "motion/camera.h"

static float drawn;
static Camera *static_view;

float njUnitVector(Vec3 *v)
{
    float length = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    if (length) {
        v->x /= length;
        v->y /= length;
        v->z /= length;
    }
    return length;
}

void njCameraMotion(Camera *camera, DemoMotion *motion, float frame)
{
    assert(camera && motion);
    drawn = frame;
}

float njFraction(float frame)
{
    return frame - floorf(frame);
}

void njSetCamera(Camera *camera)
{
    static_view = camera;
}

int main(void)
{
    Camera camera = {0};
    VectorKey positions[4] = {0};
    VectorKey targets[4] = {0};
    CameraAngleKey angles[4] = {0};
    CameraKeys keys = {positions, targets, 0, angles, 4, 4, 0, 4};
    DemoMotion motion = {
        &keys, 4, CAM_CHANNEL_POSITION | CAM_CHANNEL_TARGET | CAM_CHANNEL_ANGLE,
        0};
    DemoCamera demo = {&camera, &motion, 0};

    positions[1].value.x = 10;
    targets[1].value.y = 10;
    angles[1].value = 0x1555;
    draw_demo_camera(&demo, 0.5F);
    assert(drawn == 0.5F);
    positions[1].value.x = 11;
    draw_demo_camera(&demo, 0.49F);
#if defined(JGR_EU) || defined(JGR_JP)
    assert(drawn == 0);
    draw_demo_camera(&demo, 0.5F);
    assert(drawn == 1);
    positions[1].value.x = 10;
    targets[1].value.y = 11;
    draw_demo_camera(&demo, 0.75F);
    assert(drawn == 1);
    targets[1].value.y = 10;
    angles[1].value = 0x1556;
    draw_demo_camera(&demo, 0.25F);
    assert(drawn == 0);

    CameraTask task = {0};
    task.base_camera = &camera;
    task.motion = &motion;
    assert(!can_interpolate_camera(&task, 0.25F));
    angles[1].value = 0x1555;
    positions[1].value.x = 30;
    targets[1].value.y = 30;
    assert(can_interpolate_camera(&task, 0.25F));
    positions[1].value.x = 31;
    assert(!can_interpolate_camera(&task, 0.25F));
    positions[1].value.x = 30;
    targets[1].value.y = 31;
    assert(!can_interpolate_camera(&task, 0.25F));
#ifdef NONMATCHING
    /* key 3 lies 31 from key 2. a step over 30 is a cut, which the camera
     * jumps rather than interpolates. so can_interpolate_camera refuses frame
     * 2.5. the port allows frame 3, the motion's last, and reads no key past
     * it */
    positions[3].value.x = 31;
    assert(!can_interpolate_camera(&task, 2.5F));
    assert(can_interpolate_camera(&task, 3.0F));
    demo.motion = 0;
    draw_demo_camera(&demo, 0);
    assert(static_view == &camera);
    demo.motion = &motion;
#endif
#else
    assert(drawn == 0.49F);
#endif
#ifdef JGR_PAL50
    assert(demo_camera_done(2.9F, &demo));
#else
    assert(!demo_camera_done(2.9F, &demo));
#endif
    assert(demo_camera_done(3.0F, &demo));
    return 0;
}
