#include "collision/body_model.h"
#include "enemy/enemy_resources.h"
#include "runtime.h"
#include "motion/vector.h"
#include "effect/effect_motion.h"
#include "sound/effect_ids.h"
#include "effect/pulse.h"

enum { PULSE_TEXTURE_FRAMES = 8, PULSE_TEXTURE_FLAGS = 0xc000 };

/* within PULSE_HIT_RANGE of the skater a holding pulse registers its body.
 * within PULSE_REFRESH_RANGE it refreshes the body's position. beyond
 * PULSE_DRAW_RANGE it doesn't draw */
#define PULSE_HIT_RANGE 50.0F
#define PULSE_REFRESH_RANGE 70.0F
#define PULSE_DRAW_RANGE 500.0F
/* the scale a pulse gains each tick as it grows, and loses as it shrinks */
#define PULSE_GROW_STEP 0.2F
#define PULSE_SHRINK_STEP 0.1F

typedef struct {
    Command command;
    Model *model;
    float scale;
    unsigned short timer;
} PulseCommand;

#define PULSE(task) ((Pulse *)(task))

void init_pulse(Task *task);
void destroy_pulse(Task *task);
void update_pulse(Task *task);
void draw_pulse(Task *task);
void init_pulse_command(Task *task, Command *command);
void draw_pulse_command(Command *command);

Task *create_pulse(Task *parent, Vec3 *position, int ticks, int collides,
                   float max_scale)
{
    int id = allocate_effect_id();
    Pulse *pulse;
    Task *owner;

    if (parent) {
        owner = parent;
    } else {
        owner = find_task(TASK_HUD_ROOT);
        if (!owner) {
            /* @bug the original keeps id taken, and reset_effect_ids never
             * returns while an ID is taken. the port's arm frees it */
#ifdef NONMATCHING
            free_effect_id(id);
#endif
            return 0;
        }
    }
    pulse = (Pulse *)create_task(owner, update_pulse, draw_pulse, init_pulse,
                                 destroy_pulse, sizeof(Pulse), id, 0);
    pulse->position = *position;
    pulse->ticks = ticks;
    pulse->max_scale = max_scale;
    if (collides) {
        pulse->body = create_body(32, 1, 0, &pulse_model);
    } else {
        pulse->body = 0;
    }
    return &pulse->task;
}

void init_pulse(Task *task)
{
#ifdef NONMATCHING
    /* the port keeps rand()'s 15 bits in r. it picks the model by r's top bit,
     * as rounding picks it in the original */
    unsigned r = (unsigned)rand() & 0x7fffU;
    float random = r / RAND_RANGE;
    PULSE(task)->state = PULSE_GROW;
    PULSE(task)->timer = (unsigned short)(random * (float)PULSE_TEXTURE_FRAMES);
    PULSE(task)->scale = 0.0F;
    PULSE(task)->model = enemy_shared_part_models[r >= 0x4000U ? 1 : 0];
#else
    /* the original takes rand() to be below 32768, so random is below 1.
     * rounding it picks model 0 or 1 */
    float random = rand() / RAND_RANGE;
    PULSE(task)->state = PULSE_GROW;
    PULSE(task)->timer = random * (float)PULSE_TEXTURE_FRAMES;
    PULSE(task)->scale = 0.0F;
    PULSE(task)->model = enemy_shared_part_models[(unsigned)(random + 0.5F)];
#endif
}

void destroy_pulse(Task *task)
{
    if (PULSE(task)->body) {
        free_body(PULSE(task)->body);
    }
    free_effect_id(PULSE(task)->task.id);
}

void update_pulse(Task *task)
{
    Pulse *pulse = PULSE(task);
    Player *player = (Player *)find_task(TASK_PLAYER);
    /* the original reads TASK_PLAYER unchecked. the port's arm puts a missing
     * skater 1000 units away, too far to register the body or draw */
#ifdef NONMATCHING
    float distance =
        player ? njDistanceP2P(&pulse->position, &player->position) : 1000.0F;
#else
    float distance = njDistanceP2P(&pulse->position, &player->position);
#endif

    pulse_steps[pulse->state](task);
    if (++pulse->timer >= PULSE_TEXTURE_FRAMES) {
        /* the arms pick the model as init_pulse's do */
#ifdef NONMATCHING
        unsigned index = ((unsigned)rand() & 0x7fffU) >= 0x4000U ? 1 : 0;
#else
        unsigned index = (unsigned)(rand() / RAND_RANGE + 0.5F);
#endif
        pulse->timer = 0;
        pulse->model = enemy_shared_part_models[index];
    }

    njPushMatrixEx();
    njTranslateEx(&pulse->position);
    if (pulse->body && pulse->state == PULSE_HOLD) {
        if (distance < PULSE_HIT_RANGE) {
            register_body_motion(pulse->body, 0, 0.0F, 0, task->id, 0);
        } else if (distance < PULSE_REFRESH_RANGE) {
            refresh_body_position(pulse->body);
        }
    }
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    njPopMatrixEx();

    if (distance < PULSE_DRAW_RANGE) {
        create_command(task, draw_pulse_command, init_pulse_command, 0,
                       sizeof(PulseCommand));
    }
}

/* short 5 of the model's polygon list holds its texture number. the model is
 * shared, so each draw writes its own timer there, keeping the
 * PULSE_TEXTURE_FLAGS bits */
#define PULSE_TEXTURE(p) (((unsigned short *)(p)->model->mesh->polygons)[5])
#define DRAW_PULSE(p)                                                          \
    do {                                                                       \
        njControl3D(0);                                                        \
        njSetTexture(enemy_shared_part_texture);                               \
        PULSE_TEXTURE(p) &= PULSE_TEXTURE_FLAGS;                               \
        PULSE_TEXTURE(p) |= (p)->timer;                                        \
        njPushMatrixEx();                                                      \
        njUnitRotPortion(0);                                                   \
        scale_matrix((p)->scale, -(p)->scale, -(p)->scale);                    \
        njCnkEasyDrawObject((p)->model);                                       \
        njPopMatrixEx();                                                       \
    } while (0)

void draw_pulse(Task *task)
{
    DRAW_PULSE(PULSE(task));
}

void init_pulse_command(Task *task, Command *command)
{
    Pulse *pulse = (Pulse *)task;
    PulseCommand *cmd = (PulseCommand *)command;
    cmd->model = pulse->model;
    cmd->scale = pulse->scale;
    cmd->timer = pulse->timer;
}

void draw_pulse_command(Command *command)
{
    DRAW_PULSE((PulseCommand *)command);
}

void grow_pulse(Task *task)
{
    Pulse *pulse = (Pulse *)task;
    pulse->scale += PULSE_GROW_STEP;
    if (pulse->scale >= pulse->max_scale) {
        pulse->scale = pulse->max_scale;
        pulse->state = PULSE_HOLD;
    }
}

void hold_pulse(Task *task)
{
    Pulse *pulse = (Pulse *)task;
    /* the original's count from -1 takes 2^32 - 1 ticks to reach 0, through
     * INT_MIN. the port's arm never ends a negative count, and ends a count
     * of 0 on its first tick */
#ifdef NONMATCHING
    if (pulse->ticks >= 0 && --pulse->ticks <= 0) {
#else
    if (--pulse->ticks == 0) {
#endif
        pulse->state = PULSE_SHRINK;
    }
}

void shrink_pulse(Task *task)
{
    Pulse *pulse = (Pulse *)task;
    pulse->scale -= PULSE_SHRINK_STEP;
    if (pulse->scale <= 0.0F) {
        pulse->scale = 0.0F;
        pulse->state = PULSE_DONE;
        delete_task(task);
    }
}

void finish_pulse(Task *task)
{
}
