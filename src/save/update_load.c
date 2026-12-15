#pragma opt_common_subs off
#include "input/input.h"
#include "save/settings.h"
#include "player/skater.h"
#include "archives/buffers.h"
#include "menu/garage_menu.h"
#include "save/menu_input.h"
#include "task/stage.h"
#if defined(JGR_JP) && !defined(NONMATCHING)
#include "system/member_offset.h"
#endif

static int load_stick_angle;
static float load_stick_length;
#ifdef NONMATCHING
static void *pending_graffiti_buf;
static unsigned pending_graffiti_bytes;
static int pending_graffiti_slot = -1;
static int pending_graffiti_drive = -1;
static void *pending_load_buf;
static unsigned pending_load_bytes;
static int pending_load_drive = -1;
#endif

#ifdef NONMATCHING
void release_load_transfer_buffers(void)
{
    if (pending_graffiti_buf &&
        card_retire_buffer(pending_graffiti_drive, pending_graffiti_buf)) {
        pending_graffiti_buf = 0;
        pending_graffiti_bytes = 0;
        pending_graffiti_slot = -1;
        pending_graffiti_drive = -1;
    }
    if (pending_load_buf &&
        card_retire_buffer(pending_load_drive, pending_load_buf)) {
        pending_load_buf = 0;
        pending_load_bytes = 0;
        pending_load_drive = -1;
    }
    card_reap_idle_buffers();
}
#endif

static inline void load_failure(SaveTask *save)
{
    save->timer = 0;
    set_lcd_mode(LCD_ERROR);
    save->state = LOAD_SHOW_ERROR;
    save->message = CARD_IO_ERROR;
}

#ifdef NONMATCHING
static inline int load_graffiti(int drive, FileInfo *info, int kind)
{
    unsigned file_blocks, read_bytes;
    void *buf;
    if ((unsigned)save_work.active > GRAFFITI_XLARGE ||
        !card_find_retirement_space()) {
        return 0;
    }
    if (card_get_file_info(drive, save_names.files[kind], info) != 0) {
        return 0;
    }
    file_blocks = (unsigned)(info->blocks & 0xffff);
    if (file_blocks == 0 || file_blocks > sizeof(save_work.image) / VMU_BLOCK) {
        return 0;
    }
    release_load_transfer_buffers();
    if (pending_graffiti_buf) {
        return 0;
    }
    read_bytes = file_blocks * VMU_BLOCK;
    buf = syMalloc(read_bytes);
    if (!buf) {
        return 0;
    }
    if (card_load_file(drive, save_names.files[kind], buf, file_blocks) != 0) {
        syFree(buf);
        return 0;
    }
    pending_graffiti_buf = buf;
    pending_graffiti_bytes = read_bytes;
    pending_graffiti_slot = save_work.active;
    pending_graffiti_drive = drive;
    return 1;
}

static inline int load_staged_file(int drive, const char *filename,
                                   unsigned min_bytes)
{
    int file_blocks;
    unsigned read_bytes;
    void *buf;
    if (!card_find_retirement_space()) {
        return 0;
    }
    file_blocks = card_get_file_size(drive, filename);
    if (file_blocks <= 0 ||
        (unsigned)file_blocks > sizeof(save_work.image) / VMU_BLOCK) {
        return 0;
    }
    read_bytes = (unsigned)file_blocks * VMU_BLOCK;
    if (read_bytes < min_bytes) {
        return 0;
    }
    release_load_transfer_buffers();
    if (pending_load_buf) {
        return 0;
    }
    buf = syMalloc(read_bytes);
    if (!buf) {
        return 0;
    }
    if (card_load_file(drive, filename, buf, (unsigned)file_blocks) != 0) {
        syFree(buf);
        return 0;
    }
    pending_load_buf = buf;
    pending_load_bytes = read_bytes;
    pending_load_drive = drive;
    return 1;
}
#else
/* read_card writes SYSTEM_BLOCKS blocks into the new buffer, whatever the
 * file's size. the buffer holds save_file_size(files) bytes, figured from
 * save_work.sizes before it takes this file's size */
static inline void load_graffiti(SaveTask *save, FileInfo *info,
                                 SaveFile *files, int kind)
{
    save_work.graffiti[save_work.active] = syMalloc(save_file_size(files));
    buGetFileInfo(selected_drive(save), save_names.files[kind], info);
    save_work.sizes[save_work.active] = (info->blocks & 0xffff) * VMU_BLOCK;
    read_card(selected_drive(save), save_names.files[kind],
              save_work.graffiti[save_work.active]);
}
#endif

void update_load(SaveTask *save)
{
    FileInfo info;
#ifdef NONMATCHING
    int drive = selected_drive(save);
#else
    Card *card = get_card(selected_drive(save));
#endif
    GraffitiList banks = graffiti_banks;
    GraffitiList masks = graffiti_masks;
#ifdef NONMATCHING
    int size;
#else
    int size, blocks;
#endif
    int angle = sticks[0].angle;
    float length = sticks[0].length;
#if defined(JGR_JP) && !defined(NONMATCHING)
    unsigned char network_data[sizeof(game_settings.network_data)];
    unsigned char *network;
#endif

#ifdef NONMATCHING
    card_reap_idle_buffers();
#endif
    switch (save->state) {
    case CARD_OPENING:
        check_slots(save);
        break;
    case LOAD_SHOW_ERROR:
        check_slots(save);
        if ((buttons[0].pressed & PAD_A) || (buttons[0].pressed & PAD_B)) {
            save->message = CARD_NO_MESSAGE;
            save->state = CARD_CHOOSE_SLOT;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        }
        break;
    case CARD_CHOOSE_SLOT:
        check_slots(save);
        if (buttons[0].pressed & PAD_B) {
            request_scene(SCENE_TITLE_LOAD);
            save->state = CARD_LEAVE;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            break;
        }
        if ((buttons[0].pressed & PAD_A) &&
            (save->slots[0] == SELECTED || save->slots[1] == SELECTED)) {
            save->confirm_choice = CARD_YES;
            save->state = CARD_CONFIRM;
            save->frame = 0;
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        }
        if (MENU_RIGHT(angle, length, load_stick_angle, load_stick_length)) {
            switch_slot(save);
            break;
        }
        if (MENU_LEFT(angle, length, load_stick_angle, load_stick_length)) {
            switch_slot(save);
            break;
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
                    save->state = CARD_BEGIN_TRANSFER;
                } else {
                    save->confirm_choice = CARD_NO_CHOICE;
                    save->state = CARD_CHOOSE_SLOT;
                }
                PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                break;
            }
            if (MENU_RIGHT(angle, length, load_stick_angle,
                           load_stick_length) ||
                MENU_LEFT(angle, length, load_stick_angle, load_stick_length)) {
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
    case CARD_BEGIN_TRANSFER:
#ifdef NONMATCHING
        if (drive < 0 || !card_is_ready(drive)) {
            load_failure(save);
            break;
        }
        if (!get_card(drive)->mounted) {
            break;
        }
        if (save_work.active == GRAFFITI_SMALL) {
            if (!load_graffiti(drive, &info, SAVE_SMALL)) {
                load_failure(save);
                break;
            }
        } else if (save_work.active == GRAFFITI_LARGE) {
            if (!load_graffiti(drive, &info, SAVE_LARGE)) {
                load_failure(save);
                break;
            }
        } else if (save_work.active == GRAFFITI_XLARGE) {
            if (!load_graffiti(drive, &info, SAVE_XLARGE)) {
                load_failure(save);
                break;
            }
        } else {
            size = save_file_size(system_files);
            if (size <= 0 || (unsigned)size > sizeof(save_work.image) ||
                !load_staged_file(drive, save_names.files[SAVE_SYSTEM],
                                  (unsigned)size)) {
                load_failure(save);
                break;
            }
        }
#else
        if (!buIsReady(selected_drive(save))) {
            load_failure(save);
            break;
        }
        if (!card->mounted) {
            break;
        }
        if (save_work.active == GRAFFITI_SMALL) {
            load_graffiti(save, &info, small_files, SAVE_SMALL);
        } else if (save_work.active == GRAFFITI_LARGE) {
            load_graffiti(save, &info, large_files, SAVE_LARGE);
        } else if (save_work.active == GRAFFITI_XLARGE) {
            load_graffiti(save, &info, xlarge_files, SAVE_XLARGE);
        } else {
            size = save_file_size(system_files);
            blocks = size / VMU_BLOCK;
            if (size % VMU_BLOCK) {
                ++blocks;
            }
            buLoadFile(selected_drive(save), save_names.files[SAVE_SYSTEM],
                       save_work.image, blocks);
        }
#endif
        set_lcd_mode(LCD_LOADING);
        save->state = CARD_WAIT_TRANSFER;
        break;
    case CARD_WAIT_TRANSFER:
#ifdef NONMATCHING
        if (drive < 0 || !card_is_ready(drive)) {
            release_load_transfer_buffers();
            load_failure(save);
            break;
        }
        if (card_stat(drive)) {
            break;
        }
        if (card_get_last_error(drive) != 0) {
            release_load_transfer_buffers();
            load_failure(save);
            break;
        }
        if (save_work.active == GRAFFITI_NONE) {
            void *payload;
            unsigned payload_size;
            int loaded;
            if (!pending_load_buf ||
                !validate_backup_payload(pending_load_buf, pending_load_bytes,
                                         sizeof(GameSettings), &payload,
                                         &payload_size)) {
                release_load_transfer_buffers();
                load_failure(save);
                break;
            }
            loaded = load_system(payload, payload_size);
            release_load_transfer_buffers();
            if (!loaded) {
                save->state = LOAD_SHOW_ERROR;
                save->message = CARD_BAD_SIGNATURE;
                break;
            }
            if (game_settings.progress[PROGRESS_SHIBUYA_1] == MISSION_CLEARED) {
                garage_notice_seen[STORY_NOTICE_START] = 1;
            }
            if (game_settings.progress[PROGRESS_SHIBUYA_3] == MISSION_CLEARED &&
                game_settings.characters[SKATER_COMBO] == SKATER_AVAILABLE) {
                garage_notice_seen[STORY_NOTICE_SHIBUYA_3] = 1;
            }
            if (game_settings.progress[PROGRESS_SHIBUYA_4] == MISSION_CLEARED ||
                game_settings.progress[PROGRESS_KOGANE_4] == MISSION_CLEARED ||
                game_settings.progress[PROGRESS_BENTEN_4] == MISSION_CLEARED) {
                garage_notice_seen[STORY_NOTICE_GRIND_SQUARE] = 1;
            }
        } else if ((unsigned)save_work.active <= GRAFFITI_XLARGE &&
                   pending_graffiti_buf &&
                   pending_graffiti_slot == save_work.active &&
                   pending_graffiti_bytes <= sizeof(save_work.image)) {
            void *payload;
            unsigned payload_size;
            if (!validate_backup_payload(pending_graffiti_buf,
                                         pending_graffiti_bytes, 1, &payload,
                                         &payload_size) ||
                payload_size >
                    sizeof(save_work.image) - VMU_HEADER - ICON_BYTES) {
                release_load_transfer_buffers();
                load_failure(save);
                break;
            }
            njMemCopy(save_work.image, pending_graffiti_buf,
                      (int)pending_graffiti_bytes);
            memmove(pending_graffiti_buf, payload, payload_size);
            if (save_work.graffiti[pending_graffiti_slot]) {
                syFree(save_work.graffiti[pending_graffiti_slot]);
            }
            save_work.graffiti[pending_graffiti_slot] = pending_graffiti_buf;
            save_work.sizes[pending_graffiti_slot] = (int)payload_size;
            pending_graffiti_buf = 0;
            pending_graffiti_bytes = 0;
            pending_graffiti_slot = -1;
            pending_graffiti_drive = -1;
        } else {
            release_load_transfer_buffers();
            load_failure(save);
            break;
        }
#else
        if (!buIsReady(selected_drive(save))) {
            load_failure(save);
            break;
        }
        if (buStat(selected_drive(save))) {
            break;
        }
        if (save_work.active == GRAFFITI_NONE) {
            unsigned char *dest = save_buffer;
            njMemCopy(dest, save_work.image + VMU_HEADER + ICON_BYTES,
                      sizeof(GameSettings));
            decode_settings(save_buffer);
            if (((GameSettings *)save_buffer)->signature !=
                SETTINGS_SIGNATURE) {
                save->state = LOAD_SHOW_ERROR;
                save->message = CARD_BAD_SIGNATURE;
                break;
            }
#ifdef JGR_JP
            /* where the file's network_data opens with a 0 byte,
             * game_settings keeps its own */
#ifdef __MWERKS__
            {
                unsigned offset = MEMBER_OFFSET(GameSettings, network_data);
                network = (unsigned char *)(offset + (unsigned)&game_settings);
            }
#else
            network = game_settings.network_data;
#endif
            njMemCopy(network_data, network, sizeof(network_data));
#endif
#ifdef JGR_SETTINGS_TEXTURE
            read_settings_texture();
#endif
            njMemCopy(&game_settings, save_buffer, sizeof(GameSettings));
#ifdef JGR_JP
            if (!*(signed char *)game_settings.network_data) {
                njMemCopy(network, network_data, sizeof(network_data));
            }
#endif
#ifdef JGR_SETTINGS_TEXTURE
            write_settings_texture();
#endif
            if (game_settings.progress[PROGRESS_SHIBUYA_1] == MISSION_CLEARED) {
                garage_notice_seen[STORY_NOTICE_START] = 1;
            }
            if (game_settings.progress[PROGRESS_SHIBUYA_3] == MISSION_CLEARED &&
                game_settings.characters[SKATER_COMBO] == SKATER_AVAILABLE) {
                garage_notice_seen[STORY_NOTICE_SHIBUYA_3] = 1;
            }
            if (game_settings.progress[PROGRESS_SHIBUYA_4] == MISSION_CLEARED ||
                game_settings.progress[PROGRESS_KOGANE_4] == MISSION_CLEARED ||
                game_settings.progress[PROGRESS_BENTEN_4] == MISSION_CLEARED) {
                garage_notice_seen[STORY_NOTICE_GRIND_SQUARE] = 1;
            }
        } else {
            /* @bug read_save_files takes small_files for every size. for a
             * large or xlarge file it builds the small image too, then copies
             * small_size() bytes of the file over it, by the small graffiti's
             * size */
            read_save_files(save_work.graffiti[save_work.active], small_files);
        }
#endif
        save->timer = 0;
        set_lcd_mode(LCD_LOADING);
        save->graffiti_load_index = 0;
        save->state = LOAD_NEXT_GRAFFITI;
        break;
    case LOAD_NEXT_GRAFFITI:
#ifdef NONMATCHING
        if (drive < 0 || !card_is_ready(drive)) {
            load_failure(save);
            break;
        }
#else
        if (!buIsReady(selected_drive(save))) {
            load_failure(save);
            break;
        }
#endif
        if (save->graffiti_load_index < 3) {
            if (game_settings.selected_graffiti[save->graffiti_load_index] >
                    0 &&
                game_settings.selected_graffiti[save->graffiti_load_index] <
                    GRAFFITI_PER_SIZE) {
                start_texture_transition(
                    banks.values[save->graffiti_load_index],
                    game_settings.selected_graffiti[save->graffiti_load_index]);
                save->state = LOAD_WAIT_GRAFFITI;
            } else {
                ++save->graffiti_load_index;
            }
        } else {
            save->state = LOAD_CHECK_NETWORK;
        }
        break;
    case LOAD_WAIT_GRAFFITI:
#ifdef NONMATCHING
        if (drive < 0 || !card_is_ready(drive)) {
            load_failure(save);
            break;
        }
#else
        if (!buIsReady(selected_drive(save))) {
            load_failure(save);
            break;
        }
#endif
        if (find_task(TASK_TEXTURE_TRANSITION)) {
            break;
        }
        clear_texture_flags(TEXTURE_ALL);
        release_demo_textures(masks.values[save->graffiti_load_index]);
        prepare_transition(masks.values[save->graffiti_load_index]);
        ++save->graffiti_load_index;
        save->state = LOAD_NEXT_GRAFFITI;
        break;
    case LOAD_CHECK_NETWORK:
#ifdef NONMATCHING
        if (drive < 0 || !card_is_ready(drive)) {
            load_failure(save);
            break;
        }
        if (!game_settings.network_data[0] &&
            card_find_file(drive, save_names.files[SAVE_NET]) == 0) {
            if (!load_staged_file(drive, save_names.files[SAVE_NET],
                                  VMU_HEADER + ICON_BYTES +
                                      sizeof(game_settings.network_data))) {
                load_failure(save);
                break;
            }
            save->state = LOAD_WAIT_NETWORK;
        } else {
            save->state = LOAD_SHOW_RESULT;
        }
#else
        if (!game_settings.network_data[0] &&
            !buIsExistFile(selected_drive(save), save_names.files[SAVE_NET])) {
            blocks =
                buGetFileSize(selected_drive(save), save_names.files[SAVE_NET]);
            buLoadFile(selected_drive(save), save_names.files[SAVE_NET],
                       save_work.image, blocks);
            save->state = LOAD_WAIT_NETWORK;
        } else {
            save->state = LOAD_SHOW_RESULT;
        }
#endif
        break;
    case LOAD_WAIT_NETWORK:
#ifdef NONMATCHING
        if (drive < 0 || !card_is_ready(drive)) {
            release_load_transfer_buffers();
            load_failure(save);
            break;
        }
        if (!card_stat(drive)) {
            void *payload;
            unsigned payload_size;
            if (card_get_last_error(drive) != 0 || !pending_load_buf ||
                !validate_backup_payload(pending_load_buf, pending_load_bytes,
                                         sizeof(game_settings.network_data),
                                         &payload, &payload_size)) {
                release_load_transfer_buffers();
                load_failure(save);
                break;
            }
            njMemCopy(game_settings.network_data, payload,
                      sizeof(game_settings.network_data));
            release_load_transfer_buffers();
            set_lcd_mode(LCD_SUCCESS);
            save->state = LOAD_SHOW_RESULT;
        }
#else
        if (!buIsReady(selected_drive(save))) {
            load_failure(save);
            break;
        }
        if (!buStat(selected_drive(save))) {
            unsigned char *dest = game_settings.network_data;
            njMemCopy(dest, save_work.image + VMU_HEADER + ICON_BYTES,
                      sizeof(game_settings.network_data));
            set_lcd_mode(LCD_SUCCESS);
            save->state = LOAD_SHOW_RESULT;
        }
#endif
        break;
    case LOAD_SHOW_RESULT:
        if (save->timer > CARD_RESULT_TICKS || (buttons[0].pressed & PAD_A)) {
            save->state = CARD_LEAVE;
        }
        ++save->timer;
        break;
    case CARD_LEAVE:
        set_lcd_mode(LCD_DEFAULT);
        delete_task(&save->task);
        break;
    }
    load_stick_angle = angle;
    load_stick_length = length;
    save->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(save->task.matrix));
}
