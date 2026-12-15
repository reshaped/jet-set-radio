#include "task/queue.h"
#include "motion/angles.h"
#include "sound/listener.h"
#include "motion/math.h"
#include "sound/effects.h"

void update_effects(EffectsTask *task)
{
    int angle;
    Camera camera;

    task->previous_source = task->source;
    if (get_scripted_camera(&camera)) {
        task->source = LISTENER_CAMERA;
        if (task->previous_source == LISTENER_PLAYER) {
            task->change = LISTENER_TO_CAMERA;
        } else {
            task->change = LISTENER_UNCHANGED;
        }
    } else if (queue_paused) {
        task->source = LISTENER_NONE;
        task->change = LISTENER_UNCHANGED;
    } else if (find_task(TASK_PLAY)) {
        task->source = LISTENER_PLAYER;
        if (task->previous_source == LISTENER_CAMERA) {
            task->change = LISTENER_TO_PLAYER;
        } else {
            task->change = LISTENER_UNCHANGED;
        }
    } else {
        task->source = LISTENER_NONE;
        task->change = LISTENER_UNCHANGED;
        return;
    }

    camera = current_camera;
    task->previous = task->listener;
    task->listener.position.x = camera.position.x;
    task->listener.position.y = camera.position.y;
    task->listener.position.z = camera.position.z;
    task->listener.direction.x = camera.direction.x;
    task->listener.direction.y = camera.direction.y;
    task->listener.direction.z = camera.direction.z;

    task->listener.velocity.x =
        task->listener.position.x - task->previous.position.x;
    task->listener.velocity.y =
        task->listener.position.y - task->previous.position.y;
    task->listener.velocity.z =
        task->listener.position.z - task->previous.position.z;
    task->listener.speed =
        njSqrt(task->listener.velocity.x * task->listener.velocity.x +
               task->listener.velocity.y * task->listener.velocity.y +
               task->listener.velocity.z * task->listener.velocity.z);
    task->listener.horizontal =
        njSqrt(task->listener.direction.x * task->listener.direction.x +
               task->listener.direction.z * task->listener.direction.z);
    angle = game_angle(task->listener.direction.x, task->listener.direction.z);
    if ((task->listener.angle = angle) < 0) {
        task->listener.angle += ANGLE_FULL_TURN;
    }
}
