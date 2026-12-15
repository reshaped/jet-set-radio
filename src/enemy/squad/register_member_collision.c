#include "collision/motion_call.h"
#include "collision/segment_call.h"
#include "enemy/squad/enemy_member.h"
#include "collision/body_model.h"
#include "task/draw.h"

#ifdef __MWERKS__
typedef struct {
    unsigned x, y, z;
} PointWords;
#endif

static inline void copy_probe_point(Vec3 *dst, const Vec3 *src)
{
#ifdef __MWERKS__
    const PointWords *in = (const PointWords *)src;
    PointWords *out = (PointWords *)dst;
    register unsigned x = in->x;
    unsigned y, z;
    /* clang-format off */
    asm {
        .set noreorder
        MOV x, R0
        MOV R0, x
        .set reorder
    }
    /* clang-format on */
    y = in->y;
    out->x = x;
    out->y = y;
    z = in->z;
    out->z = z;
#else
    *dst = *src;
#endif
}

/* CodeWarrior's arms push register_segment's mask and task ID themselves,
 * for the original's bytes. they pass it the other four arguments in
 * registers. CodeWarrior doesn't see the pushes move R15. until the pop, R15
 * plus each local's offset lands 8 bytes below the local */
#ifdef __MWERKS__
static inline void member_contact(register EnemyMember *member,
                                  register unsigned field)
{
    register EnemyMember *owner;
    register char *sp;
    register unsigned offset;
    Vec3 *end;
    Segment *probe;

    /* clang-format off */
    asm {
        .set noreorder
        MOV field, R0
        MOV R0, offset
        MOV R14, R7
        MOV R7, owner
        MOV R15, R6
        MOV R6, sp
        .set reorder
    }
    /* clang-format on */
    probe = *(Segment **)((char *)member + offset);
    end = (Vec3 *)(sp + 2 * sizeof(int) + 4 * sizeof(Vec3));
    segment_call()(probe, LOCAL_POINT(start, 5), end, &owner->hits);
    pop_argument_pair();
}

/* member, read from R14, where register_member_collision keeps it */
static inline EnemyMember *probe_owner(void)
{
    register EnemyMember *owner;
    /* clang-format off */
    asm {
        .set noreorder
        MOV R14, R7
        MOV R7, owner
    }
    /* clang-format on */
    return owner;
}

/* frame is last's address as CodeWarrior computes it after the pushes, 8
 * bytes below last. endpoint adds those 8 bytes and four vectors to frame,
 * which reaches end */
/* clang-format off */
#define REGISTER_SIDE_PROBE(index, frame, restore) \
    do { \
        push_int_argument(99); \
        push_int_argument(task->id); \
        { \
            register unsigned field = MEMBER_OFFSET(EnemyMember, probe[index]); \
            register EnemyMember *owner; \
            register char *sp; \
            Vec3 *endpoint; \
            Segment *probe; \
            owner = probe_owner(); \
            sp = (char *)(frame); \
            asm { .set reorder } \
            probe = *(Segment **)((char *)member + field); \
            endpoint = (Vec3 *)(sp + 2 * sizeof(int) + 4 * sizeof(Vec3)); \
            segment_call()(probe, LOCAL_POINT(start, 5), endpoint, &owner->probe_hits[index]); \
        } \
        restore(); \
    } while (0)
/* clang-format on */
#else
#define REGISTER_SIDE_PROBE(index, frame, restore)                             \
    register_segment(member->probe[index], &start, &end,                       \
                     &member->probe_hits[index], task->id, 99)
#endif

void register_member_collision(Task *task)
{
    EnemyMember *member = MEMBER(task);
    /* CodeWarrior lays these out from R15 up in reverse order. LOCAL_POINT's
     * slot 0 is last, and slot 5 is start */
    Vec3 start, end, first, second, third, last;
    unsigned flags = member->point.flags;
    int state;
    float distance;
    CollisionGroup *collision;
    CollisionBody *extra;

    if (flags & (MEMBER_GRABBING | ENEMY_HIDDEN)) {
        member->hits = 0;
        member->body_hits = 0;
        return;
    }

    if (flags & (MEMBER_RECOVERING | MEMBER_ATTACHED)) {
        collision = member->collision;
        if (collision) {
            REGISTER_MOTION(collision_call, collision, member->motion, 0.0F,
                            &member->collision_hits, task->id);
        }
        member->body_hits = 0;
        refresh_body_position(member->body);
        refresh_body_position(member->alternate);
        extra = member->extra;
        if (extra) {
            refresh_body_position(extra);
        }
    } else if ((distance = member->point.distance) < 50) {
        /* @bug no state equals both, so this test is always true. a member
         * in either hit state registers its body too. the else arm never
         * runs */
        state = member->state;
        if (state != MEMBER_HIT_FORWARD || state != MEMBER_HIT_REVERSE) {
            if (flags & ENEMY_ATTACK_REQUEST) {
                REGISTER_MOTION(body_call, member->alternate, member->motion,
                                0.0F, &member->body_hits, task->id);
                member->probe_speed[0] = member->probe_speed[1] =
                    member->probe_speed[2] = 0;
                refresh_body_position(member->body);
            } else {
                REGISTER_MOTION(body_call, member->body, member->motion, 0.0F,
                                &member->body_hits, task->id);
                refresh_body_position(member->alternate);
            }
            extra = member->extra;
            if (extra) {
                if (member->point.flags & MEMBER_CLOSE_TO_PLAYER) {
                    motion_points(member->model, member->motion, 0.0F,
                                  &enemy_joint_targets);
                    njPushMatrixEx();
                    njUnitMatrix(0);
                    njTranslateEx(enemy_joint_targets->dst);
                    register_body_motion(member->extra, 0, 0.0F, 0, task->id,
                                         0);
                    njPopMatrixEx();
                } else {
                    refresh_body_position(extra);
                }
            }
        } else {
            member->body_hits = 0;
        }
    } else if (distance < 70) {
        refresh_body_position(member->body);
        refresh_body_position(member->alternate);
        member->body_hits = 0;
    } else {
        member->body_hits = 0;
    }

    flags = member->point.flags;
    if (flags & MEMBER_ATTACHED) {
        {
            first = member->point.position;
            end = first;
            start = first;
            start.y += 2;
            end.y -= 1;
#ifdef __MWERKS__
            push_int_argument(99);
            push_int_argument(task->id);
            member_contact(member, MEMBER_OFFSET(EnemyMember, segment));
#else
            register_segment(member->segment, &start, &end, &member->hits,
                             task->id, 99);
#endif
        }
        {
            copy_probe_point(&second, &member->probe_position[0]);
            end = second;
            start = second;
            start.y += 2;
            end.y -= 1;
            REGISTER_SIDE_PROBE(0, &last, pop_argument_pair);
        }
        {
            register Vec3 *sample = &third;
            third = member->probe_position[1];
#ifdef __MWERKS__
            /* clang-format off */
            asm {
                .set noreorder
                MOV sample, R2
                MOV R2, sample
                .set reorder
            }
/* clang-format on */
#endif
            end = *sample;
            start = *sample;
            start.y += 2;
            end.y -= 1;
            REGISTER_LOCAL_SEGMENT(member->probe[1], LOCAL_POINT(start, 5),
                                   LOCAL_POINT(end, 4), &member->probe_hits[1],
                                   task->id, 99);
        }
        {
#ifdef __MWERKS__
            register PointWords *input, *output;
            register Vec3 *end_frame, *start_frame;
            register unsigned x, y;

            /* end_frame and start_frame both address last, as LOCAL_POINT's
             * slot 0 does. so end_frame[4] is end, and start_frame[5] is
             * start */
            /* clang-format off */
            asm { .set noreorder }
            /* clang-format on */
            end_frame = &first - 3;
            input = (PointWords *)&member->probe_position[2];
            /* clang-format off */
            asm {
                MOV input, R4
                MOV.L @R4, R0
                MOV R0, x
            }
            /* clang-format on */
            output = (PointWords *)&last;
            /* clang-format off */
            asm { .set reorder }
            /* clang-format on */
            y = input->y;
            /* clang-format off */
            asm { MOV R15, start_frame }
            /* clang-format on */
            output->x = x;
            output->y = y;
            output->z = input->z;
            end_frame[4] = last;
            start_frame[5] = last;
#else
            last = member->probe_position[2];
            end = last;
            start = last;
#endif
            start.y += 2;
            end.y -= 1;
            REGISTER_SIDE_PROBE(2, &third - 1, pop_segment_arguments);
        }
    } else if ((flags & ENEMY_AIRBORNE) || member->point.speed != 0 ||
               member->vertical_speed != 0) {
        start = member->point.position;
        end = member->next_position;
        start.y += 3;
        if (!(member->point.flags & ENEMY_ATTACK_REQUEST)) {
            end.y -= 1;
        }
#ifdef __MWERKS__
        /* &start.z lies 8 bytes past start, which makes up for the two
         * pushes: it addresses start itself */
        SEGMENT_WITH_POP(pop_segment_arguments, member->segment,
                         (Vec3 *)&start.z, LOCAL_POINT(end, 4), &member->hits,
                         task->id, 99);
#else
        register_segment(member->segment, &start, &end, &member->hits, task->id,
                         99);
#endif
    } else {
        member->hits = 0;
    }
}
