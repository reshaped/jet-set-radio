#pragma opt_strength_reduction off
#pragma opt_propagation off
#include "runtime.h"
#include "save/scene.h"
#include "text/text.h"
#include "game.h"
#ifdef JGR_JP
#include "hud/digits.h"
#endif

/* the prompts of card_messages, in its order */
enum CardPrompt {
    PROMPT_REQUIRED_BLOCKS,
    PROMPT_CHOOSE_SLOT,
    PROMPT_NO_SPACE,
    PROMPT_SAVING,
    PROMPT_SAVE_FAILED,
    PROMPT_CONFIRM_SAVE,
    PROMPT_NO_PROGRAM_SPACE,
    PROMPT_NO_SAVE_FILE,
    PROMPT_LOADING,
    PROMPT_LOAD_FAILED,
    PROMPT_SAVED,
    PROMPT_LOADED,
    PROMPT_OTHER_PROGRAM,
    PROMPT_CONFIRM_LOAD,
    PROMPT_BAD_SIGNATURE
};

/* the lines in each prompt, and the pixels from one line's top to the
 * next's */
enum { PROMPT_LINES = 4, PROMPT_LINE_HEIGHT = 20 };
/* where a prompt's first line starts on the screen, in pixels */
enum { PROMPT_X = 81, PROMPT_Y = 326 };
/* a prompt's text color, a red near black, and its depth and scale */
#define PROMPT_COLOR 0xff1e0a0a
#define PROMPT_DEPTH (-0.2F)
#define PROMPT_SCALE 0.7F

#define PROMPT_LINE(prompt, row) ((prompt) * PROMPT_LINES + (row))
#define SET_MESSAGE(prompt)                                                    \
    do {                                                                       \
        lines[0] = card_messages[PROMPT_LINE(prompt, 0)];                      \
        lines[1] = card_messages[PROMPT_LINE(prompt, 1)];                      \
        lines[2] = card_messages[PROMPT_LINE(prompt, 2)];                      \
        lines[3] = card_messages[PROMPT_LINE(prompt, 3)];                      \
    } while (0)

/* draw the PROMPT_LINES strings of lines in text font 1. the first starts at x
 * and y, and each next one PROMPT_LINE_HEIGHT pixels lower. then it sets text
 * font 0. i is the caller's counter. the loop steps a byte offset into lines
 * and the row together, as the original does. row starts at
 * y + (offset + i) * 4. that is y, since offset and i start at 0 */
#define DRAW_MESSAGE(lines, x, y, i)                                           \
    do {                                                                       \
        set_text_font(1);                                                      \
        (i) = 0;                                                               \
        if ((i) < PROMPT_LINES) {                                              \
            int offset, row;                                                   \
            offset = (i) * sizeof(*(lines));                                   \
            row = (y) + ((offset + (i)) * 4);                                  \
            do {                                                               \
                draw_scaled_color_text(                                        \
                    (x), row, PROMPT_DEPTH,                                    \
                    *(const char **)((char *)(lines) + offset), PROMPT_COLOR,  \
                    PROMPT_SCALE);                                             \
                offset += sizeof(*(lines));                                    \
                row += PROMPT_LINE_HEIGHT;                                     \
            } while (++(i) < PROMPT_LINES);                                    \
        }                                                                      \
        set_text_font(0);                                                      \
    } while (0)

static inline const char **prompt_text(void)
{
    const char ***ptr = &card_messages;
    return *ptr;
}

static inline int active_file_size(void)
{
    switch (save_work.active) {
    case GRAFFITI_SMALL:
        return save_file_size(small_files);
    case GRAFFITI_LARGE:
        return save_file_size(large_files);
    case GRAFFITI_XLARGE:
        return save_file_size(xlarge_files);
    default:
        return save_file_size(system_files);
    }
}

#ifndef NONMATCHING
static inline void count_blocks(SaveTask *save, int size)
{
    if ((int)fabsf(size) % VMU_BLOCK == 0) {
        save->blocks_needed = (int)(fabsf(size) / (float)VMU_BLOCK);
    } else {
        save->blocks_needed = (int)(fabsf(size) / (float)VMU_BLOCK) + 1;
    }
}
#endif

static inline void format_block_message(const char **lines, char *formatted,
                                        char *count)
{
    sprintf(formatted, card_messages[PROMPT_LINE(PROMPT_REQUIRED_BLOCKS, 2)],
            count);
    lines[2] = formatted;
    {
        const char **text = prompt_text();
        lines[3] = text[PROMPT_LINE(PROMPT_REQUIRED_BLOCKS, 3)];
    }
}

void draw_save_message(SaveTask *save)
{
    const char *lines[PROMPT_LINES];
    char formatted[64], program[16], count[8];
    int i, x = PROMPT_X, y = PROMPT_Y, size;

    if ((save->slots[0] == EMPTY || save->slots[0] == UNAVAILABLE) &&
        (save->slots[1] == EMPTY || save->slots[1] == UNAVAILABLE)) {
        size = active_file_size();
#ifdef NONMATCHING
        if (size <= 0) {
            SET_MESSAGE(PROMPT_SAVE_FAILED);
        } else
#endif
        {
#ifdef NONMATCHING
            save->blocks_needed = (size + VMU_BLOCK - 1) / VMU_BLOCK;
#else
            count_blocks(save, size);
#endif
            lines[0] = card_messages[PROMPT_LINE(PROMPT_REQUIRED_BLOCKS, 0)];
            lines[1] = card_messages[PROMPT_LINE(PROMPT_REQUIRED_BLOCKS, 1)];
#ifdef JGR_JP
            if (language == LANGUAGE_JAPANESE) {
                format_fullwidth(save->blocks_needed, count);
                format_block_message(lines, formatted, count);
            } else if (language == LANGUAGE_FRENCH) {
                lines[2] =
                    card_messages[PROMPT_LINE(PROMPT_REQUIRED_BLOCKS, 2)];
                sprintf(count, save_names.number_format, save->blocks_needed);
                sprintf(formatted,
                        card_messages[PROMPT_LINE(PROMPT_REQUIRED_BLOCKS, 3)],
                        count);
                lines[3] = formatted;
            } else {
                sprintf(count, save_names.number_format, save->blocks_needed);
                format_block_message(lines, formatted, count);
            }
#else
            if (language != LANGUAGE_FRENCH) {
                sprintf(count, save_names.number_format, save->blocks_needed);
                format_block_message(lines, formatted, count);
            } else {
                lines[2] =
                    card_messages[PROMPT_LINE(PROMPT_REQUIRED_BLOCKS, 2)];
                sprintf(count, save_names.number_format, save->blocks_needed);
                sprintf(formatted,
                        card_messages[PROMPT_LINE(PROMPT_REQUIRED_BLOCKS, 3)],
                        count);
                lines[3] = formatted;
            }
#endif
        }
    } else if (save->state == CARD_WAIT_TRANSFER ||
               save->state == SAVE_WAIT_PROGRAM ||
#ifdef NONMATCHING
               save->state == SAVE_WAIT_ATTR ||
#endif
               save->state == SAVE_WAIT_DEFRAG) {
        SET_MESSAGE(PROMPT_SAVING);
    } else if (save->state == CARD_CONFIRM) {
        SET_MESSAGE(PROMPT_CONFIRM_SAVE);
    } else if (save->message == CARD_NO_SPACE) {
#ifdef JGR_JP
#ifndef NONMATCHING
        size = active_file_size();
        count_blocks(save, size);
#endif
        if (language == LANGUAGE_JAPANESE) {
            lines[0] = card_messages[PROMPT_LINE(PROMPT_NO_SPACE, 0)];
            format_fullwidth(save->blocks_needed, count);
            sprintf(formatted, card_messages[PROMPT_LINE(PROMPT_NO_SPACE, 1)],
                    count);
            lines[1] = formatted;
        } else if (language == LANGUAGE_GERMAN) {
            lines[0] = card_messages[PROMPT_LINE(PROMPT_NO_SPACE, 0)];
            sprintf(count, save_names.number_format, save->blocks_needed);
            sprintf(formatted, card_messages[PROMPT_LINE(PROMPT_NO_SPACE, 1)],
                    count);
            lines[1] = formatted;
        } else {
            sprintf(count, save_names.number_format, save->blocks_needed);
            {
                const char ***text = &card_messages;
                sprintf(formatted, (*text)[PROMPT_LINE(PROMPT_NO_SPACE, 0)],
                        count);
            }
            lines[0] = formatted;
            {
                const char **text = prompt_text();
                lines[1] = text[PROMPT_LINE(PROMPT_NO_SPACE, 1)];
            }
        }
#else
        lines[1] = card_messages[PROMPT_LINE(PROMPT_NO_SPACE, 1)];
        lines[0] = card_messages[PROMPT_LINE(PROMPT_NO_SPACE, 0)];
#endif
        lines[2] = card_messages[PROMPT_LINE(PROMPT_NO_SPACE, 2)];
        lines[3] = card_messages[PROMPT_LINE(PROMPT_NO_SPACE, 3)];
    } else if (save->message == CARD_IO_ERROR) {
        SET_MESSAGE(PROMPT_SAVE_FAILED);
    } else if (save->message == CARD_NO_PROGRAM_SPACE) {
        SET_MESSAGE(PROMPT_NO_PROGRAM_SPACE);
    } else if (save->message == CARD_OTHER_PROGRAM) {
        lines[0] = card_messages[PROMPT_LINE(PROMPT_OTHER_PROGRAM, 0)];
#ifdef JGR_JP
        if (language == LANGUAGE_JAPANESE) {
            lines[1] = card_messages[PROMPT_LINE(PROMPT_OTHER_PROGRAM, 1)];
        } else
#endif
        {
#ifdef NONMATCHING
            if (selected_drive(save) < 0 ||
                card_find_exec_file(selected_drive(save), program)) {
#else
            if (buFindExecFile(selected_drive(save), program)) {
#endif
                __strcpy(program, save_names.unnamed_program);
            }
            sprintf(formatted,
                    card_messages[PROMPT_LINE(PROMPT_OTHER_PROGRAM, 1)],
                    program);
            lines[1] = formatted;
        }
        {
            const char **text = prompt_text();
            lines[2] = text[PROMPT_LINE(PROMPT_OTHER_PROGRAM, 2)];
            lines[3] = text[PROMPT_LINE(PROMPT_OTHER_PROGRAM, 3)];
        }
    } else if (save->state == CARD_CHOOSE_SLOT) {
        SET_MESSAGE(PROMPT_CHOOSE_SLOT);
    } else if (save->state == SAVE_SHOW_RESULT) {
        SET_MESSAGE(PROMPT_SAVED);
    } else {
        return;
    }

    DRAW_MESSAGE(lines, x, y, i);
}

void draw_load_message(SaveTask *save)
{
    const char *lines[PROMPT_LINES];
    int i, x = PROMPT_X, y = PROMPT_Y;

#ifdef JGR_JP
    if (save->slots[0] == EMPTY && save->slots[1] == EMPTY) {
        SET_MESSAGE(PROMPT_NO_SAVE_FILE);
    } else if (save->message == CARD_BAD_SIGNATURE ||
               (save->slots[0] != SELECTED && save->slots[1] != SELECTED)) {
#else
    if ((save->slots[0] == UNAVAILABLE || save->slots[0] == EMPTY) &&
        (save->slots[1] == UNAVAILABLE || save->slots[1] == EMPTY)) {
        SET_MESSAGE(PROMPT_NO_SAVE_FILE);
    } else if (save->message == CARD_BAD_SIGNATURE) {
#endif
        SET_MESSAGE(PROMPT_BAD_SIGNATURE);
    } else if (save->state == CARD_WAIT_TRANSFER ||
               save->state == LOAD_NEXT_GRAFFITI ||
               save->state == LOAD_WAIT_GRAFFITI) {
        SET_MESSAGE(PROMPT_LOADING);
    } else if (save->state == CARD_CONFIRM) {
        SET_MESSAGE(PROMPT_CONFIRM_LOAD);
    } else if (save->message == CARD_IO_ERROR) {
        SET_MESSAGE(PROMPT_LOAD_FAILED);
    } else if (save->state == CARD_CHOOSE_SLOT) {
        SET_MESSAGE(PROMPT_CHOOSE_SLOT);
    } else if (save->state == LOAD_SHOW_RESULT) {
        SET_MESSAGE(PROMPT_LOADED);
    } else {
        return;
    }

    DRAW_MESSAGE(lines, x, y, i);
}

/* the cases are the save dialog's states. a load state past CARD_LEAVE shares
 * its number with a save state. so a load refuses a reset in LOAD_SHOW_ERROR,
 * LOAD_NEXT_GRAFFITI, LOAD_CHECK_NETWORK and LOAD_WAIT_NETWORK, and allows one
 * in LOAD_WAIT_GRAFFITI */
int can_leave_card_menu(void)
{
    SaveTask *save = (SaveTask *)find_task(TASK_SAVE_DIALOG);
    if (!save) {
        return 1;
    }
    switch (save->state) {
    case CARD_BEGIN_TRANSFER:
    case CARD_WAIT_TRANSFER:
    case SAVE_CHECK_FILE:
    case SAVE_CHECK_SPACE:
    case SAVE_WAIT_PROGRAM:
    case SAVE_WAIT_DEFRAG:
    case SAVE_CHECK_NETWORK:
    case SAVE_WAIT_NETWORK:
#ifdef NONMATCHING
    case SAVE_WAIT_ATTR:
#endif
        return 0;
    }
    return 1;
}
