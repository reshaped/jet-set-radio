#include "draw/ninja_state.h"
#include "timing.h"
#include "stages/view.h"
#include "task/queue.h"
#include "draw/material.h"
#include "draw/matrix.h"
#include "stages/draw.h"
#include "stages/kogane/cells.h"
#include "stages/object_models.h"

#define PARTICLE_LIFETIME (3.0F * GAME_TICKS_PER_SECOND)
/* a particle records a draw command only within 100 of the stage reference
 * point */
#define COMMAND_DISTANCE_SQ 10000.0F
/* an emitter releases a particle every eighth tick, or every sixth under
 * JGR_PAL50 */
#ifdef JGR_PAL50
#define EMIT_NOW(ticks) ((ticks) % 6U == 0)
#else
#define EMIT_NOW(ticks) (!((ticks) & 7))
#endif
enum { EMITTER_START, EMITTER_ACTIVE };
enum { PARTICLE_START, PARTICLE_RISE, PARTICLE_END };

typedef struct {
    Task task;
    Stage2Placement *placement;
    int state;
    Model *model, *near_model, *far_model;
    TextureList *textures, *near_textures, *far_textures;
    float lod_distance_squared;
    Vec3 position;
    float scale, alpha;
    Vec3 velocity;
    int reserved;
} Particle;

typedef struct {
    Task task;
    Stage2Placement *placement;
    int state;
    Vec3 position;
    unsigned ticks;
} Emitter;

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
    float scale, alpha;
} ParticleCommand;

#define PARTICLE(task) ((Particle *)(task))
#define EMITTER(task) ((Emitter *)(task))

void prepare_particle(Particle *particle);
void init_particle_command(Task *task, Command *command);
void destroy_particle_command(Command *cmd);
void draw_particle_command(Command *command);

void init_particle(Task *task, void *arg)
{
    Particle *particle = (Particle *)task;
    Stage2Placement *placement = arg;
    int id = placement->index;

    particle->state = PARTICLE_START;
    particle->placement = placement;
    particle->near_model = stage_object_models[id];
    particle->far_model =
        stage_object_lod_models ? stage_object_lod_models[id] : 0;
    particle->model = particle->near_model;
    particle->near_textures = stage_object_textures[id];
    particle->far_textures =
        stage_object_lod_textures ? stage_object_lod_textures[id] : 0;
    particle->textures = particle->near_textures;
    particle->lod_distance_squared = stage_object_lod_distance_squared;
    particle->position = placement->position;
    particle->scale = 0.5F;
    particle->velocity.x = 0;
    particle->velocity.y = 0.5F;
    particle->velocity.z = 0;
    particle->alpha = 1;
    particle->reserved = 0;
    prepare_particle(particle);
}

void destroy_particle(Task *task)
{
    Particle *particle = (Particle *)task;
    release_task_id(particle->task.id);
}

void update_particle(Task *task)
{
    Particle *particle = (Particle *)task;
    switch (particle->state) {
    case PARTICLE_START:
        particle->state = PARTICLE_RISE;
        /* fall through */
    case PARTICLE_RISE:
        particle->scale += 0.5F / PARTICLE_LIFETIME;
        particle->alpha += -1.0F / PARTICLE_LIFETIME;
        particle->position.x += particle->velocity.x;
        particle->position.y += particle->velocity.y;
        particle->position.z += particle->velocity.z;
        if (particle->alpha < 0) {
            particle->alpha = 0;
            particle->state = PARTICLE_END;
        }
        prepare_particle(particle);
        break;
    case PARTICLE_END:
        delete_task(&particle->task);
        break;
    }
}

void draw_particle(Task *task)
{
    NinjaMaterial color;
    if (stage_in_range(PARTICLE(task)->position.x,
                       PARTICLE(task)->position.z) &&
        in_view_a(&PARTICLE(task)->position)) {
        color.alpha = PARTICLE(task)->alpha;
        color.red = 1;
        color.green = 1;
        color.blue = 1;
        njControl3D(NJD_CONTROL_3D_CONSTANT_MATERIAL);
        set_constant_material(&color);
        njSetTexture(PARTICLE(task)->textures);
        njPushMatrix(0);
        njUnitRotPortion(0);
        scale_matrix(PARTICLE(task)->scale, PARTICLE(task)->scale,
                     PARTICLE(task)->scale);
        draw_visible_tree_easy(PARTICLE(task)->model, stage_distance_limit);
        njPopMatrix(1);
    }
}

void prepare_particle(Particle *particle)
{
    float reference_distance_squared;

    if (particle->far_model) {
        if (camera_distance_squared(&particle->position) <
            particle->lod_distance_squared) {
            particle->model = particle->near_model;
            particle->textures = particle->near_textures;
        } else {
            particle->model = particle->far_model;
            particle->textures = particle->far_textures;
        }
    }
    reference_distance_squared =
        stage_reference_distance_sq(&particle->position);
    njPushMatrix(0);
    translate(particle->position.x, particle->position.y, particle->position.z);
    particle->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(particle->task.matrix));
    njPopMatrix(1);
    if (reference_distance_squared < COMMAND_DISTANCE_SQ) {
        create_command(&particle->task, draw_particle_command,
                       init_particle_command, destroy_particle_command,
                       sizeof(ParticleCommand));
    }
}

void init_particle_command(Task *task, Command *command)
{
    Particle *particle = (Particle *)task;
    ParticleCommand *cmd = (ParticleCommand *)command;
    cmd->textures = particle->textures;
    cmd->model = particle->model;
    cmd->scale = particle->scale;
    cmd->alpha = particle->alpha;
}

void destroy_particle_command(Command *cmd)
{
    (void)cmd;
}

void draw_particle_command(Command *command)
{
    ParticleCommand *cmd = (ParticleCommand *)command;
    NinjaMaterial color;
    color.alpha = cmd->alpha;
    color.red = 1;
    color.green = 1;
    color.blue = 1;
    njControl3D(NJD_CONTROL_3D_CONSTANT_MATERIAL);
    set_constant_material(&color);
    njSetTexture(cmd->textures);
    njPushMatrix(0);
    njUnitRotPortion(0);
    scale_matrix(cmd->scale, cmd->scale, cmd->scale);
    njCnkEasyDrawObject(cmd->model);
    njPopMatrix(1);
}

void init_emitter(Task *task, void *arg);
void destroy_emitter(Task *task);
void update_emitter(Task *task);
void draw_emitter(Task *task);

/* an emitter of particles at placement->position, or null when no ID from
 * TASK_SHARED_FIRST to TASK_SHARED_LAST is free. each particle is a billboard
 * that rises 0.5 a tick. it doubles in scale as it fades out over
 * PARTICLE_LIFETIME ticks. placement must outlive the emitter. each particle
 * takes its position and model index from it, and destroy_emitter clears
 * placement->task */
Task *create_stage2_emitter(Task *parent, Stage2Placement *placement, int sound)
{
    Task *emitter = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    (void)sound;
    if (id >= 0) {
        emitter = create_task_with_arg(parent, update_emitter, draw_emitter,
                                       init_emitter, destroy_emitter,
                                       sizeof(Emitter), id, placement, 0);
    }
    return emitter;
}

void init_emitter(Task *task, void *arg)
{
    Emitter *emitter = (Emitter *)task;
    Stage2Placement *placement = arg;
    emitter->state = EMITTER_START;
    emitter->placement = placement;
    emitter->position = placement->position;
}

void destroy_emitter(Task *task)
{
    Emitter *emitter = (Emitter *)task;
    release_task_id(emitter->task.id);
    emitter->placement->task = 0;
}

void update_emitter(Task *task)
{
    int id;

    switch (EMITTER(task)->state) {
    case EMITTER_START:
        EMITTER(task)->state = EMITTER_ACTIVE;
        /* fall through */
    case EMITTER_ACTIVE:
        EMITTER(task)->ticks++;
        if (EMIT_NOW(EMITTER(task)->ticks)) {
            stage_object_models = stage2_group3_models;
            stage_object_textures = stage2_group3_textures;
            stage_object_lod_models = stage2_group3_lod_models;
            stage_object_lod_textures = stage2_group3_lod_textures;
            stage_object_collision = stage2_group3_collision;
            id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
            if (id >= 0) {
                create_task_with_arg(&EMITTER(task)->task, update_particle,
                                     draw_particle, init_particle,
                                     destroy_particle, sizeof(Particle), id,
                                     EMITTER(task)->placement, 0);
            }
        }
        break;
    }
}

void draw_emitter(Task *task)
{
    (void)task;
}
