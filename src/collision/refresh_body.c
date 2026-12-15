#include "collision/body_model.h"

void refresh_body_position(CollisionBody *body)
{
    body->parts->previous = body->parts->position;
    transform_point(&body->model->center, &body->parts->position);
}
