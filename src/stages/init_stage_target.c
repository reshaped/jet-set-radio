#include "stages/target_init.h"

void init_stage_target(Task *task, void *arg)
{
    StageObject *object = arg;

    prepare_target((StageTarget *)task, object);
    njPushMatrixEx();
    ((StageTarget *)task)->state = create_standard_target(object);
    njPopMatrixEx();
    attach_target((StageTarget *)task, object);
}
