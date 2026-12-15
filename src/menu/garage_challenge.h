#ifndef JGR_GARAGE_CHALLENGE_H
#define JGR_GARAGE_CHALLENGE_H

#include "menu/garage_assets.h"
#include "menu/challenge_data.h"
#include "task/task.h"
#include "motion/motion.h"
#include "draw/fade.h"

enum {
    CHALLENGE_START,
    CHALLENGE_FADE_IN,
    CHALLENGE_LISTEN,
    CHALLENGE_CONFIRM,
    CHALLENGE_FADE_OUT = 5,
    CHALLENGE_LEAVE
};

enum { CHALLENGE_ACCEPT, CHALLENGE_DECLINE };

/* selected is the challenge slot shown, and previous the one whose caption
 * shows. forced marks the challenge of Combo and Cube. the player can't
 * decline it, and it needs no skater pick */
typedef struct {
    Task task;
    unsigned state;
    int selected, previous;
    float frame;
    int cancelled, choice;
    float camera_frame;
    int forced;
} GarageChallenge;

#define CHALLENGE(task) ((GarageChallenge *)(task))

#ifdef NONMATCHING
static inline int valid_challenge(int selected)
{
    return selected >= FIRST_CHALLENGE && selected < CHALLENGE_END;
}
#endif

/* init_garage_challenge fills these. challenge_available is 1 for a skater ID
 * that challenges and -1 for one that doesn't. challenge_text is the caption
 * of each challenge slot */
extern signed char challenge_available[GARAGE_SKATERS];
extern const char *challenge_text[GARAGE_SKATERS];
extern FadeTask *challenge_fade;

/* the challenger speaks once the fade ends. accepting goes to the challenge's
 * stage, through the skater select unless the challenge is forced. declining
 * returns to the carousel */
void update_garage_challenge(Task *task);
void draw_garage_challenge(Task *task);
void init_garage_challenge(Task *task);
void destroy_garage_challenge(Task *task);

#endif
