#ifndef JGR_GAME_H
#define JGR_GAME_H

/* setting tray_open or exit_requested ends the game. main stops before its
 * next frame, skips any browser handoff and exits to the boot ROM. main sets
 * tray_open when the drive reports its tray open */
extern int tray_open;
extern int exit_requested;
/* nonzero once game_init has returned */
extern int game_initialized;
/* while zero, game_frame skips its draw pass and main doesn't flip the frame
 * buffer */
extern int display_enabled;
/* the console's language codes, as syCfgGetLanguage gives them */
enum Language {
    LANGUAGE_JAPANESE,
    LANGUAGE_ENGLISH,
    LANGUAGE_GERMAN,
    LANGUAGE_FRENCH,
    LANGUAGE_SPANISH,
    LANGUAGE_ITALIAN
};
/* the game's language, which game_init sets. the US game is always English.
 * the others take the console's language. Italian becomes English, as does any
 * code outside the enum. the European games make Japanese English too */
extern int language;

/* a Ninja matrix stack's capacity in 4x4 matrices, counting the base matrix
 * that njInitMatrix sets */
enum { MATRIX_STACK_DEPTH = 32 };
extern float matrix_stack[MATRIX_STACK_DEPTH][4][4];

void game_init(void);
/* it always returns 0. main would end its loop on a negative result */
int game_frame(void);
/* run game_shutdown, then sbExitSystem */
void game_finish(void);
void game_shutdown(void);
void init_passport(void);
/* whether the console's flash held network settings when init_passport ran */
int passport_available(void);
void request_passport(void);
int passport_requested(void);
int render_enabled(void);

/* store a startup mode that nothing reads */
void start_game(void);

#endif
