#include <assert.h>
#include <string.h>
#include "enemy/patrol_car/patrol_car.h"
#include "enemy/police_bike/police_bike.h"
#include "enemy/sedan/sedan.h"
#include "motion/bake.h"
#include "motion/mix.h"

void update_vehicle_patrol_car(PatrolCar *);
void update_vehicle_police_bike(PoliceBike *);
void update_vehicle_sedan(Sedan *);

/* the state each vehicle runs in, whose slot in its state table holds the
 * vehicle's pose below */
#define PATROL_CAR_STATE 1
#define POLICE_BIKE_STATE 2
#define SEDAN_STATE 3

static EnemyTask enemy;
static SoundEffect engine, turn;
static Model model;
static Motion pose, source, other, layer;

/* each stub logs its call as one letter:
 *
 *   T  vehicle_turn_angle_sedan, or its patrol car or police bike twin
 *   S  the pose that the vehicle's state selects
 *   C  copy_motion_frame
 *   M  bake_mix
 *   L  bake_layers
 *   D  delete_task on the engine sound, and d on the turn sound
 *   P  position_effect on the engine sound, and p on the turn sound */
static char events[16];
static int count;

static void log_event(char event)
{
    assert(count < (int)sizeof(events) - 1);
    events[count++] = event;
    events[count] = 0;
}

static void expect(const char *sequence)
{
    assert(!strcmp(events, sequence));
    count = 0;
    events[0] = 0;
}

void delete_task(Task *task)
{
    assert(task == &engine.task || task == &turn.task);
    log_event(task == &engine.task ? 'D' : 'd');
}

void position_effect(SoundEffect *effect, Vec3 *position)
{
    assert(effect == &engine || effect == &turn);
    assert(position == &enemy.position);
    log_event(effect == &engine ? 'P' : 'p');
}

int copy_motion_frame(Model *m, Motion *out, int frame, Motion *in,
                      unsigned index)
{
    assert(m == &model && out == &pose && !frame && in == &source);
    assert(index == 7);
    log_event('C');
    return 1;
}

int bake_mix(Model *m, Motion *out, int frame, Motion *in, float time,
             Motion *blend, float blend_time, float weight)
{
    assert(m == &model && out == &pose && !frame && in == &source);
    assert(time == 7.75F && blend == &other && blend_time == 2.5F);
    assert(weight == 0.25F);
    log_event('M');
    return 1;
}

int bake_layers(Model *m, Motion *out, int frame, Motion *in, float time,
                Motion *overlay, float layer_time)
{
    assert(m == &model && out == &pose && !frame && in == &pose && time == 0);
    assert(overlay == &layer && layer_time == 3.5F);
    log_event('L');
    return 1;
}

int vehicle_turn_angle_patrol_car(PatrolCar *v, float *last)
{
    assert(!v->started && last == &v->last_frame);
    assert(!v->last_state && v->part_motion && v->part_frame == 6);
    *last = 13;
    log_event('T');
    return 0x3000;
}

int vehicle_turn_angle_police_bike(PoliceBike *v, float *last)
{
    assert(!v->started && last == &v->last_frame);
    *last = 16;
    log_event('T');
    return -0x4000;
}

int vehicle_turn_angle_sedan(Sedan *v, float *last)
{
    assert(!v->started && last == &v->last_frame);
    *last = 21;
    log_event('T');
    return 0x6000;
}

static void patrol_car_pose(PatrolCar *v)
{
    assert(v->last_state == PATROL_CAR_STATE && v->last_frame == 13);
    if (!v->started) {
        assert(!v->part_motion && !v->part_frame);
        v->part_motion = &other;
        v->part_frame = 8;
        v->started = 1;
    } else {
        assert(v->part_motion == &other && v->part_frame == 8);
        v->layer = &layer;
        v->layer_frame = 3.5F;
    }
    v->motion = &source;
    v->frame = 7.75F;
    log_event('S');
}

static void police_bike_pose(PoliceBike *v)
{
    assert(!v->started && v->last_state == POLICE_BIKE_STATE &&
           v->last_frame == 16);
    assert(!v->part_motion && !v->part_frame);
    v->blend = &other;
    v->blend_frame = 2.5F;
    v->mix = 0.25F;
    log_event('S');
}

static void sedan_pose(Sedan *v)
{
    assert(!v->started && v->last_state == SEDAN_STATE && v->last_frame == 21);
    assert(!v->part_motion && !v->part_frame);
    v->layer = &layer;
    v->layer_frame = 3.5F;
    log_event('S');
}

PatrolCarState patrol_car_states[] = {[PATROL_CAR_STATE] = patrol_car_pose};
PoliceBikeState police_bike_states[] = {[POLICE_BIKE_STATE] = police_bike_pose};
SedanState sedan_states[] = {[SEDAN_STATE] = sedan_pose};

int main(void)
{
    VehicleDriver patrol_car_driver = {.enemy = &enemy};
    VehicleDriver police_bike_driver = {.enemy = &enemy};
    VehicleDriver sedan_driver = {.enemy = &enemy};
    PatrolCar patrol_car = {.driver = &patrol_car_driver,
                            .model = &model,
                            .baked = &pose,
                            .state = PATROL_CAR_STATE,
                            .started = 1,
                            .part_motion = &source,
                            .part_frame = 6,
                            .sound = &engine,
                            .turn_sound = &turn};
    PoliceBike police_bike = {.driver = &police_bike_driver,
                              .model = &model,
                              .baked = &pose,
                              .state = POLICE_BIKE_STATE,
                              .motion = &source,
                              .frame = 7.75F,
                              .part_motion = &source,
                              .part_frame = 4,
                              .sound = &engine,
                              .turn_sound = &turn};
    Sedan sedan = {.driver = &sedan_driver,
                   .model = &model,
                   .baked = &pose,
                   .state = SEDAN_STATE,
                   .motion = &source,
                   .frame = 7.75F,
                   .blend = &other,
                   .mix = 0.25F,
                   .blend_frame = 2.5F,
                   .part_motion = &source,
                   .part_frame = 4};

    engine.finished = 1;
    enemy.flags = ENEMY_DEPARTED;
    update_vehicle_patrol_car(&patrol_car);
    enemy.flags = ENEMY_HIDDEN;
    update_vehicle_patrol_car(&patrol_car);
    expect("");
    assert(patrol_car.started && !patrol_car.last_state &&
           patrol_car.sound == &engine && patrol_car.turn_sound == &turn);

    /* any flag but ENEMY_DEPARTED and ENEMY_HIDDEN lets the update run */
    enemy.flags = ENEMY_MATCH_LEADER;
    update_vehicle_patrol_car(&patrol_car);
    expect("DpTSC");
    assert(!patrol_car.sound && patrol_car.turn_sound == &turn);
    turn.finished = 1;
    update_vehicle_patrol_car(&patrol_car);
    expect("dSCL");
    assert(!patrol_car.turn_sound);

    engine.finished = 0;
    update_vehicle_police_bike(&police_bike);
    expect("PdTSM");
    assert(police_bike.sound == &engine && !police_bike.turn_sound);

    update_vehicle_sedan(&sedan);
    expect("TSML");
    return 0;
}
