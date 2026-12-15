#include "save/scene.h"

void check_slots(SaveTask *save)
{
    int first, second;
    if (save->mode == MODE_LOAD) {
#ifdef NONMATCHING
        first = card_get_file_info(0, save_names.files[SAVE_SYSTEM],
                                   &save->files[0]);
        second = card_get_file_info(1, save_names.files[SAVE_SYSTEM],
                                    &save->files[1]);
#else
        first =
            buGetFileInfo(0, save_names.files[SAVE_SYSTEM], &save->files[0]);
        second =
            buGetFileInfo(1, save_names.files[SAVE_SYSTEM], &save->files[1]);
#endif
    } else {
#ifdef NONMATCHING
        first = card_get_disk_info(0, &save->disks[0]);
        second = card_get_disk_info(1, &save->disks[1]);
#else
        first = buGetDiskInfo(0, &save->disks[0]);
        second = buGetDiskInfo(1, &save->disks[1]);
#endif
    }
    switch (first) {
    case 0:
        if (save->slots[1] != SELECTED) {
            save->slots[0] = SELECTED;
        } else {
            save->slots[0] = AVAILABLE;
        }
        break;
    case VMU_NO_DISK:
        save->slots[0] = EMPTY;
        break;
    default:
        save->slots[0] = UNAVAILABLE;
        break;
    }
    switch (second) {
    case 0:
        if (save->slots[0] != SELECTED) {
            save->slots[1] = SELECTED;
        } else {
            save->slots[1] = AVAILABLE;
        }
        break;
    case VMU_NO_DISK:
        save->slots[1] = EMPTY;
        break;
    default:
        save->slots[1] = UNAVAILABLE;
        break;
    }
}
