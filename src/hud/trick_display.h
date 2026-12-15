#ifndef JGR_TRICK_DISPLAY_H
#define JGR_TRICK_DISPLAY_H

#include "timing.h"
#include "motion/angles.h"
#include "task/task.h"
#include "text/text.h"
#include "hud/digits.h"
#include "hud/tricks.h"

typedef struct {
    Task task;
    int state;
    int points, multiplier;
    float x, y, z;
    int timer;
} TrickScore;

/* hold counts the ticks the name stays once it stops sliding. award_trick
 * sets it again when the same trick repeats */
typedef struct {
    Task task;
    int state;
    int index, kind;
    const char *text;
    float x, y, z;
    int timer, hold;
} TrickName;

enum { TRICK_COUNT_TEXT_BYTES = 100 };

typedef struct {
    Task task;
    int state;
    char text[TRICK_COUNT_TEXT_BYTES];
    float x, y, z;
    int timer;
} TrickCount;

enum { TRICK_SLIDE_IN, TRICK_HOLD };

/* trick popups stand on the 640 by 480 screen with x at their left edge. a
 * name or a combo count stands at TRICK_LABEL_Y, and a score above it at
 * TRICK_POINTS_Y. each popup holds still once it slides in. a name holds for
 * TRICK_NAME_HOLD_TICKS, and a score or a turn name for
 * TRICK_SHORT_HOLD_TICKS. a combo count holds for TRICK_COUNT_HOLD_TICKS */
#define TRICK_START_X (-200)
#define TRICK_X 100
#define TRICK_LABEL_Y 140
#define TRICK_POINTS_Y 96
#define TRICK_Z (-2)
#define TRICK_SLIDE_TICKS (2 * GAME_TICKS_PER_SECOND / 5)
#define TRICK_NAME_HOLD_TICKS (2 * GAME_TICKS_PER_SECOND)
#define TRICK_SHORT_HOLD_TICKS (GAME_TICKS_PER_SECOND / 2)
#define TRICK_COUNT_HOLD_TICKS GAME_TICKS_PER_SECOND

/* the angle falls from a quarter turn to 0 as timer counts down from
 * TRICK_SLIDE_TICKS. a popup's x, TRICK_X + sin(angle) * TRICK_SLIDE_DISTANCE,
 * then moves from TRICK_START_X to TRICK_X */
#define TRICK_SLIDE_ANGLE(timer)                                               \
    ((int)(((timer) << 14) / (GAME_TICKS_PER_SECOND * 0.4F)))
#define TRICK_SLIDE_DISTANCE (-300.0F)

/* each table holds a kind's names for every language, indexed as
 * init_trick_name takes index. grind_names and grind_alt_names hold
 * GRIND_NAME_COUNT names a language, air_names AIR_NAME_COUNT, and the rest
 * one. combo_suffix[0] follows the number of a combo count, in every
 * language */
enum { GRIND_NAME_COUNT = 15, AIR_NAME_COUNT = 30 };
extern const char *combo_suffix[1];
extern const char **grind_names[LANGUAGE_COUNT],
    **grind_alt_names[LANGUAGE_COUNT];
extern const char **air_names[LANGUAGE_COUNT], **wall_names[LANGUAGE_COUNT];
extern const char **spin_names[LANGUAGE_COUNT], **turn_names[LANGUAGE_COUNT];

/* task must be one create_trick_total_task made. making one clears the trick
 * total. the task draws the total with draw_trick_total, which puts x at the
 * right edge of the digits */
void set_trick_total_position(Task *task, float x, float y);
void set_trick_total_depth(Task *task, float z);
void draw_trick_total(float x, float y, float z, int value, float scale,
                      int style);
/* init_trick_score takes the multiplier in bits 16 up and the points in bits
 * 0 to 15. finish_trick_score adds points times multiplier to the trick
 * total. it is the popup's destroy callback */
void init_trick_score(TrickScore *, unsigned packed_multiplier_points);
void update_trick_score(TrickScore *);
void draw_trick_score(TrickScore *);
void finish_trick_score(TrickScore *);
/* init_trick_name takes the TrickKind in bits 16 up and the name's index in
 * bits 0 to 15. it never returns for an index past its kind's names or a
 * kind outside TrickKind */
void init_trick_name(TrickName *, unsigned packed_kind_index);
void update_trick_name(TrickName *);
void draw_trick_name(TrickName *);
/* combo is the number of tricks the count shows */
void init_trick_count(TrickCount *, int combo);
void update_trick_count(TrickCount *);
void draw_trick_count(TrickCount *);

/* [0] holds the points add_trick_points sums. nothing uses [1] */
extern int trick_point_total[2];

#endif
