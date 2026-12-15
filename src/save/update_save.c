#pragma opt_common_subs off
#include "task/scene.h"
#include "input/input.h"
#include "archives/buffers.h"
#include "save/menu_input.h"
#include "save/compare_names.h"

/* the state a save goes on to once the card has room and any overwrite is
 * confirmed. De La skips SAVE_CHECK_NETWORK and its read of the card's
 * network file */
#ifdef JGR_JP
enum { SAVE_TRANSFER_START = CARD_BEGIN_TRANSFER };
#else
enum { SAVE_TRANSFER_START = SAVE_CHECK_NETWORK };
#endif

static void *write_buffer;
static int save_stick_angle;
static float save_stick_length;
#ifdef NONMATCHING
static int write_buffer_drive = -1;
static int defrag_buffer_drive = -1;
static void *pending_net_buf;
static unsigned pending_net_bytes;
static int pending_net_drive = -1;
#endif

#ifdef NONMATCHING
void release_save_transfer_buffers(void)
{
    if (write_buffer && card_retire_buffer(write_buffer_drive, write_buffer)) {
        write_buffer = 0;
        write_buffer_drive = -1;
    }
    if (defrag_buffer &&
        card_retire_buffer(defrag_buffer_drive, defrag_buffer)) {
        defrag_buffer = 0;
        defrag_buffer_drive = -1;
    }
    if (pending_net_buf &&
        card_retire_buffer(pending_net_drive, pending_net_buf)) {
        pending_net_buf = 0;
        pending_net_bytes = 0;
        pending_net_drive = -1;
    }
    card_reap_idle_buffers();
}
#endif

static inline void save_failure(SaveTask *save, int state)
{
    save->timer = 0;
    set_lcd_mode(LCD_ERROR);
    save->state = state;
    save->message = CARD_IO_ERROR;
}

void update_save(SaveTask *save)
{
#ifndef JGR_JP
    char program[16];
    int existing_blocks;
#endif
    int result, write_error;
    int available_bytes, status, blocks;
#ifdef NONMATCHING
    int drive = selected_drive(save);
#else
    Card *card = get_card(selected_drive(save));
#endif
    int angle = sticks[0].angle;
    float length = sticks[0].length;
    int previous = previous_scene();

#ifdef NONMATCHING
    card_reap_idle_buffers();
#endif
    switch (save->state) {
    case CARD_OPENING:
        check_slots(save);
        break;
    case SAVE_SHOW_ERROR:
        check_slots(save);
        if ((buttons[0].pressed & PAD_A) || (buttons[0].pressed & PAD_B)) {
            save->message = CARD_NO_MESSAGE;
            save->state = CARD_CHOOSE_SLOT;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        }
#ifdef JGR_JP
        else if (save->slots[0] == EMPTY && save->slots[1] == EMPTY) {
            save->message = CARD_NO_MESSAGE;
            save->state = CARD_CHOOSE_SLOT;
        }
#endif
        break;
    case SAVE_CHECK_FILE:
#ifdef NONMATCHING
        if (drive < 0 || !card_is_ready(drive)) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        switch (save_work.active) {
        case GRAFFITI_SMALL:
            status = card_get_file_info(drive, save_names.files[SAVE_SMALL],
                                        &save->existing);
            break;
        case GRAFFITI_LARGE:
            status = card_get_file_info(drive, save_names.files[SAVE_LARGE],
                                        &save->existing);
            break;
        case GRAFFITI_XLARGE:
            status = card_get_file_info(drive, save_names.files[SAVE_XLARGE],
                                        &save->existing);
            break;
        default:
            status = card_get_file_info(drive, save_names.files[SAVE_SYSTEM],
                                        &save->existing);
            break;
        }
#else
        if (!buIsReady(selected_drive(save))) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        switch (save_work.active) {
        case GRAFFITI_SMALL:
            status =
                buGetFileInfo(selected_drive(save),
                              save_names.files[SAVE_SMALL], &save->existing);
            break;
        case GRAFFITI_LARGE:
            status =
                buGetFileInfo(selected_drive(save),
                              save_names.files[SAVE_LARGE], &save->existing);
            break;
        case GRAFFITI_XLARGE:
            status =
                buGetFileInfo(selected_drive(save),
                              save_names.files[SAVE_XLARGE], &save->existing);
            break;
        default:
            status =
                buGetFileInfo(selected_drive(save),
                              save_names.files[SAVE_SYSTEM], &save->existing);
            break;
        }
#endif
        switch (status) {
        case VMU_OK:
            save->existing_size = save->existing.blocks * VMU_BLOCK;
            save->state = SAVE_CHECK_SPACE;
            break;
        case VMU_FILE_NOT_FOUND:
            save->existing_size = 0;
            save->state = SAVE_CHECK_SPACE;
            break;
        case VMU_UNFORMATTED:
            save->state = SAVE_SHOW_ERROR;
            save->message = CARD_IO_ERROR;
            break;
#ifdef NONMATCHING
        case VMU_BUSY:
            /* the state stays, so the next tick asks again */
            break;
        default:
            save_failure(save, SAVE_SHOW_ERROR);
            break;
#endif
        }
        break;
    case SAVE_CHECK_SPACE:
#ifdef NONMATCHING
        if (drive < 0 || !card_is_ready(drive)) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        blocks = card_get_disk_free(drive, VMU_NORMAL_FILE);
        if (blocks < 0) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        available_bytes = blocks * VMU_BLOCK + save->existing_size;
#else
        if (!buIsReady(selected_drive(save))) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        available_bytes =
            buGetDiskFree(selected_drive(save), VMU_NORMAL_FILE) * VMU_BLOCK +
            save->existing_size;
#endif
        switch (save_work.active) {
        case GRAFFITI_SMALL:
#ifdef NONMATCHING
            status = save_file_size(small_files);
#else
            available_bytes -= save_file_size(small_files);
#endif
            break;
        case GRAFFITI_LARGE:
#ifdef NONMATCHING
            status = save_file_size(large_files);
#else
            available_bytes -= save_file_size(large_files);
#endif
            break;
        case GRAFFITI_XLARGE:
#ifdef NONMATCHING
            status = save_file_size(xlarge_files);
#else
            available_bytes -= save_file_size(xlarge_files);
#endif
            break;
        default:
#ifdef NONMATCHING
            status = save_file_size(system_files);
#else
            available_bytes -= save_file_size(system_files);
#endif
            break;
        }
#ifdef NONMATCHING
        if (status <= 0) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        available_bytes -= status;
#endif
        if (available_bytes >= 0) {
            if (!save->existing_size) {
                save->state = SAVE_TRANSFER_START;
            } else {
                save->confirm_choice = CARD_YES;
                save->state = CARD_CONFIRM;
            }
        } else {
            if ((int)fabsf((float)available_bytes) % VMU_BLOCK == 0) {
                save->blocks_needed =
                    (int)(fabsf((float)available_bytes) / (float)VMU_BLOCK);
            } else {
                save->blocks_needed =
                    (int)(fabsf((float)available_bytes) / (float)VMU_BLOCK) + 1;
            }
            save->state = SAVE_SHOW_ERROR;
            save->message = CARD_NO_SPACE;
        }
        break;
    case CARD_CHOOSE_SLOT:
        check_slots(save);
        if (buttons[0].pressed & PAD_START) {
            set_lcd_mode(LCD_DEFAULT);
            save->state = CARD_LEAVE;
#ifdef JGR_JP
            save_skipped = 1;
#endif
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            break;
        }
        if (find_task(TASK_SAVE_MENU) && (buttons[0].pressed & PAD_B)) {
            set_lcd_mode(LCD_DEFAULT);
            save->state = CARD_LEAVE;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            break;
        }
        if ((buttons[0].pressed & PAD_A) &&
            (save->slots[0] == SELECTED || save->slots[1] == SELECTED)) {
            save->state = SAVE_CHECK_FILE;
            save->frame = 0;
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        }
        /* focus stays 0, as init_save sets it. so neither switch below runs
         * its case 1, which steps alternate_index */
        if (MENU_RIGHT(angle, length, save_stick_angle, save_stick_length)) {
            switch (save->focus) {
            case 0:
                switch_slot(save);
                break;
            case 1:
                if (--save->alternate_index < 0) {
                    save->alternate_index = 2;
                }
                PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
                break;
            }
            break;
        }
        if (MENU_LEFT(angle, length, save_stick_angle, save_stick_length)) {
            switch (save->focus) {
            case 0:
                switch_slot(save);
                break;
            case 1:
                if (++save->alternate_index >= 3) {
                    save->alternate_index = 0;
                }
                PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
                break;
            }
        }
        break;
    case CARD_CONFIRM:
#ifdef NONMATCHING
        if (drive >= 0 && card_is_ready(drive)) {
#else
        if (buIsReady(selected_drive(save))) {
#endif
            if (buttons[0].pressed & PAD_B) {
                save->confirm_choice = CARD_NO_CHOICE;
                save->state = CARD_CHOOSE_SLOT;
                save->frame = 0;
                PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
                break;
            }
            if (buttons[0].pressed & PAD_A) {
                if (save->confirm_choice == CARD_YES) {
                    save->state = SAVE_TRANSFER_START;
                } else {
                    save->confirm_choice = CARD_NO_CHOICE;
                    save->state = CARD_CHOOSE_SLOT;
                }
                PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                break;
            }
            if (MENU_RIGHT(angle, length, save_stick_angle,
                           save_stick_length) ||
                MENU_LEFT(angle, length, save_stick_angle, save_stick_length)) {
                if (save->confirm_choice == CARD_YES) {
                    save->confirm_choice = CARD_NO;
                } else {
                    save->confirm_choice = CARD_YES;
                }
                PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
            }
        } else {
            save->state = CARD_CHOOSE_SLOT;
        }
        break;
    case SAVE_CHECK_NETWORK:
#ifdef NONMATCHING
        if (drive < 0 || !card_is_ready(drive)) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        if (save_work.active != GRAFFITI_SMALL &&
            save_work.active != GRAFFITI_LARGE &&
            save_work.active != GRAFFITI_XLARGE &&
            !game_settings.network_data[0] &&
            card_find_file(drive, save_names.files[SAVE_NET]) == 0) {
            void *buf;
            unsigned read_bytes;
            blocks = card_get_file_size(drive, save_names.files[SAVE_NET]);
            if (blocks <= 0 ||
                (unsigned)blocks > sizeof(save_work.image) / VMU_BLOCK ||
                !card_find_retirement_space()) {
                save_failure(save, SAVE_SHOW_ERROR);
                break;
            }
            read_bytes = (unsigned)blocks * VMU_BLOCK;
            if (read_bytes <
                VMU_HEADER + ICON_BYTES + sizeof(game_settings.network_data)) {
                save_failure(save, SAVE_SHOW_ERROR);
                break;
            }
            release_save_transfer_buffers();
            if (pending_net_buf) {
                save_failure(save, SAVE_SHOW_ERROR);
                break;
            }
            buf = syMalloc(read_bytes);
            if (!buf) {
                save_failure(save, SAVE_SHOW_ERROR);
                break;
            }
            if (card_load_file(drive, save_names.files[SAVE_NET], buf,
                               (unsigned)blocks) != 0) {
                syFree(buf);
                save_failure(save, SAVE_SHOW_ERROR);
                break;
            }
            pending_net_buf = buf;
            pending_net_bytes = read_bytes;
            pending_net_drive = drive;
            set_lcd_mode(LCD_SAVING);
            save->state = SAVE_WAIT_NETWORK;
        } else {
            save->state = CARD_BEGIN_TRANSFER;
        }
#else
        if (save_work.active != GRAFFITI_SMALL &&
            save_work.active != GRAFFITI_LARGE &&
            save_work.active != GRAFFITI_XLARGE &&
            !game_settings.network_data[0] &&
            !buIsExistFile(selected_drive(save), save_names.files[SAVE_NET])) {
            blocks =
                buGetFileSize(selected_drive(save), save_names.files[SAVE_NET]);
            buLoadFile(selected_drive(save), save_names.files[SAVE_NET],
                       save_work.image, blocks);
            set_lcd_mode(LCD_SAVING);
            save->state = SAVE_WAIT_NETWORK;
        } else {
            save->state = CARD_BEGIN_TRANSFER;
        }
#endif
        break;
    case SAVE_WAIT_NETWORK:
#ifdef NONMATCHING
        if (drive < 0 || !card_is_ready(drive)) {
            release_save_transfer_buffers();
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        if (!card_stat(drive)) {
            void *payload;
            unsigned payload_size;
            if (card_get_last_error(drive) != 0 || !pending_net_buf ||
                !validate_backup_payload(pending_net_buf, pending_net_bytes,
                                         sizeof(game_settings.network_data),
                                         &payload, &payload_size)) {
                release_save_transfer_buffers();
                save_failure(save, SAVE_SHOW_ERROR);
                break;
            }
            njMemCopy(game_settings.network_data, payload,
                      sizeof(game_settings.network_data));
            release_save_transfer_buffers();
            save->state = CARD_BEGIN_TRANSFER;
        }
#else
        /* @bug the original never checks the network file's read.
         * SAVE_CHECK_NETWORK drops buLoadFile's result, and this state never
         * asks buGetLastError. so after a failed read, network_data takes
         * what save_work.image held */
        if (!buIsReady(selected_drive(save))) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        if (!buStat(selected_drive(save))) {
#ifdef JGR_SETTINGS_TEXTURE
            read_settings_texture();
#endif
            {
                unsigned char *dest = game_settings.network_data;
                njMemCopy(dest, save_work.image + VMU_HEADER + ICON_BYTES,
                          sizeof(game_settings.network_data));
            }
#ifdef JGR_SETTINGS_TEXTURE
            write_settings_texture();
#endif
            save->state = CARD_BEGIN_TRANSFER;
        }
#endif
        break;
    case CARD_BEGIN_TRANSFER:
#ifdef NONMATCHING
        if (drive < 0 || !card_is_ready(drive)) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        if (!get_card(drive)->mounted) {
            break;
        }
        release_save_transfer_buffers();
        if (write_buffer || defrag_buffer || !card_find_retirement_space()) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        set_lcd_mode(LCD_SAVING);
        save->state = CARD_WAIT_TRANSFER;
        save->write_program = 0;
        if (save_work.active == GRAFFITI_SMALL) {
            write_buffer = start_save(drive, small_files, &result);
            write_buffer_drive = write_buffer ? drive : -1;
            if (!write_buffer || result) {
                save_failure(save, SAVE_SHOW_RESULT);
            }
        } else if (save_work.active == GRAFFITI_LARGE) {
            write_buffer = start_save(drive, large_files, &result);
            write_buffer_drive = write_buffer ? drive : -1;
            if (!write_buffer || result) {
                save_failure(save, SAVE_SHOW_RESULT);
            }
        } else if (save_work.active == GRAFFITI_XLARGE) {
            write_buffer = start_save(drive, xlarge_files, &result);
            write_buffer_drive = write_buffer ? drive : -1;
            if (!write_buffer || result) {
                save_failure(save, SAVE_SHOW_RESULT);
            }
        } else {
#ifndef JGR_JP
            result = card_find_exec_file(drive, program);
            blocks = card_get_disk_free(drive, VMU_NORMAL_FILE);
            if (blocks < 0) {
                save_failure(save, SAVE_SHOW_ERROR);
                break;
            }
            if (result == VMU_FILE_NOT_FOUND) {
                existing_blocks = save->existing_size / VMU_BLOCK;
                if (blocks >=
                    SYSTEM_BLOCKS + PROGRAM_BLOCKS - existing_blocks) {
                    defrag_buffer = syMalloc(VMU_BLOCK);
                    if (!defrag_buffer) {
                        save_failure(save, SAVE_SHOW_RESULT);
                        break;
                    }
                    result = card_defrag_disk(drive, defrag_buffer);
                    if (result) {
                        syFree(defrag_buffer);
                        defrag_buffer = 0;
                        save_failure(save, SAVE_SHOW_RESULT);
                        break;
                    }
                    defrag_buffer_drive = drive;
                    save->write_program = 1;
                    save->state = SAVE_WAIT_DEFRAG;
                    break;
                }
                save->message = CARD_NO_PROGRAM_SPACE;
            } else if (!result) {
                if (compare_names(program, save_names.files[SAVE_VM])) {
                    save->message = CARD_OTHER_PROGRAM;
                }
            }
#endif
            write_buffer = start_save(drive, system_files, &result);
            write_buffer_drive = write_buffer ? drive : -1;
            if (!write_buffer || result) {
                save_failure(save, SAVE_SHOW_RESULT);
            }
        }
#else
        if (!buIsReady(selected_drive(save))) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        if (!card->mounted) {
            break;
        }
        set_lcd_mode(LCD_SAVING);
        save->state = CARD_WAIT_TRANSFER;
        save->write_program = 0;
        if (save_work.active == GRAFFITI_SMALL) {
            write_buffer =
                start_save(selected_drive(save), small_files, &result);
        } else if (save_work.active == GRAFFITI_LARGE) {
            write_buffer =
                start_save(selected_drive(save), large_files, &result);
        } else if (save_work.active == GRAFFITI_XLARGE) {
            write_buffer =
                start_save(selected_drive(save), xlarge_files, &result);
        } else {
#ifndef JGR_JP
            result = buFindExecFile(selected_drive(save), program);
            blocks = buGetDiskFree(selected_drive(save), VMU_NORMAL_FILE);
            if (result == VMU_FILE_NOT_FOUND) {
                existing_blocks = save->existing_size / VMU_BLOCK;
                if (blocks >=
                    SYSTEM_BLOCKS + PROGRAM_BLOCKS - existing_blocks) {
                    save->write_program = 1;
                    save->state = SAVE_WAIT_DEFRAG;
                    defrag_buffer = syMalloc(VMU_BLOCK);
                    result = buDefragDisk(selected_drive(save), defrag_buffer);
                    if (result) {
                        save_failure(save, SAVE_SHOW_RESULT);
                        syFree(defrag_buffer);
                    }
                    break;
                }
                if (blocks >= SYSTEM_BLOCKS - existing_blocks) {
                    /* @bug program is uninitialized here: buFindExecFile
                     * fills it only when it finds an executable. so whether
                     * the message is CARD_NO_PROGRAM_SPACE rests on whatever
                     * bytes program holds */
                    if (compare_names(program, save_names.files[SAVE_VM])) {
                        save->message = CARD_NO_PROGRAM_SPACE;
                    }
                } else {
                    save->message = CARD_NO_PROGRAM_SPACE;
                }
            } else if (!result) {
                if (compare_names(program, save_names.files[SAVE_VM])) {
                    save->message = CARD_OTHER_PROGRAM;
                }
            }
#endif
#ifdef JGR_SETTINGS_TEXTURE
            read_settings_texture();
#endif
            write_buffer =
                start_save(selected_drive(save), system_files, &result);
#ifdef JGR_SETTINGS_TEXTURE
            write_settings_texture();
#endif
#ifndef JGR_JP
            if (result) {
                save_failure(save, SAVE_SHOW_RESULT);
            }
#endif
        }
#endif
        break;
    case SAVE_WAIT_DEFRAG:
#ifdef NONMATCHING
        if (drive < 0 || !card_is_ready(drive)) {
            release_save_transfer_buffers();
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        if (card_stat(drive)) {
            break;
        }
        if (defrag_buffer) {
            syFree(defrag_buffer);
            defrag_buffer = 0;
            defrag_buffer_drive = -1;
        }
        if (card_get_last_error(drive) != 0) {
            save_failure(save, SAVE_SHOW_RESULT);
            break;
        }
        set_lcd_mode(LCD_SAVING);
        save->state = CARD_WAIT_TRANSFER;
        write_buffer = start_save(drive, system_files, &write_error);
        write_buffer_drive = write_buffer ? drive : -1;
        if (!write_buffer || write_error) {
            save_failure(save, SAVE_SHOW_RESULT);
        }
#else
        if (!buIsReady(selected_drive(save))) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        if (buStat(selected_drive(save))) {
            break;
        }
        set_lcd_mode(LCD_SAVING);
        save->state = CARD_WAIT_TRANSFER;
        syFree(defrag_buffer);
#ifdef JGR_JP
        read_settings_texture();
#endif
        write_buffer =
            start_save(selected_drive(save), system_files, &write_error);
#ifdef JGR_JP
        write_settings_texture();
#endif
        if (write_error) {
            save_failure(save, SAVE_SHOW_RESULT);
        }
#endif
        break;
    case CARD_WAIT_TRANSFER:
#ifdef NONMATCHING
        if (drive < 0 || !card_is_ready(drive)) {
            release_save_transfer_buffers();
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        if (card_stat(drive)) {
            break;
        }
        if (write_buffer) {
            syFree(write_buffer);
            write_buffer = 0;
            write_buffer_drive = -1;
        }
        if (card_get_last_error(drive) != 0) {
            save_failure(save, SAVE_SHOW_RESULT);
            break;
        }
        if (save->write_program == 1) {
            if (write_card_program(drive, save_names.files[SAVE_VM],
                                   vmu_program, PROGRAM_BLOCKS) != 0) {
                save_failure(save, SAVE_SHOW_RESULT);
                break;
            }
            save->state = SAVE_WAIT_PROGRAM;
        } else {
            save->timer = 0;
            set_lcd_mode(LCD_SUCCESS);
            save->state = SAVE_SHOW_RESULT;
        }
#else
        /* @bug the original never asks buGetLastError how the file's write
         * ended. so a write that fails on the card goes on as one that
         * succeeded. a write that write_card refuses does too.
         * CARD_BEGIN_TRANSFER reads start_save's result only for the system
         * file, and not in De La */
        if (!buIsReady(selected_drive(save))) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        if (buStat(selected_drive(save))) {
            break;
        }
        syFree(write_buffer);
        if (save->write_program == 1) {
            write_card_program(selected_drive(save), save_names.files[SAVE_VM],
                               vmu_program, PROGRAM_BLOCKS);
            save->state = SAVE_WAIT_PROGRAM;
        } else {
            set_lcd_mode(LCD_SUCCESS);
            save->state = SAVE_SHOW_RESULT;
        }
#endif
        break;
    case SAVE_WAIT_PROGRAM:
#ifdef NONMATCHING
        if (drive < 0 || !card_is_ready(drive)) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        if (!card_stat(drive)) {
            save->timer = 0;
            if (card_get_last_error(drive)) {
                save_failure(save, SAVE_SHOW_RESULT);
            } else if (card_set_file_attr(drive, save_names.files[SAVE_VM], 0,
                                          COPY_DISABLED) != 0) {
                save_failure(save, SAVE_SHOW_RESULT);
            } else {
                save->state = SAVE_WAIT_ATTR;
            }
        }
        break;
    case SAVE_WAIT_ATTR:
        if (drive < 0 || !card_is_ready(drive)) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        if (!card_stat(drive)) {
            save->timer = 0;
            if (card_get_last_error(drive)) {
                save_failure(save, SAVE_SHOW_RESULT);
            } else {
                set_lcd_mode(LCD_SUCCESS);
                save->state = SAVE_SHOW_RESULT;
            }
        }
        break;
#else
        if (!buIsReady(selected_drive(save))) {
            save_failure(save, SAVE_SHOW_ERROR);
            break;
        }
        if (!buStat(selected_drive(save))) {
            save->timer = 0;
            if (buGetLastError(selected_drive(save))) {
                save->timer = 0;
                set_lcd_mode(LCD_ERROR);
                save->message = CARD_IO_ERROR;
            } else {
                buSetFileAttr(selected_drive(save), save_names.files[SAVE_VM],
                              0, COPY_DISABLED);
                set_lcd_mode(LCD_SUCCESS);
            }
            save->state = SAVE_SHOW_RESULT;
        }
        break;
#endif
    case SAVE_SHOW_RESULT:
        if (save->timer > CARD_RESULT_TICKS || (buttons[0].pressed & PAD_A)) {
            set_lcd_mode(LCD_DEFAULT);
            save->state = CARD_LEAVE;
        }
        ++save->timer;
        break;
    case CARD_LEAVE:
#ifdef NONMATCHING
        set_lcd_mode(LCD_DEFAULT);
#endif
        if (previous == SCENE_ENDING) {
            request_reset();
        } else {
            delete_task(&save->task);
        }
        break;
    }
    save_stick_angle = angle;
    save_stick_length = length;
    save->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(save->task.matrix));
}
