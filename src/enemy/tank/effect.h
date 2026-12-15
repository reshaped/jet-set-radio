#ifndef JGR_TANK_EFFECT_H
#define JGR_TANK_EFFECT_H

#include "enemy/tank/tank.h"

enum TankEffectState {
    TANK_EFFECT_START,
    TANK_EFFECT_FLIGHT,
    TANK_EFFECT_IMPACT
};

typedef struct {
    Task task;
    int state;
    Vec3 position, target;
    float speed;
    unsigned flags;
    int ticks;
    Vec3 direction;
    Segment *segment;
    Hit *segment_hits;
    CollisionBody *body;
    Hit *body_hits;
} TankEffect;

/* tank_effect_steps is indexed by TankEffect.state. each shot builds its own
 * body from tank_sphere_model */
extern TaskCallback tank_effect_steps[];
extern CollisionModel tank_sphere_model;

/* create a shot that flies from position through target, copying both. it
 * reaches target in half a second less a tick, and flies on. it ends in an
 * impact at its first hit, or is deleted after two seconds without one. a
 * shot whose target is its position is deleted at once */
void create_tank_effect(Task *parent, Vec3 *position, Vec3 *target);
void start_tank_effect(Task *task);
void update_tank_effect_flight(Task *task);
void finish_tank_effect(Task *task);
void move_tank_effect(Task *task);
void register_tank_effect(Task *task);

#endif
