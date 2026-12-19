#define PICKUP_HIT_DISTANCE_SQ 900.0F

/* an AreaPickup's callbacks, named by the includer's PICKUP(name).
 * PICKUP_MODE is 1 for graffiti and 0 for health. it is also the mesh mode
 * the pickup draws with, MESH_EASY or MESH_TOON */
void PICKUP(destroy)(AreaPickup *pickup)
{
    if (pickup->body) {
        free_body(pickup->body);
    }
    release_task_id(pickup->task.id);
}

void PICKUP(update)(AreaPickup *pickup)
{
    switch (pickup->state) {
    case PICKUP_ACTIVE:
        if (pickup->hit && pickup->hit->id == TASK_PLAYER) {
#if PICKUP_MODE == 1
            collect_graffiti(pickup->spawn.graffiti);
#else
            if (!pickup->value.temporary) {
                pickup->spawn.item->disabled = 1;
            }
#endif
            pickup->state = PICKUP_REMOVE;
        }
        pickup->frame += 1.0F;
        if (pickup->frame >= pickup->motion->frames) {
            pickup->frame = 0.0F;
        }
        PICKUP(register)(pickup);
        break;
    case PICKUP_REMOVE:
        delete_task(&pickup->task);
        break;
    }
    if (pickup->effect && pickup->effect->finished) {
        delete_task(&pickup->effect->task);
        pickup->effect = 0;
    }
}

void PICKUP(draw)(AreaPickup *pickup)
{
    if (in_range_a(pickup->position.x, pickup->position.z) &&
        in_view_a(&pickup->position)) {
        begin_prop_draw(&pickup->task);
        translate(pickup->position.x, pickup->position.y, pickup->position.z);
        scale_matrix(pickup->scale, pickup->scale, pickup->scale);
        if (pickup->model) {
            njControl3D(0);
            njSetTexture(pickup->texture);
            draw_motion(pickup->model, pickup->motion, pickup->frame,
                        PICKUP_MODE);
            if (pickup->extra_model) {
                njControl3D(NJD_CONTROL_3D_TRANS_MODIFIER);
                draw_motion(pickup->extra_model, pickup->extra_motion,
                            pickup->frame, MESH_MODIFIER);
            }
        }
        end_prop_draw(&pickup->task);
    }
}

void PICKUP(register)(AreaPickup *pickup)
{
    float distance = stage_reference_distance_sq(&pickup->position);
    if (pickup->body) {
        if (pickup->state == PICKUP_ACTIVE &&
            distance < PICKUP_HIT_DISTANCE_SQ) {
            register_body(pickup->body, &pickup->hit, pickup->task.id);
        } else {
            pickup->hit = 0;
        }
    }
}
