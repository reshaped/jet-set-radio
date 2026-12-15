#include "save/backup.h"

int save_file_size(SaveFile *file)
{
    int size = 0;
#ifdef NONMATCHING
    if (!file) {
        return -1;
    }
    while (file->size || file->make) {
        int part;
        if (!file->size || !file->make) {
            return -1;
        }
        part = file->size();
        if (part < 0 || (unsigned)part > sizeof(save_work.image) ||
            (unsigned)size > sizeof(save_work.image) - (unsigned)part) {
            return -1;
        }
        size += part;
        file++;
    }
#else
    while (file->size) {
        size += file->size();
        file++;
    }
#endif
    return size;
}

void set_graffiti(int size_index, void *image, int blocks)
{
#ifdef NONMATCHING
    if ((unsigned)size_index > GRAFFITI_XLARGE || !image || blocks <= 0 ||
        (unsigned)blocks >
            (sizeof(save_work.image) - VMU_HEADER - ICON_BYTES) / VMU_BLOCK) {
        return;
    }
    if (save_work.graffiti[size_index] &&
        save_work.graffiti[size_index] != image) {
        syFree(save_work.graffiti[size_index]);
    }
#endif
    save_work.active = size_index;
    save_work.graffiti[size_index] = image;
    save_work.sizes[size_index] = blocks * VMU_BLOCK;
}

void free_graffiti(int size_index)
{
#ifdef NONMATCHING
    if ((unsigned)size_index > GRAFFITI_XLARGE) {
        return;
    }
#endif
    if (save_work.graffiti[size_index]) {
        syFree(save_work.graffiti[size_index]);
        save_work.graffiti[size_index] = 0;
    }
#ifdef NONMATCHING
    save_work.sizes[size_index] = 0;
#endif
}

void clear_graffiti(void)
{
    save_work.active = GRAFFITI_NONE;
    free_graffiti(GRAFFITI_SMALL);
    save_work.sizes[GRAFFITI_SMALL] = 0;
    free_graffiti(GRAFFITI_LARGE);
    save_work.sizes[GRAFFITI_LARGE] = 0;
    free_graffiti(GRAFFITI_XLARGE);
    save_work.sizes[GRAFFITI_XLARGE] = 0;
    save_work.reserved = 0;
}

#ifdef NONMATCHING
int write_save_files(char *out, SaveFile *file, unsigned size)
{
    if (!out || !file || size > sizeof(save_work.image)) {
        return 0;
    }
    for (; file->size && file->make; ++file) {
        int part = file->size();
        void *src;
        if (part < 0 || (unsigned)part > size) {
            return 0;
        }
        src = file->make();
        if (!src) {
            return 0;
        }
        njMemCopy(out, src, part);
        out += part;
        size -= part;
    }
    return !file->size && !file->make && !size;
}
#else
int write_save_files(char *out_arg, SaveFile *file)
{
    int size;
    char *out = out_arg;
    while (file->size && file->make) {
        size = file->size();
        njMemCopy(out, file->make(), size);
        out += size;
        file++;
    }
    return 1;
}
#endif
