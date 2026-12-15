#ifdef NONMATCHING
#include <shinobi.h>
#endif
#include "save/card.h"

/* buSaveFile's flag to read a file back after writing it, the SDK's
 * BUD_FLAG_VERIFY. write_card ORs it with COPY_DISABLED, or with 0 */
#define VERIFY_WRITE 0x80000000U

/* timestamp is the time a write stamps its file with. read_timestamp sets
 * all of it from the console's clock before each write. so the initial date
 * reaches no card */
#ifdef NONMATCHING
static BUS_TIME timestamp = {1998, 12, 31, 23, 59, 59, 4};

static inline void read_timestamp(SYS_RTC_DATE *date)
{
    syRtcGetDate(date);
    timestamp.year = date->year;
    timestamp.month = date->month;
    timestamp.day = date->day;
    timestamp.hour = date->hour;
    timestamp.minute = date->minute;
    timestamp.second = date->second;
    timestamp.dayofweek = date->dayofweek;
}

int write_card(int drive, const char *file, void *data, int blocks,
               int allow_copy)
{
    SYS_RTC_DATE date;
    if (blocks <= 0) {
        return BUD_ERR_INVALID_PARAM;
    }
    read_timestamp(&date);
    return buSaveFile(drive, file, data, (Uint32)blocks, &timestamp,
                      (allow_copy ? 0U : (Uint32)COPY_DISABLED) | VERIFY_WRITE);
}

int write_card_program(int drive, const char *file, void *data, int blocks)
{
    SYS_RTC_DATE date;
    if (blocks <= 0) {
        return BUD_ERR_INVALID_PARAM;
    }
    read_timestamp(&date);
    return buSaveExecFile(drive, file, data, (Uint32)blocks, &timestamp,
                          VERIFY_WRITE);
}
#else
/* the original declares the SDK's calls itself. RtcDate is the SDK's
 * SYS_RTC_DATE, field for field */
typedef struct {
    volatile CardTime time;
    unsigned char moon_age;
} RtcDate;

int syRtcGetDate(RtcDate *);
int buSaveFile(int drive, const char *file, void *data, unsigned blocks,
               CardTime *time, unsigned flags);
int buSaveExecFile(int drive, const char *file, void *data, unsigned blocks,
                   CardTime *time, unsigned flags);

/* with volatile here and on RtcDate's time, read_timestamp loads and stores
 * each field once, in source order */
static volatile CardTime timestamp = {1998, 12, 31, 23, 59, 59, 4};

static inline void read_timestamp(RtcDate *date)
{
    unsigned year;
    syRtcGetDate(date);
    year = date->time.year;
    timestamp.year = year;
    timestamp.month = date->time.month;
    timestamp.day = date->time.day;
    timestamp.hour = date->time.hour;
    timestamp.minute = date->time.minute;
    timestamp.second = date->time.second;
    timestamp.weekday = date->time.weekday;
}

int write_card(int drive, const char *file, void *data, int blocks,
               int allow_copy)
{
    RtcDate date;
    read_timestamp(&date);
    return buSaveFile(drive, file, data, blocks, (CardTime *)&timestamp,
                      (allow_copy ? 0 : COPY_DISABLED) | VERIFY_WRITE);
}

int write_card_program(int drive, const char *file, void *data, int blocks)
{
    RtcDate date;
    read_timestamp(&date);
    return buSaveExecFile(drive, file, data, blocks, (CardTime *)&timestamp,
                          VERIFY_WRITE);
}
#endif
