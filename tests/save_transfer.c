#include <assert.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "save/metadata.h"
#include "save/settings.h"
#include "save/card.h"

/* a VMU file header keeps its payload's size in the 4 bytes from
 * PAYLOAD_SIZE_OFFSET */
#define PAYLOAD_SIZE_OFFSET 72

SaveWork save_work;
unsigned short system_palette[16], small_palette[16], large_palette[16],
    xlarge_palette[16];
IconPixels system_icon, small_icon, large_icon, xlarge_icon;
static unsigned char settings[sizeof(GameSettings)];
static int pending, rejected, writes;

void *encode_settings(void)
{
    return settings;
}

char *__strcpy(char *dst, const char *src)
{
    return strcpy(dst, src);
}

void njMemCopy(void *dst, const void *src, int size)
{
    memcpy(dst, src, size);
}

void *syMalloc(unsigned size)
{
    assert(!pending);
    pending = size;
    return malloc(size);
}

void syFree(void *ptr)
{
    assert(pending);
    free(ptr);
    pending = 0;
}

int write_card(int drive, const char *file, void *data, int blocks,
               int allow_copy)
{
    assert(drive == 1 && !strcmp(file, "JETGRIND_SYS"));
    assert(allow_copy && blocks == 4 && pending == blocks * VMU_BLOCK);
    ++writes;
    return rejected;
}

static void test_system_image(void)
{
    int result;
    unsigned size;
    void *payload;
    memset(settings, 0xa5, sizeof(settings));
    unsigned char *image = start_save(1, system_files, &result);
    assert(image && !result && writes == 1);
    for (int i = system_size(); i < pending; ++i) {
        assert(!image[i]);
    }
    assert(validate_backup_payload(image, pending, sizeof(settings), &payload,
                                   &size));
    assert(size == sizeof(settings) && !memcmp(settings, payload, size));
    assert(!validate_backup_payload(image, pending - 1, 1, &payload, &size));
    assert(!validate_backup_payload(image, pending, size + 1, &payload, &size));
    image[VMU_HEADER + ICON_BYTES] ^= 1;
    assert(!validate_backup_payload(image, pending, 1, &payload, &size));
    memset(image + PAYLOAD_SIZE_OFFSET, 0xff, 4);
    assert(!validate_backup_payload(image, pending, 1, &payload, &size));
    syFree(image);

    rejected = -1;
    assert(!start_save(1, system_files, &result));
    assert(result == -1 && writes == 2 && !pending);
}

static void test_limits(void)
{
    SaveFile incomplete[] = {{0, system_size, "incomplete"}, {0}};
    SaveFile pair[] = {system_files[0], system_files[0], {0}};
    char data[VMU_HEADER + ICON_BYTES + sizeof(settings)];

    assert(!build_save_image(SAVE_NET, settings, sizeof(settings)));
    assert(!build_save_image(SAVE_SMALL, settings, INT_MAX));
    assert(save_file_size(incomplete) == -1);
    assert(!write_save_files(data, pair, sizeof(data)));
    assert(!write_save_files(data, system_files, sizeof(data) - 1));
    assert(write_save_files(data, system_files, sizeof(data)));
}

int main(void)
{
    test_system_image();
    test_limits();
    return 0;
}
