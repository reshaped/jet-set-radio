/* the flash memory manager. it keeps packets of the caller's data in a
 * block of the flash, as a log */
#ifndef SG_FM_H
#define SG_FM_H
#include <sg_xpt.h>

/* the manager works on one bank at a time. a bank is a block of the flash,
 * and its number is syBtFlGetInfo's part. the caller reads and writes a bank
 * a packet at a time, by the packet's offset. the caller's workspace holds a
 * copy of the whole bank, so a read never touches the flash.
 *
 * on flash, a bank is packets of FMD_PKT_LEN bytes. a header comes first,
 * then a log, then a map of the log. a write appends its packet to the log.
 * a write the log has no room for erases the bank. it then writes back the
 * latest packet of each offset.
 *
 * a packet holds its offset, FMD_PKT_NRM_DSIZE bytes of the caller's data and
 * a CRC of FMD_PKT_NRM_CHKSIZE bytes. a packet never written reads as 0xff
 * bytes.
 *
 * the map takes one packet for every FMD_PAT_CLSIZE bytes of the bank,
 * rounded up. the log takes the packets the header and the map leave.
 * offsets run from 0 to one less than the log's packets */
#define FMD_PKT_LEN 64
#define FMD_PKT_NRM_DSIZE 60
#define FMD_PKT_NRM_CHKSIZE 2
#define FMD_PAT_CLSIZE 32768
/* what an erased packet's offset reads. a log ends at its first such
 * packet */
#define FMD_EOS 0xffff

/* a bank's header opens with the first FMD_FORMATID_SIZE bytes of
 * FMD_FORMATID, which leave out its NUL. the bank's number and its type
 * follow, a byte each, for FMD_BLKHDR_SIZE bytes in all. fmMngInit doesn't
 * compare the ID's last FMD_FORMATID_OPTSIZE bytes */
#define FMD_FORMATID "KATANA_FLASH____"
#define FMD_FORMATID_SIZE 16
#define FMD_FORMATID_OPTSIZE 4
#define FMD_BLKHDR_SIZE 18
/* the types a bank's header can give. the manager reads and writes the
 * packets of an FMD_TYPE_NORMAL bank only */
#define FMD_TYPE_NORMAL 0
#define FMD_TYPE_PROTECT 1

/* the request fmMngExecServer has to run: none, a read or a write */
#define FMD_EXEC_IDLE 0
#define FMD_EXEC_READ 1
#define FMD_EXEC_WRITE 2

/* what fmMngExecServer returns */
#define FMD_STAT_IDLE 0 /* no bank is open, or the bank has had no request */
#define FMD_STAT_COMPLETE 1 /* the last request finished with FMD_OK */
#define FMD_STAT_BUSY 2 /* a write has another phase to run */
#define FMD_STAT_ERR 3 /* the last request finished with an error */
/* a call's result, or a finished request's: FMD_OK or an error */
#define FMD_OK 0
#define FMD_ERR_READ (-1) /* a read of the flash failed */
#define FMD_ERR_WRITE (-2) /* a write to the flash failed */
#define FMD_ERR_DELETE (-3) /* the bank's erase failed */
#define FMD_ERR_DATA (-4) /* the packet fails its CRC */
#define FMD_ERR_BLKADR (-5) /* the bank has no such offset */
/* the type isn't an FMD_TYPE_ value, or the bank isn't FMD_TYPE_NORMAL */
#define FMD_ERR_TYPE (-6)
#define FMD_ERR_BADBLK (-7) /* the bank's number is outside 1 to 4 */
/* the header's ID, bank number or type is wrong */
#define FMD_ERR_FMTERR (-8)
#define FMD_ERR_BUSY (-9) /* a request is already in progress */
#define FMD_ERR_INIT (-11) /* the manager has no bank open */
/* results the manager keeps to itself, within a write */
#define FMD_ERR_FULL (-10) /* the log has no room for the packet */
#define FMD_CONTINUE 1 /* the write has another phase to run */

/* a bank's header, its first packet */
typedef struct FMS_BLK_HDR {
    char format_id[FMD_FORMATID_SIZE];
    Sint8 blockno; /* the bank's number */
    Sint8 type; /* the bank's FMD_TYPE_ */
    Sint8 reserved[FMD_PKT_LEN - FMD_BLKHDR_SIZE]; /* never written */
} FM_BLKHDR;

/* a packet. chk is the CRC of offset and data, as fmcalccrc computes it */
typedef struct FMS_PKT_NRM {
    Uint16 offset;
    Uint8 data[FMD_PKT_NRM_DSIZE];
    Uint16 chk;
} FM_PKTN;

/* the manager's record of the open bank. on flash, packet 0 is the header,
 * and packets 1 to blk_pat_adr are the log. the map starts at packet
 * blk_pat_adr + 1 */
typedef struct FMS_WORKAREA {
    Sint16 fmblock; /* the bank's number */
    /* the bank's FMD_TYPE_. fmMngInit stores the header's type here before
     * it checks the type */
    Sint16 fmtype;
    Sint32 blk_adr; /* the bank's address in the flash */
    Sint32 blk_size; /* the bank's size in bytes */
    /* the caller's workspace. it is laid out as the bank is. where the log
     * would be, it has a slot for each offset. the slot of offset n is the
     * workspace's packet n + 1. it holds the latest packet written at n. a
     * slot never written is 0xff bytes */
    void *blk_buf;
    Sint32 blk_fre_adr; /* how many packets the log holds */
    /* how many packets the log has room for, and so how many offsets the
     * bank has */
    Sint32 blk_pat_adr;
    /* how many packets the map takes. the map has a bit for each place in
     * the log, from each byte's most significant bit down. a place that
     * holds a packet has its bit clear. each place after the last packet has
     * its bit set */
    Sint32 blk_pat_size;
    Sint32 exec_mode; /* the request to run, an FMD_EXEC_ value */
    Sint32 exec_stat; /* what fmMngExecServer returns, an FMD_STAT_ value */
    Sint32 exec_flag; /* which phase a write runs next */
    Sint32 exec_ofs; /* the request's offset */
    Sint32 exec_err; /* the result of the last request that finished */
    void *exec_buf; /* the request's buffer */
    /* a packet read from the flash, or one built to be written to it */
    Sint8 pkt_buf[FMD_PKT_LEN];
} FM_WRK;

/* open bank, 1 to 4, and load it into workspace. workspace must be 4-byte
 * aligned and as large as the bank. the manager uses it until fmMngFinish,
 * or the next fmMngInit. a request in progress is dropped.
 *
 * it returns FMD_OK once the bank is loaded. for any other bank number it
 * returns FMD_ERR_BADBLK and changes nothing. every other error leaves the
 * bank open. FMD_ERR_FMTERR and FMD_ERR_READ leave the workspace without the
 * whole bank. FMD_ERR_TYPE means an FMD_TYPE_PROTECT bank, whose log
 * stays unread */
Sint32 fmMngInit(Sint32 bank, void *workspace);
/* erase the open bank and write it a header of type format, an FMD_TYPE_
 * value. then load the empty bank into the workspace. a request in progress
 * stays in progress.
 *
 * it returns FMD_OK for FMD_TYPE_NORMAL. for FMD_TYPE_PROTECT it formats the
 * bank all the same, and returns FMD_ERR_TYPE. for any other format it
 * returns FMD_ERR_TYPE before it erases anything. it returns FMD_ERR_INIT
 * with no bank open. it returns FMD_ERR_DELETE, FMD_ERR_WRITE or
 * FMD_ERR_READ when the flash fails */
Sint32 fmMngFormat(Sint32 format);
/* close the bank and drop its request. the workspace is the caller's again.
 * a write dropped between its erase and its write-back leaves the bank
 * erased */
void fmMngFinish(void);
/* fmMngRead asks for the data of the packet at offset to be copied to buf,
 * FMD_PKT_NRM_DSIZE bytes. fmMngWrite asks for as many bytes at buf to be
 * written as the packet at offset. fmMngExecServer copies the bytes on its
 * first call for the request, so buf must last until then.
 *
 * each returns FMD_OK when it takes the request. it returns FMD_ERR_INIT
 * with no bank open, and FMD_ERR_BUSY while a request is in progress. it
 * returns FMD_ERR_BLKADR for an offset the bank doesn't have */
Sint32 fmMngRead(Sint32 offset, void *buf);
Sint32 fmMngWrite(Sint32 offset, void *buf);
/* run the request's next step, and return an FMD_STAT_ value. a read takes
 * one call, and so does a write the log has room for. a write to a full log
 * takes three. the second call erases the bank, and the third writes the
 * workspace back. once a request has finished, fmMngGetErr returns its
 * result. a read whose packet fails its CRC copies the data all the same */
Sint32 fmMngExecServer(void);
/* the result of the last request that finished, or FMD_OK when none has
 * since fmMngInit. with no bank open it returns FMD_ERR_INIT */
Sint32 fmMngGetErr(void);
/* erase the open bank and write the workspace back. the header goes first,
 * then the latest packet of each offset as a new log. a request in progress
 * stays in progress.
 *
 * it returns FMD_OK once the log is written. for a bank that isn't
 * FMD_TYPE_NORMAL it returns FMD_ERR_TYPE, and leaves the bank erased. it
 * returns FMD_ERR_INIT with no bank open, and FMD_ERR_DELETE or
 * FMD_ERR_WRITE when the flash fails */
Sint32 fmMngRefresh(void);
/* how many more packets the log has room for, before a write must erase the
 * bank. with no bank open it returns FMD_ERR_INIT */
Sint32 fmMngGetFree(void);
/* a string that names the manager's version and build time */
extern const char *const fmgBuild;

/* the CRC-16 of the size bytes at data, as a packet's chk holds it. the
 * polynomial is 0x1021, most significant bit first, from a start of 0xffff.
 * it returns the CRC's 16 bits, each inverted. a size of 0 or less returns
 * 0 */
Uint32 fmcalccrc(Sint32 size, const Uint8 *data);

#endif
