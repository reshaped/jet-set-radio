#include "timing.h"
#include "enemy/rates.h"
#include "runtime.h"
#include "motion/angles.h"
#include "motion/aim.h"
#include "motion/vector.h"
#include "enemy/pedestrians/npc_route.h"
#include "collision/contact.h"
#include "motion/mesh.h"

/* an NPC within CLOSE_RANGE decimetres of a skater ahead steps aside, and
 * dodges a skater that moves. one within it of an NPC in npc_slots can dodge
 * that NPC */
#define CLOSE_RANGE 12.0F
/* the least speed a dodge from a skater starts at */
#define MIN_DODGE_SPEED KMH(10)

/* turn the NPC toward its point, and aside from a skater close ahead. it
 * returns whether the point is within waypoint_distance in x and z */
int steer_npc_waypoint(Task *task)
{
    Vec3 delta, player, cross;
    float distance = npc_route_settings.waypoint_distance;
    unsigned index = NPC(task)->point;
    delta = *(Vec3 *)((char *)NPC(task)->placement->points +
                      (((int)index << 1) + index) * sizeof(float));
    njSubVector(&delta, &NPC(task)->position);
    aim_toward_vector(&NPC(task)->rotation, &delta, NPC_MAX_TURN);
    delta.y = 0;
    if (NPC(task)->distance < CLOSE_RANGE) {
        player.x = NPC(task)->player->position.x - NPC(task)->position.x;
        player.y = 0;
        player.z = NPC(task)->player->position.z - NPC(task)->position.z;
        if (vector_dot(&player, &delta) > 0) {
            vector_cross(&delta, &player, &cross);
            if (cross.y < 0) {
                NPC(task)->rotation.y += 0x1000;
            } else {
                NPC(task)->rotation.y -= 0x1000;
            }
        }
    }
    return delta.x * delta.x + delta.z * delta.z <= distance * distance;
}

void advance_npc_waypoint(Task *task)
{
    Vec3 dir;
    if (steer_npc_waypoint(task)) {
        ++NPC(task)->point;
        if (NPC(task)->point >= NPC(task)->placement->count) {
            NPC(task)->point = 0;
        }
    }
    angles_to_vector(&NPC(task)->rotation, &dir);
    NPC(task)->next.x += dir.x * NPC(task)->speed;
    NPC(task)->next.y += dir.y * NPC(task)->speed;
    NPC(task)->next.z += dir.z * NPC(task)->speed;
}

int try_npc_player_dodge(Task *task)
{
    RouteNpc *npc = NPC(task);
    Vec3 delta;
    float speed = npc->player->speed;
    if (speed == 0 && npc->player->vertical_speed == 0) {
        return 0;
    }
    if (npc->distance > CLOSE_RANGE) {
        delta = npc->position;
        njSubVector(&delta, &npc->player->position);
        njUnitVector(&delta);
        if (npc->distance > speed * 15.0F) {
            return 0;
        }
        if (vector_dot(&delta, &npc_player_direction) < 0.866F) {
            return 0;
        }
    }
    choose_npc_dodge(task, npc->player->angle);
    npc->speed = speed * 1.1F;
    if (npc->speed < MIN_DODGE_SPEED) {
        npc->speed = MIN_DODGE_SPEED;
    }
    return 1;
}

int try_npc_group_dodge(Task *task)
{
    RouteNpc *npc = NPC(task);
    Vec3 delta;
    unsigned i;
    for (i = 0; i < NPC_SLOTS; ++i) {
        RouteNpc *other = npc_slots[i];
        if (other) {
            delta = npc->position;
            njSubVector(&delta, &other->position);
            /* @bug the test reads this NPC's direction, not other's, and only
             * a dodge or a flight sets it. an NPC that has never dodged or
             * fled never dodges another */
            if (njUnitVector(&delta) < CLOSE_RANGE &&
                vector_dot(&npc->direction, &delta) > 0.966F) {
                choose_npc_dodge(task, other->rotation.y);
                npc->speed = npc_slots[i]->speed;
                return 1;
            }
        }
    }
    return 0;
}

void choose_npc_dodge(Task *task, int angle)
{
    if ((NPC(task)->placement->model & 0xff) == NPC_ALT_MODEL_A ||
        (NPC(task)->placement->model & 0xff) == NPC_ALT_MODEL_B) {
        NPC(task)->motion = NPC(task)->extra_motions[4];
    } else if (rand() / RAND_RANGE < 0.5F) {
        NPC(task)->rotation.y = angle - ANGLE_QUARTER_TURN;
        if ((NPC(task)->placement->model & 0xff) == 45) {
            NPC(task)->motion = NPC(task)->extra_motions[6];
        } else if ((NPC(task)->placement->model & 0xff) == 46) {
            NPC(task)->motion = NPC(task)->extra_motions[8];
        } else {
            NPC(task)->motion = NPC(task)->extra_motions[0];
        }
    } else {
        NPC(task)->rotation.y = angle + ANGLE_QUARTER_TURN;
        if ((NPC(task)->placement->model & 0xff) == 45) {
            NPC(task)->motion = NPC(task)->extra_motions[5];
        } else if ((NPC(task)->placement->model & 0xff) == 46) {
            NPC(task)->motion = NPC(task)->extra_motions[7];
        } else {
            NPC(task)->motion = NPC(task)->extra_motions[1];
        }
    }
    NPC(task)->yaw = angle;
}
void update_npc_repeat_sound(Task *task)
{
    unsigned interval;
    int sound;
    if (!NPC(task)->model_settings->repeat_sound &&
        !NPC(task)->motion_settings->repeat_sound) {
        return;
    }
    if (NPC(task)->state < NPC_WALK || NPC(task)->state >= NPC_START_REACTION) {
        return;
    }
    if (NPC(task)->depth > 0 && NPC(task)->depth < 100.0F) {
        if (NPC(task)->model_settings->repeat_sound > 0) {
            interval = NPC(task)->model_settings->repeat_interval;
            sound = NPC(task)->model_settings->repeat_sound;
        } else {
            interval = NPC(task)->motion_settings->repeat_interval;
            sound = NPC(task)->motion_settings->repeat_sound;
        }
        if (NPC(task)->timer++ < interval) {
            return;
        }
        NPC(task)->timer = 0;
        if (!NPC(task)->sound) {
            NPC(task)->sound =
                play_npc_sound(task, &NPC(task)->position, sound);
        }
    }
}

int npc_visibility(Task *task)
{
    Vec3 offset = npc_visibility_offset.center;
    if (!sphere_depth_visible(&offset, 8.0F, npc_far, &NPC(task)->depth)) {
        return NPC_VIEW_NONE;
    }
    if (NPC(task)->depth <= npc_fade) {
        return NPC_VIEW_CLOSE;
    }
    if (NPC(task)->depth < npc_near) {
        return NPC_VIEW_FULL;
    }
    return NPC_VIEW_FAR;
}

void loop_npc_motion(Motion *motion, unsigned *frame)
{
    if (++*frame >= motion->frames) {
        *frame = 0;
    }
}

int finish_npc_motion(Motion *motion, unsigned *frame)
{
#ifdef NONMATCHING
    /* the port holds a motion of no frames at 0. the original sets *frame to
     * frames - 1, which wraps */
    if (motion->frames == 0) {
        *frame = 0;
        return 1;
    }
#endif
    if (++*frame >= motion->frames) {
        *frame = motion->frames - 1;
        return 1;
    }
    return 0;
}
