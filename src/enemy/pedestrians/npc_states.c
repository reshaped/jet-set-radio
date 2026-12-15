#include "timing.h"
#include "enemy/rates.h"
#include "enemy/pedestrians/npc_routes.h"
#include "runtime.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/enemy_view.h"
#include "motion/math.h"
#include "ninja_memory.h"
#include "enemy/pedestrians/npc_route.h"
#include "collision/contact.h"

/* the ticks a dodge slides, one frame of its motion each */
#define NPC_DODGE_TICKS 16

void npc_init_state(Task *task)
{
    NPC(task)->position = NPC(task)->next = NPC(task)->placement->points[0];
    njMemCopy(&NPC(task)->rotation, &NPC(task)->placement->rotation,
              sizeof(Angles));
    NPC(task)->speed = NPC(task)->motion_settings->speed;
    NPC(task)->flags = NPC_HIDDEN;
    NPC(task)->state = NPC_WAIT_SPAWN;
    NPC(task)->point = 1;
    NPC(task)->motion = NPC(task)->motions[NPC(task)->placement->motion];
#ifdef NONMATCHING
    /* the original's rand returns 15 bits, and the port masks its own to match.
     * the port also starts a motion of no frames at frame 0. the original
     * converts a negative float to unsigned there */
    NPC(task)->frame = NPC(task)->motion->frames > 0
                           ? (unsigned)((NPC(task)->motion->frames + (-1.0F)) *
                                        ((rand() & 0x7fff) / RAND_RANGE))
                           : 0;
#else
    NPC(task)->frame =
        (NPC(task)->motion->frames + (-1.0F)) * (rand() / RAND_RANGE);
#endif
    NPC(task)->timer = 0;
    NPC(task)->hits = 0;
}

void npc_wait_spawn(Task *task)
{
    RouteNpc *npc = NPC(task);
    if (npc->flags & NPC_CULLED) {
        npc->flags &= ~NPC_HIDDEN;
        if (npc->placement->count == 1) {
            npc->state = NPC_IDLE_LOOP;
            npc->speed = 0;
        } else {
            npc->state = NPC_WALK;
        }
    }
}

void npc_walk_route(Task *task)
{
    if (!(NPC(task)->flags & NPC_CULLED)) {
        NPC(task)->position = NPC(task)->next;
        advance_npc_waypoint(task);
        loop_npc_motion(NPC(task)->motion, &NPC(task)->frame);
    }
}

void npc_idle_loop(Task *task)
{
    RouteNpc *npc = NPC(task);
    loop_npc_motion(npc->motion, &npc->frame);
}

void npc_idle_once(Task *task)
{
    RouteNpc *npc = NPC(task);
    finish_npc_motion(npc->motion, &npc->frame);
}

void npc_start_dodge(Task *task)
{
    RouteNpc *npc = NPC(task);
    unsigned i;
#ifdef NONMATCHING
    npc->slot = NPC_SLOTS; /* NPC_SLOTS means no slot */
#endif
    for (i = 0; i < NPC_SLOTS; ++i) {
        if (!npc_slots[i]) {
            npc_slots[i] = npc;
            npc->slot = i;
            break;
        }
    }
    npc->frame = 0;
    npc->state = NPC_REACT;
    if (!npc->sound) {
        npc->sound = play_npc_sound(task, &npc->position,
                                    npc->model_settings->action_sound);
    }
    probe_npc_ground(task);
}

/* @bug the original frees npc_slots[slot] without checking that this NPC holds
 * it. a dodge that found every slot taken leaves slot as it was. a culled NPC
 * in NPC_RISE or NPC_FALLEN frees again the slot its dodge freed. either can
 * free another NPC's slot. the port frees only a slot the NPC holds */
#ifdef NONMATCHING
static inline void release_npc_slot(RouteNpc *npc)
{
    if (npc->slot < NPC_SLOTS && npc_slots[npc->slot] == npc) {
        npc_slots[npc->slot] = 0;
    }
    npc->slot = NPC_SLOTS;
}
#endif

void npc_dodge_slide(Task *task)
{
    RouteNpc *npc = NPC(task);
    if (npc->flags & NPC_CULLED) {
        npc->state = NPC_INIT;
#ifdef NONMATCHING
        release_npc_slot(npc);
#else
        npc_slots[npc->slot] = 0;
#endif
        return;
    }
    angles_to_vector(&npc->rotation, &npc->direction);
    npc->next.x += npc->direction.x * npc->speed;
    npc->next.y += npc->vertical_speed;
    npc->next.z += npc->direction.z * npc->speed;
    if (++npc->frame >= NPC_DODGE_TICKS) {
#ifdef NONMATCHING
        release_npc_slot(npc);
#else
        npc_slots[npc->slot] = 0;
#endif
        npc->speed = 0;
        npc->rotation.y = npc->yaw;
        if ((npc->placement->model & 0xff) == 45) {
            npc->motion = npc->motions[23];
            npc->frame = 0;
            npc->state = NPC_FALLEN;
        } else if ((npc->placement->model & 0xff) == 46) {
            npc->motion = npc->motions[24];
            npc->frame = 0;
            npc->state = NPC_FALLEN;
        } else if (npc->placement->play_recovery) {
            npc->motion = npc->extra_motions[2];
            npc->frame = 0;
            npc->state = NPC_RISE;
        } else {
            npc->motion = npc->extra_motions[3];
            npc->frame = 0;
            npc->state = NPC_FALLEN;
        }
    }
    probe_npc_ground(task);
}

void npc_recover_rise(Task *task)
{
    if (NPC(task)->flags & NPC_CULLED) {
        NPC(task)->state = NPC_INIT;
#ifdef NONMATCHING
        release_npc_slot(NPC(task));
#else
        npc_slots[NPC(task)->slot] = 0;
#endif
        return;
    }
    if (NPC(task)->placement->play_recovery &&
        finish_npc_motion(NPC(task)->motion, &NPC(task)->frame)) {
        NPC(task)->motion = NPC(task)->extra_motions[3];
        NPC(task)->frame = 0;
        NPC(task)->state = NPC_FALLEN;
    }
}

void npc_fallen_loop(Task *task)
{
    RouteNpc *npc = NPC(task);
    if (npc->flags & NPC_CULLED) {
        npc->state = NPC_INIT;
#ifdef NONMATCHING
        release_npc_slot(npc);
#else
        npc_slots[npc->slot] = 0;
#endif
        return;
    }
    loop_npc_motion(npc->motion, &npc->frame);
}

void npc_start_flee(Task *task)
{
    NPC(task)->frame = 0;
    NPC(task)->state = NPC_REACT;
    if (!NPC(task)->sound) {
        NPC(task)->sound =
            play_npc_sound(task, &NPC(task)->position,
                           NPC(task)->model_settings->action_sound);
    }
    NPC(task)->speed = KMH(20);
    angles_to_vector(&NPC(task)->rotation, &NPC(task)->direction);
}

void npc_flee_fly(Task *task)
{
    RouteNpc *npc = NPC(task);
    if (npc->flags & NPC_CULLED) {
        npc->state = NPC_INIT;
        return;
    }
    npc->vertical_speed += KMH(5);
    if (npc->vertical_speed >= KMH(20)) {
        npc->vertical_speed = KMH(20);
    }
    npc->position.x += npc->direction.x * npc->speed;
    npc->position.y += npc->vertical_speed;
    /* @bug z steps by direction.x, not direction.z. every flight keeps to the
     * diagonal of x and z, whichever way the NPC faces */
    npc->position.z += npc->direction.x * npc->speed;
    loop_npc_motion(npc->motion, &npc->frame);
}

void move_route_npc(Task *task)
{
    Vec3 dir;
    Hit *hit;
    SegmentHit *contact;
    if (NPC(task)->speed == 0 && NPC(task)->vertical_speed == 0) {
        return;
    }
    if (NPC(task)->flags & NPC_CULLED) {
        return;
    }
    hit = NPC(task)->hits;
    if (hit) {
        contact = hit->data;
        NPC(task)->hits = 0;
        NPC(task)->next.x = contact->point.x;
        NPC(task)->next.z = contact->point.z;
        if (enemy_ignores_hit_tag(hit->tag)) {
            float nx, nz;
            int angle, wall;
            angles_to_vector(&NPC(task)->rotation, &dir);
            dir.y = 0;
            nx = contact->plane.normal.x;
            nz = contact->plane.normal.z;
            NPC(task)->next.x = contact->point.x + nx * 3.0F;
            NPC(task)->next.y = contact->point.y;
            NPC(task)->next.z = contact->point.z + nz * 3.0F;
            angle = dir.z == 0 ? 0 : game_angle(dir.x, dir.z);
            wall = nz == 0 ? 0 : game_angle(nx, nz);
            if (signed_angle_difference(wall, angle) >= 0) {
                wall += ANGLE_QUARTER_TURN;
            } else {
                wall -= ANGLE_QUARTER_TURN;
            }
            NPC(task)->rotation.y = wall;
            while (hit) {
                if (!enemy_ignores_hit_tag(hit->tag)) {
                    break;
                }
                hit = hit->next;
            }
        }
    }
    if (hit) {
        NPC(task)->next.y = ((SegmentHit *)hit->data)->point.y;
        dir.x = NPC(task)->next.x - NPC(task)->position.x;
        dir.y = 0;
        dir.z = NPC(task)->next.z - NPC(task)->position.z;
        aim_toward_vector(&NPC(task)->rotation, &dir, NPC_MAX_TURN);
        NPC(task)->vertical_speed = NPC(task)->next.y - NPC(task)->position.y;
    } else {
        if (NPC(task)->vertical_speed > 0) {
            NPC(task)->vertical_speed = 0;
        }
        NPC(task)->vertical_speed -= 0.25F;
        if (NPC(task)->vertical_speed < -2.5F) {
            NPC(task)->vertical_speed = -2.5F;
        }
    }
    NPC(task)->rotation.x = 0;
    NPC(task)->position = NPC(task)->next;
}
