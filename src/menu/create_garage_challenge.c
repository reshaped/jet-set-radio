#include "menu/garage_challenge.h"
#include "task/factories.h"

Task *create_garage_challenge(Task *parent)
{
    return create_task(parent, update_garage_challenge, draw_garage_challenge,
                       init_garage_challenge, destroy_garage_challenge,
                       sizeof(GarageChallenge), TASK_GARAGE_CHALLENGE, 0);
}
