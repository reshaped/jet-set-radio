#include "stages/target_init.h"

void init_alternate_target(Task *task, void *arg)
{
    StageObject *object = arg;

    prepare_target((StageTarget *)task, object);
    njPushMatrix(0);
    ((StageTarget *)task)->state = create_alternate_target(object);
    njPopMatrix(1);
    attach_target((StageTarget *)task, object);
}
