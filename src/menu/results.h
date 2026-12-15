#ifndef JGR_RESULTS_H
#define JGR_RESULTS_H

#include "task/stage.h"

struct Player;

enum ResultState {
    RESULT_START,
    RESULT_OPEN = 3,
    RESULT_FADE_IN,
    RESULT_TALLY = 12,
    RESULT_SHOW_TIME,
    RESULT_FADE_OUT,
    RESULT_LEAVE,
    RESULT_COUNT_HEALTH = 21,
    RESULT_COUNT_TIME = 23,
    RESULT_COUNT_CANS = 25,
    RESULT_WAIT_EVENT = 30,
    RESULT_HOLD
};

/* the kinds of result screen, each a row of layout_flags */
enum {
    LAYOUT_STORY,
    LAYOUT_CHALLENGE,
    LAYOUT_GRAFFITI,
    LAYOUT_TECHNIQUE,
    LAYOUT_CRUSH,
    LAYOUT_EMPTY
};

/* the parts of a result screen, each a column of layout_flags. RESULT_TIMER,
 * RESULT_HEALTH and RESULT_CANS each open their HUD meter */
enum {
    RESULT_TITLE,
    RESULT_SCORE,
    RESULT_HEALTH,
    RESULT_CANS,
    RESULT_TIMER,
    RESULT_RANK,
    RESULT_TAGS,
    RESULT_CHARACTER,
    RESULT_TIME,
    RESULT_FLAG_COUNT
};

/* the stage_primary_id at which each skater's mission recruits that skater.
 * PROGRESS_SLATE and PROGRESS_YOYO recruit at any event, and have no value
 * here */
enum RecruitmentEvent {
    RECRUIT_GARAM = 7,
    RECRUIT_MEW = 10,
    RECRUIT_GUM = 18,
    RECRUIT_TAB = 21,
    RECRUIT_POTS = 24,
    RECRUIT_PIRANHA = 26,
    RECRUIT_COMBO_AND_CUBE = 28
};

/* total is the score, or for LAYOUT_CRUSH the ticks the run took. displayed
 * is the part of the score the tally has counted. place is the row the total
 * took on its records page, 0 the best, or 5 for none. nothing reads color
 * or seconds */
typedef struct {
    Task task;
    int state;
    unsigned color;
    unsigned char alpha;
    int place;
    unsigned motion_frame;
    Task *bars;
    int health_bonus, time_bonus, graffiti_bonus;
    int ticks;
    int timer, record_frame, tally_done;
    int new_record;
    int rank, layout, graffiti, stage;
    int seconds, displayed, total;
} StageResults;

/* a story mission's share of its district's completion in percent, by the
 * mission's saved rank. progress_quarters serves a district of four missions,
 * progress_fifths one of five and progress_full one of one. a new Jet record
 * trades shares from progress_ignored, which are all 0 */
extern const unsigned char progress_quarters[6];
extern const unsigned char progress_fifths[6];
extern const unsigned char progress_ignored[6];
extern const unsigned char progress_full[6];

/* result_layouts gives each PlayState's LAYOUT_ */
extern signed char result_layouts[10];
extern signed char layout_flags[6][RESULT_FLAG_COUNT];

/* create_results_task returns 0 if a TASK_RESULTS already runs, and deletes
 * TASK_ROUTE_MARKER either way. destroy_results_task marks the mission
 * cleared in game_settings. it also writes the recruits, challengers,
 * graffiti and district completion the results earn. clearing PROGRESS_FINAL
 * starts the story over. sixteen story missions turn MISSION_UNCLEARED, and
 * game_settings.story_route turns STORY_NO_ROUTE. story_clear_count counts the
 * clear */
Task *create_results_task(Task *parent);
void init_results_task(StageResults *results);
void update_results_task(StageResults *results);
void draw_results_task(StageResults *results);
void destroy_results_task(StageResults *results);
/* set results->rank to the number of thresholds the total meets before its
 * first miss, at most 5. stage_rank_thresholds gives them, ending at -1.
 * rank_stage_score's are scores to reach. rank_stage_time's are times in
 * seconds that the total, in ticks, must not exceed */
void rank_stage_score(StageResults *results, struct Player *player);
void rank_stage_time(StageResults *results, struct Player *player);
/* save the total on its district's records page for the mode.
 * results->place becomes the row it takes, or 5 for none. a character past
 * SKATER_POISON_JAM_ALT saves nothing and leaves place as it was.
 * record_stage_time saves hundredths of a second to the RECORD_CRUSH page,
 * the shortest first. record_stage_score saves a Jet challenge's total in
 * order, below any equal total. other modes save only a story mission's
 * total, to its row of the RECORD_STORY page. that row keeps the higher
 * total */
void record_stage_score(StageResults *results, struct Player *player);
void record_stage_time(StageResults *results, struct Player *player);
/* draw layout's title at frame of its motion. past the motion's end, the
 * title stands still. PLAY_RACE, PLAY_UNUSED_7 and PLAY_JET_CRUSH share one
 * title, LAYOUT_TECHNIQUE has another and every other layout a third. layout
 * must not be LAYOUT_EMPTY, whose title the original leaves unset */
void draw_result_title(int layout, int frame, Vec3 position, float scale);
/* draw the six rank models, which all play rank_motions[rank] three times.
 * then rank's model alone plays rank_award_motions[rank] and holds its last
 * frame, moved 1 along z. the others stand still, lit at half intensity */
void draw_result_ranks(int rank, unsigned frame, Vec3 position, float scale);
/* draw the new-record label a frame further into its motion each call. past
 * the motion's end, the label stands still */
void draw_result_record(StageResults *results);
/* the skater whose camera event follows the results, or -1. a mission with
 * RECRUIT_ events gives each skater at that skater's event. PROGRESS_SLATE
 * and PROGRESS_YOYO give theirs at any event. PROGRESS_COMBO_AND_CUBE gives
 * SKATER_CUBE at its other events */
int result_character(void);

/* by rank, the six rank models and the motions draw_result_ranks plays,
 * each list ending at a null slot. select_names holds each language's list
 * of skater names */
extern Model **rank_models[];
extern KeyMotion **rank_motions[];
extern KeyMotion **rank_award_motions[];
extern char **select_names[];
/* the three tables are indexed by skater, up to SKATER_POTS.
 * result_camera_events[s] holds the camera event that follows results whose
 * result_character is s. tally_voice_frames holds when the tally plays the
 * skater's voice, in 30 Hz frames. time_voice_ticks holds when the time
 * screen plays it, in ticks */
extern int result_camera_events[15];
extern int tally_voice_frames[15];
extern int time_voice_ticks[15];
/* the origins of the ranks, the title and the new-record label, in that
 * order */
extern Vec3 rank_origin;
extern Vec3 title_origin;
extern Vec3 record_origin;

#endif
