#ifndef JGR_SETTINGS_H
#define JGR_SETTINGS_H

/* the stage ids, as get_stage_id returns them, that index
 * game_settings.progress */
enum MissionProgress {
    PROGRESS_INTRO,
    PROGRESS_SHIBUYA_1,
    PROGRESS_SHIBUYA_2,
    PROGRESS_SHIBUYA_3,
    PROGRESS_SHIBUYA_4,
    PROGRESS_KOGANE_1,
    PROGRESS_KOGANE_2,
    PROGRESS_KOGANE_3,
    PROGRESS_KOGANE_4,
    PROGRESS_BENTEN_1,
    PROGRESS_BENTEN_2,
    PROGRESS_BENTEN_3,
    PROGRESS_BENTEN_4,
    PROGRESS_BENTEN_5,
    PROGRESS_PIRANHA,
    PROGRESS_COMBO_AND_CUBE,
    PROGRESS_GARAM,
    PROGRESS_POTS,
    PROGRESS_SLATE,
    PROGRESS_MEW,
    PROGRESS_YOYO,
    PROGRESS_FINAL,
    PROGRESS_BANTAM,
    PROGRESS_GRIND_SQUARE = 27
};

/* a skater's entry of game_settings.characters. the garage offers a
 * challenge against a SKATER_CHALLENGER, and the player can choose a
 * SKATER_AVAILABLE */
enum { SKATER_LOCKED, SKATER_AVAILABLE, SKATER_CHALLENGER };

#define GARAGE_SKATERS 15
enum { PROGRESS_SLOTS = 32 };
enum { MISSION_UNCLEARED, MISSION_CLEARED };

/* the story route, game_settings.story_route: which of PROGRESS_KOGANE_1 and
 * PROGRESS_BENTEN_1 was cleared first. it is STORY_NO_ROUTE before either,
 * and again once PROGRESS_FINAL is cleared */
enum { STORY_NO_ROUTE, STORY_KOGANE_FIRST, STORY_BENTEN_FIRST };

/* the districts game_settings.records and completion keep, in StageGroup's
 * order without STAGE_FINAL. from DISTRICT_BANTAM on, a district's value is
 * its group's less 1 */
enum RecordDistrict {
    DISTRICT_SHIBUYA,
    DISTRICT_KOGANE,
    DISTRICT_BENTEN,
    DISTRICT_BANTAM,
    DISTRICT_GRIND_SQUARE,
    DISTRICTS
};

enum {
    RECORD_STORY,
    RECORD_CRUSH,
    RECORD_TECHNIQUE,
    RECORD_GRAFFITI,
    RECORD_PAGES_PER_DISTRICT
};

#define RECORD_DISTRICT(page) ((page) / RECORD_PAGES_PER_DISTRICT)
#define RECORD_KIND(page) ((page) % RECORD_PAGES_PER_DISTRICT)
#define STORY_PAGE(district) ((district) * RECORD_PAGES_PER_DISTRICT)

/* a record. on a RECORD_CRUSH page, score is a time in hundredths of a
 * second */
typedef struct {
    int score;
    unsigned char rank, skater, stage, reserved;
} ScoreEntry;

enum {
    RECORD_PAGES = DISTRICTS * RECORD_PAGES_PER_DISTRICT,
    RECORDS_PER_PAGE = 5,
    RECORD_RANKS = 6
};

#if (defined(JGR_EU) || defined(JGR_JP)) && !defined(NONMATCHING)
#define JGR_SETTINGS_TEXTURE
/* De La and the European release keep game_settings in a texture too.
 * read_settings_texture copies the texture over game_settings, all but
 * sound_balance, and in De La sound_mode too. it allocates a buffer for that.
 * write_settings_texture fills the buffer from game_settings, loads it into
 * the texture and frees it. so each write needs a read first.
 * init_settings_texture zeroes the texture. settings_loaded is 1 once it has
 * made the texture */
extern int settings_loaded;
void init_settings_texture(void);
void read_settings_texture(void);
void write_settings_texture(void);
#endif

#if defined(JGR_JP)
enum { SETTINGS_SIGNATURE = 0x01312d65 };
#elif defined(JGR_EU)
enum { SETTINGS_SIGNATURE = 0x00a96716 };
#else
enum { SETTINGS_SIGNATURE = 0x018da67f };
#endif

/* the system file's payload is game_settings' first SETTINGS_BYTES,
 * shuffled, then the SHUFFLE_BYTES of key that undo it. GameSettings ends
 * with room for the key, so it holds a whole payload */
enum { SETTINGS_BYTES = 1000, SHUFFLE_BYTES = 8 };
enum { GRAFFITI_PER_SIZE = 34 };

typedef struct {
    unsigned signature;
    float sound_balance;
    int story_clear_count;
    ScoreEntry records[RECORD_PAGES][RECORDS_PER_PAGE];
    unsigned char characters[GARAGE_SKATERS];
    unsigned char progress[PROGRESS_SLOTS];
    signed char story_route; /* a STORY_ value */
    unsigned char sound_mode, vibration_disabled;
    unsigned char network_data[0x37a - 0x35e];
    unsigned char graffiti[3 * GRAFFITI_PER_SIZE];
    unsigned char completion[DISTRICTS]; /* percent */
    signed char selected_graffiti[3];
    signed char shuffle[SHUFFLE_BYTES];
} GameSettings;

extern GameSettings game_settings;

/* start game_settings' progress over for a new game. Beat becomes the one
 * skater available, and no mission is cleared. the story route, clear count,
 * records, completion and selected graffiti are reset. it clears the first 90
 * graffiti flags, then sets each graffiti size's first. with
 * JGR_SETTINGS_TEXTURE it first zeroes all of game_settings but sound_balance,
 * and De La's sound_mode. other builds keep game_settings' other fields. De
 * La's original then rereads the login ID into network_data, unless
 * skip_network_settings is set or ntInfInit fails. mode is unread */
/* @bug the graffiti flags number 102. without JGR_SETTINGS_TEXTURE, the last
 * 12 keep their values */
void reset_game_progress(int mode);

#endif
