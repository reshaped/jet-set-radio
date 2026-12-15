/* the flash memory manager: a bank's packets, kept on flash as a log and
 * cached in the caller's workspace */
#include <sg_fl.h>
#include <sg_fm.h>
#include <sg_xpt.h>

/* FMD_PKT_LEN and FMD_PAT_CLSIZE, as shifts */
#define PACKET_SHIFT 6
#define MAP_SHIFT 15
/* the bytes of a packet its CRC covers: its offset and its data */
#define CHECKED_BYTES (FMD_PKT_LEN - FMD_PKT_NRM_CHKSIZE)
/* a byte of the map holds the bits of MAP_BYTE_PACKETS packets, the first
 * packet's in MAP_FIRST_BIT */
#define MAP_BYTE_PACKETS 8
#define MAP_FIRST_BIT 0x80

/* the phases of a write, in FM_WRK.exec_flag. a write the log has room for
 * ends in PHASE_APPEND. a write to a full log erases the bank in PHASE_ERASE,
 * and writes the cache back in PHASE_STORE */
#define PHASE_APPEND 0
#define PHASE_ERASE 1
#define PHASE_STORE 2

/* the open bank's record, which is flash_storage, or null with no bank
 * open */
static FM_WRK *flash_active = NULL;
static FM_WRK flash_storage;
const char *const fmgBuild = "\nfmMng Ver 1.04 Build:Apr 26 1999 14:34:41\n";

static Bool flash_bytes_equal(const char *left, const char *right, Sint32 count)
{
    while (count-- > 0) {
        if (*left++ != *right++) {
            return FALSE;
        }
    }
    return TRUE;
}

/* copy bytes / 4 Sint32 words from source to destination, which must both be
 * aligned to 4 */
static void flash_copy_words(const void *source, void *destination,
                             Sint32 bytes)
{
    const Sint32 *from = source;
    Sint32 *to = destination;

    bytes /= 4;
    while (bytes-- > 0) {
        *to++ = *from++;
    }
}

static void flash_copy_bytes(const Uint8 *from, Uint8 *to, Sint32 count)
{
    while (count-- > 0) {
        *to++ = *from++;
    }
}

/* set the cache's bytes to 0xff, as erased flash reads */
static void flash_erase_cache(Sint8 *cache, Sint32 bytes)
{
    for (; bytes > 0; bytes--) {
        *cache++ = -1;
    }
}

/* how many packets the log holds: the map's clear bits before its first set
 * bit */
static Sint32 flash_count_used(const Uint8 *map, Sint32 map_packets)
{
    Sint32 count = 0;
    Sint32 bytes;

    for (bytes = map_packets * FMD_PKT_LEN; bytes > 0; bytes--) {
        Sint8 bits = *map++;
        Sint32 bit;

        for (bit = MAP_BYTE_PACKETS; bit > 0; bit--) {
            if (bits & MAP_FIRST_BIT) {
                return count;
            }
            bits <<= 1;
            count++;
        }
    }
    return count;
}

/* write the map of a log that holds used packets. the map takes used clear
 * bits, and set bits after them. it always returns FMD_OK */
static Sint32 flash_make_map(Sint32 used, Sint8 *map, Sint32 map_packets)
{
    Sint32 bytes;
    Sint32 bit;

    for (bytes = map_packets * FMD_PKT_LEN; bytes > 0; bytes--) {
        if (used >= MAP_BYTE_PACKETS) {
            *map++ = 0;
            used -= MAP_BYTE_PACKETS;
        } else if (used > 0) {
            Uint8 bits;

            /* @bug the original reads bits before it sets it. the eight
             * shifts below push that value out, so no map byte depends on it.
             * the port sets bits to 0 first, so the read is defined */
#ifdef NONMATCHING
            bits = 0;
#endif
            for (bit = 0; bit < MAP_BYTE_PACKETS; bit++) {
                bits <<= 1; /* NOLINT(clang-diagnostic-uninitialized) */
                if (used > 0) {
                    used--;
                } else {
                    bits |= 1;
                }
            }
            *map++ = bits;
        } else {
            *map++ = -1;
        }
    }
    return FMD_OK;
}

/* erase packet, a slot of the cache, when its data is all 0xff and it passes
 * its CRC. it returns whether it did. a read of the slot gives the same data
 * and result, erased or not. the log need not keep the packet */
static Bool flash_erase_if_blank(FM_WRK *work, FM_PKTN *packet)
{
    Uint8 *at = packet->data;
    Sint32 count;
    Uint16 crc;

    for (count = FMD_PKT_NRM_DSIZE; count > 0; count--) {
        if (*at++ != 0xff) {
            return FALSE;
        }
    }
    crc = fmcalccrc(CHECKED_BYTES, (Uint8 *)packet);
    if (packet->chk != crc) {
        return FALSE;
    }
    at = (Uint8 *)packet;
    for (count = FMD_PKT_LEN; count > 0; count--) {
        *at++ = 0xff;
    }
    return TRUE;
}

/* read the header, the map and the log into the cache, which the caller has
 * erased. each slot takes the latest packet of its offset that passes its
 * CRC. work->blk_fre_adr takes the map's count of packets, even when an
 * erased packet ends the log short of it.
 *
 * it returns FMD_OK, or FMD_ERR_READ when a read fails. for a bank that isn't
 * FMD_TYPE_NORMAL it returns FMD_ERR_TYPE, with the log unread */
static Sint32 flash_load_cache(FM_WRK *work)
{
    Sint32 address = work->blk_adr;
    Uint8 *cache = work->blk_buf;
    Sint32 result;
    Sint32 map_offset;
    Sint32 remaining;
    Sint32 scan;
    Uint16 crc;
    FM_PKTN *packet;

    result = syBtFlRead(address, cache, FMD_PKT_LEN);
    if (result == SYD_BT_FL_ERR) {
        return FMD_ERR_READ;
    }
    map_offset = (work->blk_pat_adr + 1) * FMD_PKT_LEN;
    result = syBtFlRead(address + map_offset, cache + map_offset,
                        work->blk_pat_size * FMD_PKT_LEN);
    if (result == SYD_BT_FL_ERR) {
        return FMD_ERR_READ;
    }
    work->blk_fre_adr = remaining =
        flash_count_used(cache + map_offset, work->blk_pat_size);
    scan = address + FMD_PKT_LEN;
    if (work->fmtype == FMD_TYPE_NORMAL) {
        packet = (FM_PKTN *)work->pkt_buf;
        for (; remaining > 0; remaining--, scan += FMD_PKT_LEN) {
            result = syBtFlRead(scan, packet, FMD_PKT_LEN);
            if (result == SYD_BT_FL_ERR) {
                return FMD_ERR_READ;
            }
            if (packet->offset == FMD_EOS) {
                break;
            }
            crc = fmcalccrc(CHECKED_BYTES, (Uint8 *)packet);
            if (packet->chk == crc && packet->offset < work->blk_pat_adr) {
                flash_copy_words(packet,
                                 cache + ((packet->offset + 1) * FMD_PKT_LEN),
                                 FMD_PKT_LEN);
            }
        }
        return FMD_OK;
    }
    return FMD_ERR_TYPE;
}

/* write the cache to the bank, which the caller has erased. the header goes
 * first, then a log of the slots' packets in offset order, then its map. a
 * slot that is erased, or that flash_erase_if_blank erases, stays out of the
 * log.
 *
 * it returns FMD_OK, with work->blk_fre_adr the new log's count, or
 * FMD_ERR_WRITE when a write fails. for a bank that isn't FMD_TYPE_NORMAL it
 * returns FMD_ERR_TYPE and writes nothing */
static Sint32 flash_store_cache(FM_WRK *work)
{
    Sint32 address = work->blk_adr;
    Sint32 target;
    Sint32 map_offset;
    Sint32 result;
    Sint32 used;
    Sint32 remaining;
    FM_PKTN *packet;

    if (work->fmtype == FMD_TYPE_NORMAL) {
        packet = work->blk_buf;
        target = address;
        result = syBtFlWrite(address, packet++, FMD_PKT_LEN);
        if (result != FMD_PKT_LEN) {
            return FMD_ERR_WRITE;
        }
        target += FMD_PKT_LEN;
        used = 0;
        for (remaining = work->blk_pat_adr; remaining > 0;
             remaining--, packet++) {
            if (packet->offset != FMD_EOS) {
                if (!flash_erase_if_blank(work, packet)) {
                    result = syBtFlWrite(target, packet, FMD_PKT_LEN);
                    if (result != FMD_PKT_LEN) {
                        return FMD_ERR_WRITE;
                    }
                    target += FMD_PKT_LEN;
                    used++;
                }
            }
        }
        /* packet is past the last slot, at the map */
        map_offset = (work->blk_pat_adr + 1) * FMD_PKT_LEN;
        flash_make_map(used, (Sint8 *)packet, work->blk_pat_size);
        result = syBtFlWrite(address + map_offset, packet,
                             work->blk_pat_size * FMD_PKT_LEN);
        if (result != work->blk_pat_size * FMD_PKT_LEN) {
            return FMD_ERR_WRITE;
        }
        work->blk_fre_adr = used;
        return FMD_OK;
    }
    return FMD_ERR_TYPE;
}

/* build the request's packet and put it in its slot. then append it to the
 * log, writing the map with one more clear bit before the packet.
 * work->blk_fre_adr counts the packet once the map is written. a packet write
 * that then fails still takes its place in the log.
 *
 * it returns FMD_OK, or FMD_ERR_WRITE when a write fails. for a full log it
 * returns FMD_ERR_FULL, with the packet only in its slot. for a bank that
 * isn't FMD_TYPE_NORMAL it returns FMD_ERR_TYPE and builds nothing */
static Sint32 flash_append_packet(FM_WRK *work)
{
    FM_PKTN *packet;
    Sint32 result;
    Sint32 offset;
    Sint32 map_offset;
    Uint16 crc;

    if (work->fmtype == FMD_TYPE_NORMAL) {
        packet = (FM_PKTN *)work->pkt_buf;
        packet->offset = work->exec_ofs;
        flash_copy_bytes(work->exec_buf, packet->data, FMD_PKT_NRM_DSIZE);
        crc = fmcalccrc(CHECKED_BYTES, (Uint8 *)packet);
        packet->chk = crc;
        offset = (work->exec_ofs + 1) * FMD_PKT_LEN;
        flash_copy_words(packet, (Uint8 *)work->blk_buf + offset, FMD_PKT_LEN);
        if (work->blk_fre_adr >= work->blk_pat_adr) {
            return FMD_ERR_FULL;
        }
        map_offset = (work->blk_pat_adr + 1) * FMD_PKT_LEN;
        flash_make_map(work->blk_fre_adr + 1,
                       (Sint8 *)work->blk_buf + map_offset, work->blk_pat_size);
        result = syBtFlWrite(work->blk_adr + map_offset,
                             (Uint8 *)work->blk_buf + map_offset,
                             work->blk_pat_size * FMD_PKT_LEN);
        if (result != work->blk_pat_size * FMD_PKT_LEN) {
            return FMD_ERR_WRITE;
        }
        offset = (work->blk_fre_adr + 1) * FMD_PKT_LEN;
        work->blk_fre_adr++;
        result = syBtFlWrite(work->blk_adr + offset, packet, FMD_PKT_LEN);
        if (result != FMD_PKT_LEN) {
            return FMD_ERR_WRITE;
        }
        return FMD_OK;
    }
    return FMD_ERR_TYPE;
}

/* copy the data in the request's slot to its buffer, even when the slot fails
 * its CRC. it returns FMD_OK, or FMD_ERR_DATA when the CRC fails. an erased
 * slot isn't checked. for a bank that isn't FMD_TYPE_NORMAL it returns
 * FMD_ERR_TYPE and copies nothing */
static Sint32 flash_read_packet(FM_WRK *work)
{
    FM_PKTN *slot;
    Uint16 crc;

    if (work->fmtype == FMD_TYPE_NORMAL) {
        slot = (FM_PKTN *)((Uint8 *)work->blk_buf +
                           ((work->exec_ofs + 1) * FMD_PKT_LEN));
        flash_copy_bytes(slot->data, work->exec_buf, FMD_PKT_NRM_DSIZE);
        if (slot->offset != FMD_EOS) {
            crc = fmcalccrc(CHECKED_BYTES, (Uint8 *)slot);
            if (slot->chk != crc) {
                return FMD_ERR_DATA;
            }
        }
        return FMD_OK;
    }
    return FMD_ERR_TYPE;
}

/* run the write's phase in work->exec_flag. it returns FMD_CONTINUE, with
 * exec_flag at the next phase, while one remains. otherwise it returns the
 * write's result */
static Sint32 flash_write_step(FM_WRK *work)
{
    Sint32 result;
    Sint32 appended;

    switch (work->exec_flag) {
    case PHASE_APPEND:
        appended = flash_append_packet(work);
        if (appended == FMD_ERR_FULL) {
            work->exec_flag = PHASE_ERASE;
            result = FMD_CONTINUE;
        } else {
            result = appended;
        }
        break;
    case PHASE_ERASE:
        result = syBtFlDeleteSct(work->blk_adr);
        if (result == SYD_BT_FL_ERR) {
            result = FMD_ERR_DELETE;
        } else {
            work->exec_flag = PHASE_STORE;
            result = FMD_CONTINUE;
        }
        break;
    case PHASE_STORE:
        result = flash_store_cache(work);
        break;
    default:
        result = FMD_ERR_WRITE;
        break;
    }
    return result;
}

Sint32 fmMngInit(Sint32 bank, void *workspace)
{
    SY_BT_FL_BLKINFO info;
    Sint32 result;
    FM_BLKHDR *header;

    if (bank < 1 || bank >= SYD_BT_FL_MAXBLOCK) {
        return FMD_ERR_BADBLK;
    }
    flash_active = &flash_storage;
    syBtFlGetInfo(bank, &info);
    flash_active->fmblock = bank;
    flash_active->blk_adr = info.fmaddr;
    flash_active->blk_size = info.size;
    flash_active->blk_pat_size =
        (flash_active->blk_size + (FMD_PAT_CLSIZE - 1)) >> MAP_SHIFT;
    flash_active->blk_pat_adr = (flash_active->blk_size >> PACKET_SHIFT) -
                                flash_active->blk_pat_size - 1;
    flash_active->blk_buf = workspace;
    flash_active->exec_mode = FMD_EXEC_IDLE;
    flash_active->exec_stat = FMD_STAT_IDLE;
    flash_active->exec_err = FMD_OK;
    result =
        syBtFlRead(flash_active->blk_adr, flash_active->pkt_buf, FMD_PKT_LEN);
    if (result == SYD_BT_FL_ERR) {
        return FMD_ERR_READ;
    }
    header = (FM_BLKHDR *)flash_active->pkt_buf;
    result = flash_bytes_equal(header->format_id, FMD_FORMATID,
                               FMD_FORMATID_SIZE - FMD_FORMATID_OPTSIZE);
    if (!result) {
        return FMD_ERR_FMTERR;
    }
    if (flash_active->fmblock != header->blockno) {
        return FMD_ERR_FMTERR;
    }
    flash_active->fmtype = header->type;
    if (flash_active->fmtype != FMD_TYPE_NORMAL &&
        flash_active->fmtype != FMD_TYPE_PROTECT) {
        return FMD_ERR_FMTERR;
    }
    flash_erase_cache(flash_active->blk_buf, flash_active->blk_size);
    result = flash_load_cache(flash_active);
    if (result != FMD_OK) {
        return result;
    }
    return FMD_OK;
}

Sint32 fmMngFormat(Sint32 format)
{
    FM_BLKHDR *header;
    Sint32 result;

    if (flash_active == NULL) {
        return FMD_ERR_INIT;
    }
    if (format != FMD_TYPE_NORMAL && format != FMD_TYPE_PROTECT) {
        return FMD_ERR_TYPE;
    }
    result = syBtFlDeleteSct(flash_active->blk_adr);
    if (result != SYD_BT_FL_OK) {
        return FMD_ERR_DELETE;
    }
    header = (FM_BLKHDR *)flash_active->pkt_buf;
    flash_copy_bytes((const Uint8 *)FMD_FORMATID, (Uint8 *)header->format_id,
                     FMD_FORMATID_SIZE);
    flash_active->fmtype = format;
    header->type = format;
    header->blockno = flash_active->fmblock;
    result = syBtFlWrite(flash_active->blk_adr, header, FMD_BLKHDR_SIZE);
    if (result != FMD_BLKHDR_SIZE) {
        return FMD_ERR_WRITE;
    }
    flash_erase_cache(flash_active->blk_buf, flash_active->blk_size);
    result = flash_load_cache(flash_active);
    if (result != FMD_OK) {
        return result;
    }
    return FMD_OK;
}

Sint32 fmMngRead(Sint32 offset, void *buf)
{
    if (flash_active == NULL) {
        return FMD_ERR_INIT;
    }
    if (flash_active->exec_mode != FMD_EXEC_IDLE) {
        return FMD_ERR_BUSY;
    }
    if (offset < 0 || offset >= flash_active->blk_pat_adr) {
        return FMD_ERR_BLKADR;
    }
    flash_active->exec_mode = FMD_EXEC_READ;
    flash_active->exec_stat = FMD_STAT_BUSY;
    flash_active->exec_ofs = offset;
    flash_active->exec_buf = buf;
    return FMD_OK;
}

Sint32 fmMngWrite(Sint32 offset, void *buf)
{
    if (flash_active == NULL) {
        return FMD_ERR_INIT;
    }
    if (flash_active->exec_mode != FMD_EXEC_IDLE) {
        return FMD_ERR_BUSY;
    }
    if (offset < 0 || offset >= flash_active->blk_pat_adr) {
        return FMD_ERR_BLKADR;
    }
    flash_active->exec_mode = FMD_EXEC_WRITE;
    flash_active->exec_stat = FMD_STAT_BUSY;
    flash_active->exec_ofs = offset;
    flash_active->exec_buf = buf;
    flash_active->exec_flag = PHASE_APPEND;
    return FMD_OK;
}

Sint32 fmMngExecServer(void)
{
    if (flash_active == NULL) {
        return FMD_STAT_IDLE;
    }
    switch (flash_active->exec_mode) {
    case FMD_EXEC_IDLE:
        break;
    case FMD_EXEC_READ: {
        Sint32 result = flash_read_packet(flash_active);

        flash_active->exec_mode = FMD_EXEC_IDLE;
        if (result != FMD_OK) {
            flash_active->exec_stat = FMD_STAT_ERR;
        } else {
            flash_active->exec_stat = FMD_STAT_COMPLETE;
        }
        flash_active->exec_err = result;
        break;
    }
    case FMD_EXEC_WRITE: {
        Sint32 result = flash_write_step(flash_active);

        if (result == FMD_CONTINUE) {
            break;
        }
        flash_active->exec_mode = FMD_EXEC_IDLE;
        if (result != FMD_OK) {
            flash_active->exec_stat = FMD_STAT_ERR;
        } else {
            flash_active->exec_stat = FMD_STAT_COMPLETE;
        }
        flash_active->exec_err = result;
        break;
    }
    default:
        flash_active->exec_mode = FMD_EXEC_IDLE;
        flash_active->exec_stat = FMD_STAT_IDLE;
        break;
    }
    return flash_active->exec_stat;
}

Sint32 fmMngGetErr(void)
{
    if (flash_active == NULL) {
        return FMD_ERR_INIT;
    }
    return flash_active->exec_err;
}

void fmMngFinish(void)
{
    flash_active = NULL;
}

Sint32 fmMngRefresh(void)
{
    Sint32 result;

    if (flash_active == NULL) {
        return FMD_ERR_INIT;
    }
    result = syBtFlDeleteSct(flash_active->blk_adr);
    if (result == SYD_BT_FL_ERR) {
        result = FMD_ERR_DELETE;
    } else {
        result = flash_store_cache(flash_active);
    }
    return result;
}

Sint32 fmMngGetFree(void)
{
    if (flash_active == NULL) {
        return FMD_ERR_INIT;
    }
    return flash_active->blk_pat_adr - flash_active->blk_fre_adr;
}
