/* backup file images, and the CRC-16 their header holds */
#include <sg_xpt.h>
#include <shinobi.h>
#include <string.h>

#define BLOCK_SIZE 512
#define ICONS_MAX 3
/* the bytes of one icon */
#define ICON_SIZE 512
#define PALETTE_AT 96 /* icon_palette's byte offset in struct image_header */
/* the largest image buAnalyzeBackupFileImage accepts, in bytes before its
 * padding */
#define IMAGE_SIZE_MAX (1800 * BLOCK_SIZE)

/* a backup file image's header. icon_num icons follow it, then the visual
 * picture if visual_type isn't BUD_VISUALTYPE_NONE. save_size bytes of save
 * data come last. zeros pad the image to whole blocks. crc is buCalcCRC of the
 * image up to its padding, taken while crc is 0 */
struct image_header {
    char vms_comment[16]; /* padded with spaces, with no NUL */
    char btr_comment[32]; /* padded with spaces, with no NUL */
    Uint8 game_name[16]; /* padded with NULs */
    Uint16 icon_num;
    Uint16 icon_speed;
    Uint16 visual_type;
    Uint16 crc;
    Uint32 save_size;
    Uint8 reserved[20];
    Uint16 icon_palette[16];
};

/* the bytes an image's icons take, by icon_num */
static Uint32 icon_bytes[ICONS_MAX + 1] = {0, ICON_SIZE, 2 * ICON_SIZE,
                                           3 * ICON_SIZE};
/* the bytes an image's visual picture takes, by visual_type */
static Uint32 visual_bytes[BUD_VISUALTYPE_C + 1] = {0, 8064, 4544, 2048};

/* the image's size before its padding must fit a Uint32 */
Sint32 buMakeBackupFileImage(void *buf, const BUS_BACKUPFILEHEADER *hdr)
{
    struct image_header *image;
    const char *src;
    char *dst;
    int i;
    Uint32 icon_len;
    Uint32 visual_len;
    Uint32 size;
    Uint32 icon_at;
    Uint32 visual_at;
    Uint32 save_at;
    Uint32 rest;

    if (hdr->icon_num == 0) {
        return BUD_ERR_INVALID_PARAM;
    }
    if (hdr->icon_num > ICONS_MAX) {
        return BUD_ERR_INVALID_PARAM;
    }
    if (hdr->visual_type > BUD_VISUALTYPE_C) {
        return BUD_ERR_INVALID_PARAM;
    }
    if (hdr->icon_palette == NULL) {
        return BUD_ERR_INVALID_PARAM;
    }
    if (hdr->icon_data == NULL) {
        return BUD_ERR_INVALID_PARAM;
    }
    if (hdr->visual_type != BUD_VISUALTYPE_NONE && hdr->visual_data == NULL) {
        return BUD_ERR_INVALID_PARAM;
    }
#ifdef NONMATCHING
    /* the port refuses a nonzero save_size with a null save_data, and an
     * image whose size wraps */
    if ((hdr->save_size && hdr->save_data == NULL) ||
        buCalcBackupFileSize(hdr->icon_num, hdr->visual_type, hdr->save_size) <
            0) {
        return BUD_ERR_INVALID_PARAM;
    }
#endif
    image = buf;
    memset(image, 0, PALETTE_AT);
    memset(image->vms_comment, ' ', sizeof(image->vms_comment));
    memset(image->btr_comment, ' ', sizeof(image->btr_comment));
    memset(image->game_name, 0, sizeof(image->game_name));
    dst = image->vms_comment;
    src = hdr->vms_comment;
    for (i = 0; i < (int)sizeof(image->vms_comment); i++) {
        if (!*src) {
            break;
        }
        *dst++ = *src++;
    }
    dst = image->btr_comment;
    src = hdr->btr_comment;
    for (i = 0; i < (int)sizeof(image->btr_comment); i++) {
        if (!*src) {
            break;
        }
        *dst++ = *src++;
    }
    dst = (char *)image->game_name;
    src = (const char *)hdr->game_name;
    for (i = 0; i < (int)sizeof(image->game_name); i++) {
        if (!*src) {
            break;
        }
        *dst++ = *src++;
    }
    /* the checks above keep both indexes within their tables, so the masks
     * change neither */
    icon_len = icon_bytes[hdr->icon_num & 3];
    visual_len = visual_bytes[hdr->visual_type & 3];
    size = sizeof(*image) + icon_len + visual_len + hdr->save_size;
    image->icon_speed = hdr->icon_speed;
    image->icon_num = hdr->icon_num;
    icon_at = sizeof(*image);
    if (hdr->visual_type == BUD_VISUALTYPE_NONE || hdr->visual_data == NULL) {
        image->visual_type = BUD_VISUALTYPE_NONE;
        visual_at = 0;
    } else {
        image->visual_type = hdr->visual_type;
        visual_at = sizeof(*image) + icon_len;
    }
    if (hdr->save_size == 0 || hdr->save_data == NULL) {
        image->save_size = 0;
        save_at = 0;
    } else {
        image->save_size = hdr->save_size;
        save_at = sizeof(*image) + icon_len + visual_len;
    }
    if (icon_len) {
        memcpy((char *)buf + PALETTE_AT, hdr->icon_palette,
               sizeof(image->icon_palette));
        memcpy((char *)buf + icon_at, hdr->icon_data, icon_len);
    }
    if (visual_len) {
        memcpy((char *)buf + visual_at, hdr->visual_data, visual_len);
    }
    /* @bug a null save_data leaves save_at and image->save_size 0. the copy
     * below still takes hdr->save_size bytes, from address 0 to the image's
     * start */
    if (hdr->save_size) {
        memcpy((char *)buf + save_at, hdr->save_data, hdr->save_size);
    }
    rest = size & (BLOCK_SIZE - 1);
    if (rest) {
        memset((char *)buf + size, 0, BLOCK_SIZE - rest);
    }
    image->crc = buCalcCRC(buf, size);
    return (size / BLOCK_SIZE) + (rest ? 1 : 0);
}

Sint32 buCalcBackupFileSize(Uint32 inum, Uint32 vtype, Uint32 size)
{
    Uint32 total;

    if (inum == 0) {
        return BUD_ERR_INVALID_PARAM;
    }
    if (inum > ICONS_MAX) {
        return BUD_ERR_INVALID_PARAM;
    }
    if (vtype > BUD_VISUALTYPE_C) {
        return BUD_ERR_INVALID_PARAM;
    }
    total = icon_bytes[inum] + visual_bytes[vtype] + size +
            sizeof(struct image_header);
#ifdef NONMATCHING
    if (total < size) {
        return BUD_ERR_INVALID_PARAM;
    }
#endif
    return (total / BLOCK_SIZE) + ((total % BLOCK_SIZE) ? 1 : 0);
}

Sint32 buAnalyzeBackupFileImage(BUS_BACKUPFILEHEADER *hdr, const void *buf)
{
    struct image_header *image = (struct image_header *)buf;
    char *src;
    char *dst;
    char *part;
    Uint32 icon_len;
    Uint32 visual_len;
    Uint32 size;
    int i;
    Uint16 stored;
    Uint16 crc;

    if (image->icon_num == 0) {
        return BUD_ERR_BUPFILE_ILLEGAL;
    }
    if (image->icon_num > ICONS_MAX) {
        return BUD_ERR_BUPFILE_ILLEGAL;
    }
    if (image->visual_type > BUD_VISUALTYPE_C) {
        return BUD_ERR_BUPFILE_ILLEGAL;
    }
    /* bounding save_size first keeps size, the sum below, from wrapping */
    if (image->save_size > IMAGE_SIZE_MAX) {
        return BUD_ERR_BUPFILE_ILLEGAL;
    }
    icon_len = icon_bytes[image->icon_num];
    visual_len = visual_bytes[image->visual_type];
    size = icon_len + visual_len + image->save_size + sizeof(*image);
    if (size > IMAGE_SIZE_MAX) {
        return BUD_ERR_BUPFILE_ILLEGAL;
    }
    dst = hdr->vms_comment;
    src = image->vms_comment;
    for (i = 0; i < (int)sizeof(image->vms_comment); i++) {
        *dst++ = *src++;
    }
    *dst = 0;
    dst = hdr->btr_comment;
    src = image->btr_comment;
    for (i = 0; i < (int)sizeof(image->btr_comment); i++) {
        *dst++ = *src++;
    }
    *dst = 0;
    dst = (char *)hdr->game_name;
    src = (char *)image->game_name;
    for (i = 0; i < (int)sizeof(image->game_name); i++) {
        *dst++ = *src++;
    }
#ifndef NONMATCHING
    /* @bug hdr->game_name has no room for a terminator. this writes it over
     * the first byte of hdr->icon_palette, which the assignment to
     * hdr->icon_palette below replaces */
    *dst = 0;
#endif
    hdr->icon_speed = image->icon_speed;
    hdr->icon_num = image->icon_num;
    part = (char *)buf;
    hdr->icon_palette = (char *)buf + PALETTE_AT;
    part += sizeof(*image);
    hdr->icon_data = part;
    part += icon_len;
    hdr->visual_type = image->visual_type;
    if (!image->visual_type) {
        hdr->visual_data = NULL;
    } else {
        hdr->visual_data = part;
        part += visual_len;
    }
    hdr->save_size = image->save_size;
    if (image->save_size == 0) {
        hdr->save_data = NULL;
    } else {
        hdr->save_data = part;
    }
    stored = image->crc;
    image->crc = 0;
    crc = buCalcCRC(buf, size);
    image->crc = stored;
    if (crc != stored) {
        return BUD_ERR_BUPFILE_CRC;
    }
    return BUD_ERR_OK;
}

Uint16 buCalcCRC(const void *buf, Uint32 size)
{
    Uint32 i;
    int bit;
    Uint32 crc;
    const char *at;

    at = buf;
    crc = 0;
    for (i = 0; i < size; i++) {
        crc ^= (Uint32)*at++ << 8;
        for (bit = 0; bit < 8; bit++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc = crc << 1;
            }
        }
    }
    return crc;
}
