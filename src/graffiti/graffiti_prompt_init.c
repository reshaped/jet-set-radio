#include "timing.h"
#include "graffiti/graffiti_prompt.h"
#include "player/graffiti_gestures.h"

#pragma opt_common_subs off
#pragma opt_propagation off
#pragma opt_loop_invariants off
#pragma opt_strength_reduction off

#define ITEM(type, field)                                                      \
    (*(type *)((char *)&prompt->items->field + item_offset))
#define GESTURE (*(int *)((char *)sequence->gesture + sequence_offset))

void init_graffiti_prompt(GraffitiPrompt *prompt)
{
#ifdef NONMATCHING
    Player *player = (Player *)prompt->task.parent;
    unsigned i;
    GraffitiSequence *sequence;
    unsigned type, delay;

    if (!player) {
        player = (Player *)find_task(TASK_PLAYER);
    }
    if (!player) {
        prompt->count = 0;
        delete_task(&prompt->task);
        return;
    }
    prompt->state = PROMPT_SHOW;
    prompt->timer = 0;
    prompt->draw_points = 1;
    type = player->graffiti_type;
    sequence = &graffiti_sequences[type][player->graffiti_sequence];
    prompt->count = sequence->count;
    prompt->current = player->gesture_index;
    if (prompt->count < 1 || prompt->count > PROMPT_CAPACITY) {
        prompt->count = 0;
        delete_task(&prompt->task);
        return;
    }
    delay = 0;
    for (i = 0; i < (unsigned)prompt->count;
         delay += GAME_TICKS_PER_SECOND / 5, ++i) {
        int gesture_id = sequence->gesture[i];
        GesturePrompt *item = &prompt->items[i];
        item->gesture = gesture_id;
        item->fading = 0;
        item->hidden = 0;
        item->position = graffiti_prompt_positions[prompt->count - 1][i];
        item->scale = 0;
        item->reserved_delay = 0;
        item->delay = (int)delay;
        item->progress = 0;
        item->model = gesture_models[gesture_id];
        item->motion = gesture_motions[gesture_id];
        item->frame = 0;
        item->points = graffiti_gestures[gesture_id].points;
        item->popup_id = -1;
    }
#else
    Player *player = (Player *)find_task(TASK_PLAYER);
    unsigned i;
    GraffitiSequence *sequence;
    unsigned type, row;
    unsigned sequence_offset, item_offset, position_offset, delay;
    unsigned long bias;

    if (player) {
        prompt->state = PROMPT_SHOW;
        prompt->timer = 0;
        prompt->draw_points = 1;
        type = player->graffiti_type;
        /* type * SEQUENCES_PER_TYPE, spelled in shifts as the original's
         * code computes it */
        row = (type << 3) - type;
        sequence = (GraffitiSequence *)((char *)graffiti_sequences +
                                        row * sizeof(GraffitiSequence));
        sequence += player->graffiti_sequence;
        prompt->count = sequence->count;
        prompt->current = player->gesture_index;

        /* the assignments the port makes, made by byte offset. bias is
         * minus a row of graffiti_prompt_positions, which is 9 floats.
         * bias plus count rows reaches row count - 1 */
        i = 0;
        sequence_offset = 0;
        item_offset = 0;
        position_offset = 0;
        delay = 0;
        bias = -(int)sizeof(graffiti_prompt_positions[0]);
        for (; i < (unsigned)prompt->count;
             sequence_offset += sizeof(int),
             item_offset += sizeof(GesturePrompt),
             position_offset += sizeof(Vec3),
             delay += GAME_TICKS_PER_SECOND / 5, ++i) {
            int count;
            unsigned index;
            GraffitiGesture *gesture;

            ITEM(int, gesture) = GESTURE;
            ITEM(int, fading) = 0;
            ITEM(int, hidden) = 0;
            count = prompt->count;
            ITEM(Vec3, position) =
                *(Vec3 *)((bias + (unsigned long)graffiti_prompt_positions) +
                          (((count << 3) + (unsigned)count) * sizeof(float)) +
                          position_offset);
            ITEM(float, scale) = 0;
            ITEM(int, reserved_delay) = 0;
            ITEM(int, delay) = delay;
            ITEM(float, progress) = 0;
            ITEM(Model *, model) = gesture_models[ITEM(int, gesture)];
            ITEM(Motion *, motion) = gesture_motions[ITEM(int, gesture)];
            ITEM(float, frame) = 0;
            index = GESTURE;
            /* index * sizeof(GraffitiGesture), spelled in shifts as the
             * original's code computes it */
            gesture = (GraffitiGesture *)((char *)graffiti_gestures +
                                          ((index << 3) - index) * sizeof(int));
            ITEM(int, points) = gesture->points;
            ITEM(int, popup_id) = -1;
        }
    } else {
        for (;;) {
        }
    }
#endif
}
