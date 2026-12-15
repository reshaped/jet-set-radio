#include "player/contact_tags.h"
#include "motion/angles.h"
#include "player/player_reflection.h"
#include "collision/contact.h"
#include "motion/allocate.h"
#include "motion/mix.h"

void njMirror(void *matrix, Plane *plane);

/* the motion the skater's own poses are allocated from. the reflection's pose
 * takes the same shape, so copy_motion_frame can copy the skater's into it */
enum { INITIAL_POSE = 112 };

void init_player_reflection(Task *task)
{
    Player *player;
    if (task->parent && task->parent->id != TASK_PLAYER) {
        setup_task_work(task, WORK_REPEAT_REFERENCE, task->parent->id);
    }
    REFLECTION(task)->probe = create_segment(task->id);
    player = (Player *)task->parent;
    REFLECTION(task)->textures = player->textures;
    REFLECTION(task)->model = player->model;
    REFLECTION(task)->pose = allocate_motion(
        REFLECTION(task)->model, player_motion(player, INITIAL_POSE), 1);
    probe_reflection(REFLECTION(task), player);
}

void destroy_player_reflection(Task *task)
{
    free_segment(REFLECTION(task)->probe);
    syFree(REFLECTION(task)->pose);
}

/* hits holds what the probe of the tick before met. the collision checks run
 * after the tasks update. a first hit with a tag in hit_tag_7 is a surface to
 * mirror the pose in. hit_tag_7 holds 7 alone */
void update_player_reflection(Task *task)
{
    Player *player = (Player *)task->parent;
    Hit *hit;
    if (player->state == PLAYER_STATE_FINISH ||
        player->state == PLAYER_STATE_STAGE_CLEAR) {
        delete_task(task);
        return;
    }
    REFLECTION(task)->visible = 0;
    hit = REFLECTION(task)->hits;
    if (hit && has_contact_tag(hit->tag, hit_tag_7)) {
        SegmentHit *surface = hit->data;
        Vec3 position = surface->point;
        Plane plane;
        position.y = surface->point.y - (player->position.y - surface->point.y);

        njPushMatrixEx();
        njTranslateEx(&position);
        plane.point.x = 0;
        plane.point.y = 0;
        plane.point.z = 0;
        plane.normal.x = surface->plane.normal.x;
        plane.normal.y = surface->plane.normal.y;
        plane.normal.z = surface->plane.normal.z;
        njMirror(0, &plane);
        rotate_y(player->body_angles.y + ANGLE_HALF_TURN);
        rotate_x(-player->body_angles.x);
        rotate_z(-player->body_angles.z);
        task->flags |= TASK_MATRIX;
        njGetMatrix(MATRIX_ARG(task->matrix));
        njPopMatrixEx();

        copy_motion_frame(REFLECTION(task)->model, REFLECTION(task)->pose, 0,
                          player->current_pose, 0);
        REFLECTION(task)->visible = 1;
        create_command(task, draw_reflection_command, init_reflection_command,
                       free_reflection_command, sizeof(ReflectionCommand));
    }
    probe_reflection(REFLECTION(task), player);
}

void draw_player_reflection(Task *task)
{
    if (origin_visible(EFFECT_CULL_RADIUS, EFFECT_DRAW_DISTANCE) &&
        REFLECTION(task)->visible) {
        njControl3D(NJD_CONTROL_3D_MIRROR_MODEL);
        njSetTexture(REFLECTION(task)->textures);
        draw_motion(REFLECTION(task)->model, REFLECTION(task)->pose, 0,
                    MESH_SIMPLE);
    }
}
