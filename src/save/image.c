#include "runtime.h"
#include "save/metadata.h"
#ifdef NONMATCHING
#include <shinobi.h>
#include <stdint.h>
#include <string.h>

/* the byte offsets of icon_num, visual_type and save_size in a backup file
 * image's header, where each is little-endian */
enum { HEADER_ICON_NUM = 64, HEADER_VISUAL_TYPE = 68, HEADER_SAVE_SIZE = 72 };

int validate_backup_payload(void *buf, unsigned read_bytes,
                            unsigned min_payload, void **out_data,
                            unsigned *out_size)
{
    const unsigned char *raw;
    uint16_t icon_num, visual_type;
    uint32_t save_size;
    Sint32 blocks;
    BUS_BACKUPFILEHEADER hdr;
    uintptr_t base, data_addr, offset;

    if (!buf || !out_data || !out_size || read_bytes < VMU_HEADER) {
        return 0;
    }
    /* buAnalyzeBackupFileImage runs its CRC over the whole image the header
     * declares. check first that this image lies within read_bytes */
    raw = (const unsigned char *)buf;
    icon_num = (uint16_t)((uint16_t)raw[HEADER_ICON_NUM] |
                          ((uint16_t)raw[HEADER_ICON_NUM + 1] << 8));
    visual_type = (uint16_t)((uint16_t)raw[HEADER_VISUAL_TYPE] |
                             ((uint16_t)raw[HEADER_VISUAL_TYPE + 1] << 8));
    save_size = (uint32_t)raw[HEADER_SAVE_SIZE] |
                ((uint32_t)raw[HEADER_SAVE_SIZE + 1] << 8) |
                ((uint32_t)raw[HEADER_SAVE_SIZE + 2] << 16) |
                ((uint32_t)raw[HEADER_SAVE_SIZE + 3] << 24);
    blocks = buCalcBackupFileSize(icon_num, visual_type, save_size);
    if (blocks <= 0 || (unsigned)blocks > read_bytes / VMU_BLOCK ||
        save_size < min_payload) {
        return 0;
    }
    if (buAnalyzeBackupFileImage(&hdr, buf) != BUD_ERR_OK || !hdr.save_data) {
        return 0;
    }
    base = (uintptr_t)buf;
    data_addr = (uintptr_t)hdr.save_data;
    if (data_addr < base) {
        return 0;
    }
    offset = data_addr - base;
    if (offset > read_bytes || hdr.save_size < min_payload ||
        hdr.save_size > read_bytes - offset) {
        return 0;
    }
    *out_data = hdr.save_data;
    *out_size = hdr.save_size;
    return 1;
}
#else
#ifdef JGR_JP
void *memcpy(void *dst, const void *src, unsigned size);
#endif
void *memset(void *dst, int value, unsigned size);
int buCalcBackupFileSize(unsigned count, unsigned visual_type, unsigned size);
int buMakeBackupFileImage(void *image, const BackupHeader *header);
#endif

int build_save_image(int kind, void *data, int size)
{
    unsigned short *palette;
    void *icon;
    char *vms, *boot;
#ifdef JGR_JP
    /* De La fills the header's game_name with an ID for each kind of file.
     * the other releases leave it zeroed */
    unsigned char system_id[16] = {25, 9,  38, 41, 28, 38, 41,
                                   40, 74, 38, 16, 26, 84, 85};
    unsigned char small_id[16] = {25, 9,  38, 41, 28, 38,
                                  41, 74, 25, 10, 84, 86};
    unsigned char large_id[16] = {25, 9,  38, 41, 28, 38,
                                  41, 74, 25, 10, 84, 87};
    unsigned char xlarge_id[16] = {25, 9,  38, 41, 28, 38,
                                   41, 74, 25, 10, 84, 88};
#endif
    memset(&save_work.header, 0, sizeof(BackupHeader));
    switch (kind) {
    case SAVE_SYSTEM:
        vms = save_names.system;
        boot = save_names.system_boot;
        palette = system_palette;
        icon = system_icon;
#ifdef JGR_JP
        memcpy(save_work.header.game_name, system_id, 16);
#endif
        break;
    case SAVE_SMALL:
        vms = save_names.small;
        boot = save_names.small_boot;
        palette = small_palette;
        icon = small_icon;
#ifdef JGR_JP
        memcpy(save_work.header.game_name, small_id, 16);
#endif
        break;
    case SAVE_LARGE:
        vms = save_names.large;
        boot = save_names.large_boot;
        palette = large_palette;
        icon = large_icon;
#ifdef JGR_JP
        memcpy(save_work.header.game_name, large_id, 16);
#endif
        break;
    case SAVE_XLARGE:
        vms = save_names.xlarge;
        boot = save_names.xlarge_boot;
        palette = xlarge_palette;
        icon = xlarge_icon;
#ifdef JGR_JP
        memcpy(save_work.header.game_name, xlarge_id, 16);
#endif
        break;
    default:
#ifdef NONMATCHING
        return 0;
#else
        /* @bug an unknown kind builds no image and returns kind, which is
         * nonzero and reads as success */
        return kind;
#endif
    }
#ifdef NONMATCHING
    if (!data || size <= 0 ||
        (unsigned)size > sizeof(save_work.image) - VMU_HEADER - ICON_BYTES) {
        return 0;
    }
#endif
    __strcpy(save_work.header.vms_comment, vms);
    __strcpy(save_work.header.boot_comment, boot);
    save_work.header.palette = palette;
    save_work.header.icon = icon;
    save_work.header.icon_count = 1;
    save_work.header.icon_speed = 1;
    save_work.header.visual = 0;
    save_work.header.visual_type = 0;
    save_work.header.data = data;
    save_work.header.size = (unsigned)size;
#ifdef NONMATCHING
    {
        BUS_BACKUPFILEHEADER hdr;
        Sint32 blocks = buCalcBackupFileSize(save_work.header.icon_count,
                                             save_work.header.visual_type,
                                             save_work.header.size);
        if (blocks <= 0 ||
            (unsigned)blocks > sizeof(save_work.image) / VMU_BLOCK) {
            return 0;
        }
        memset(&hdr, 0, sizeof(hdr));
        memcpy(hdr.vms_comment, save_work.header.vms_comment,
               sizeof(hdr.vms_comment));
        memcpy(hdr.btr_comment, save_work.header.boot_comment,
               sizeof(hdr.btr_comment));
        memcpy(hdr.game_name, save_work.header.game_name,
               sizeof(hdr.game_name));
        hdr.icon_palette = save_work.header.palette;
        hdr.icon_data = save_work.header.icon;
        hdr.icon_num = save_work.header.icon_count;
        hdr.icon_speed = save_work.header.icon_speed;
        hdr.visual_data = save_work.header.visual;
        hdr.visual_type = save_work.header.visual_type;
        hdr.reserved = save_work.header.reserved;
        hdr.save_data = save_work.header.data;
        hdr.save_size = save_work.header.size;
        return buMakeBackupFileImage(save_work.image, &hdr) >= 0;
    }
#else
    if (buCalcBackupFileSize(save_work.header.icon_count,
                             save_work.header.visual_type,
                             save_work.header.size) *
            VMU_BLOCK >
        (int)sizeof(save_work.image)) {
        return 0;
    }
    return buMakeBackupFileImage(save_work.image, &save_work.header) >= 0;
#endif
}
