#ifndef JGR_TRICKS_H
#define JGR_TRICKS_H

/* a scored trick's kind, which picks its names and its multiplier.
 * TRICK_GRIND is a grind with player->grind_stance set, and TRICK_GRIND_ALT
 * one with it clear. TRICK_DOUBLE_AIR takes TRICK_AIR's names at twice its
 * multiplier. a TRICK_TURN doesn't add to player->combo */
enum TrickKind {
    TRICK_GRIND,
    TRICK_GRIND_ALT,
    TRICK_AIR,
    TRICK_DOUBLE_AIR,
    TRICK_SPIN,
    TRICK_TURN,
    TRICK_WALL_RIDE
};

/* task IDs for the trick names, then for the score popups and combo counts */
enum {
    TASK_TRICK_NAME_FIRST = 280,
    TASK_TRICK_NAME_LAST = 283,
    TASK_TRICK_SCORE_FIRST = 284,
    TASK_TRICK_SCORE_LAST = 294
};

enum { TRICK_POINTS_COUNT = 20, TRICK_BONUS_COUNT = 16 };
/* trick_points[n] is the points of a trick that n tricks precede in the
 * combo, before its multiplier. combo_bonus[n] is what finish_player_combo pays
 * for a combo of n tricks. a combo past a table's end takes its last entry */
extern int trick_points[TRICK_POINTS_COUNT], combo_bonus[TRICK_BONUS_COUNT];

/* the trick total is the stage's points. trick popups and graffiti awards
 * add to it */
void clear_trick_points(void);
void add_trick_points(int points);
int get_trick_points(void);

#endif
