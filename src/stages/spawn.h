#ifndef JGR_STAGE_SPAWN_H
#define JGR_STAGE_SPAWN_H

#include "stages/models.h"
#include "stages/spawn_event.h"

/* start spawn's model under the TASK_EVENT_MODELS task, and point
 * spawn->child at it. if spawn->child is already set, or no task can be
 * made, return null and leave spawn->child alone. motion must not be null.
 * model must not be null while pulse is set */
Task *create_stage_spawn(Model *model, Model *far_model, KeyMotion *motion,
                         TextureList *textures, CollisionModel *group,
                         CollisionModel *body, const FollowShape *volume,
                         int sound, int angle, int pulse, StageSpawn *spawn,
                         float range);

#endif
