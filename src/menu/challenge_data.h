#ifndef JGR_CHALLENGE_DATA_H
#define JGR_CHALLENGE_DATA_H

/* a challenge slot is the challenger's skater ID, or CHALLENGE_POTS for Pots,
 * whose ID lies past CHALLENGE_END. the skaters below FIRST_CHALLENGE never
 * challenge, so the stage tables start at it */
#define FIRST_CHALLENGE 3
#define CHALLENGE_POTS 12
#define CHALLENGE_END 13
#define CHALLENGE_ORDER_LENGTH 11

/* the sound numbers of skaters 0 to 10's voices. character_voice_ids and
 * challenge_voices both start with them, though each plays from its own
 * bank */
#ifdef JGR_JP
#define SKATER_VOICE_IDS 0, 1, 3, 8, 2, 5, 7, 4, 9, 6, 12
#else
#define SKATER_VOICE_IDS 0, 1, 9, 8, 2, 5, 7, 4, 3, 6, 12
#endif

typedef struct {
    int characters[CHALLENGE_ORDER_LENGTH];
} ChallengeOrder;

typedef struct {
    int index[CHALLENGE_END];
} ChallengeVoices;

typedef struct {
    int index[CHALLENGE_END - FIRST_CHALLENGE];
} ChallengeStages;

/* challenge_order lists skater IDs in the order their challenges come.
 * challenge_voices is indexed by challenge slot, and the stage tables by the
 * slot less FIRST_CHALLENGE */
extern ChallengeOrder challenge_order;
extern ChallengeVoices challenge_voices;
extern ChallengeStages challenge_stage_groups, challenge_stage_indices;

typedef struct {
    char beat[12], gum[4], corn[5], combo[6], code[5];
    char nuts[5], reco[5], bis[4], yo_yo[6], pench[6];
    char empty[1], question[8];
} EditorLabels;

/* the labels editor_names points at, and the question mark a challenger
 * without a model shows. each array holds its string and NUL alone, so the
 * strings lie back to back */
extern EditorLabels editor_labels;

#endif
