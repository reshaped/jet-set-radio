#ifndef JGR_SCENE_LOAD_H
#define JGR_SCENE_LOAD_H

#include "task/scene.h"

enum SceneLoadStep {
    LOAD_START,
    LOAD_WAIT_TRANSITION,
    LOAD_GROUP,
    LOAD_WAIT_GROUP,
    LOAD_VARIANT,
    LOAD_WAIT_VARIANT,
    LOAD_DONE
};

typedef struct {
    Task task;
    int state;
    Scene *scene;
} SceneLoad;

/* start the scene's loader unless one exists. the loader waits out any
 * transition, then loads the selected stage and its variant through
 * transitions. it deletes itself once done */
void ensure_scene_loader(void);
void delete_scene_loader(void);
void init_scene_load(Task *task);
void destroy_scene_load(Task *task);
void update_scene_load(SceneLoad *load);

#endif
