#ifndef JGR_ENEMY_ACTION_TIMING_H
#define JGR_ENEMY_ACTION_TIMING_H

/* the first shot always goes to the ground. repeats follow the aim */
enum { ENEMY_FIRST_SHOT = 1, ENEMY_REPEAT_SHOT = 0 };

/* an attack schedule. the squad action task reads interval, wait_ticks,
 * range and action_count. an attacker reads the repeat, initial and warning
 * fields. interval counts ticks */
typedef struct {
    unsigned interval, wait_ticks;
    float range;
    unsigned repeat_count, unused_ticks, repeat_ticks;
    int action_count;
    unsigned initial_ticks, warning_ticks;
} EnemyActionTiming;

#endif
