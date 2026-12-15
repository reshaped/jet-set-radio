/* the stick gestures a graffiti prompt asks for, and the actions the skater
 * plays for them */
#ifndef JGR_GRAFFITI_GESTURES_H
#define JGR_GRAFFITI_GESTURES_H

/* direction is FLICK, INCREASING or DECREASING. a flick pushes the stick
 * past 0.8 of its length between low and high. an arc starts between low and
 * high, then crosses start and end. its angle rises or falls as direction says.
 * points is the gesture's score, and nothing reads middle */
typedef struct {
    int low, high;
    int start, middle, end;
    int points, direction;
} GraffitiGesture;

enum { FLICK, INCREASING, DECREASING };

/* gesture[0] to gesture[count - 1] index graffiti_gestures, and count is 1
 * to 3. graffiti_motion_masks[gesture[i]] must not be 0 */
typedef struct {
    int gesture[3];
    int count;
} GraffitiSequence;

enum { GRAFFITI_TYPES = 3, SEQUENCES_PER_TYPE = 7 };

extern GraffitiGesture graffiti_gestures[11];
/* graffiti_sequences[type] holds a graffiti type's sequences, which
 * player->graffiti_sequence steps through */
extern GraffitiSequence graffiti_sequences[GRAFFITI_TYPES][SEQUENCES_PER_TYPE];

/* choose_gesture_motion picks a set bit of graffiti_motion_masks[gesture] at
 * random. player_graffiti_motions[player->effect_camera] maps the bit's number
 * to an action */
extern int *player_graffiti_motions[];
extern unsigned graffiti_motion_masks[];
extern int graffiti_motion_choices[4], graffiti_motion_choices_alt[4];

#endif
