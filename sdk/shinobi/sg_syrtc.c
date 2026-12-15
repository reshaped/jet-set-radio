/* the real-time clock: a count of seconds since the start of 1950, in the
 * AICA's clock registers */
#include <sg_chain.h>
#include <sg_syg2.h>
#include <sg_xpt.h>
#include <shinobi.h>

/* the clock's registers on the G2 bus: the count's high half, its low half
 * and the write enable. each half is the low RTC_HALF_BITS of its word */
#define RTC_HI ((void *)0xa0710000)
#define RTC_LO ((void *)0xa0710004)
#define RTC_WRITE_ENABLE ((void *)0xa0710008)
#define RTC_HALF_BITS 16
#define RTC_HALF_MASK 0xffff
/* the year the count starts, on its first second */
#define EPOCH_YEAR 1950

/* NEW_MOON is the count at a new moon, from which syRtcMakeAgeOfMoon
 * measures. LUNAR_MONTH and DAY_SECONDS are a lunar month and a day in
 * seconds */
#define NEW_MOON 0x5cb417d1
#define LUNAR_MONTH 0x26ee7f
#define DAY_SECONDS 86400
/* the readings syRtcGetAndCheckCount compares, and the matches in a row
 * syRtcGetCountForce waits for */
#define CHECK_READINGS 2
#define FORCE_READINGS 3
/* syRtcExecServer's priority on the vertical blank's chain, which calls its
 * handlers by ascending priority */
#define SERVER_PRIORITY 92

void syRtcDbgSetLogAddr(Uint32 begin, Uint32 limit);
void syRtcDbgWriteLog(Uint32 value);
Uint32 syRtcGetAndCheckCount(Uint32 previous);
Uint32 syRtcGetCountForce(void);
Sint32 syRtcAicaGetCount(Uint32 *count);
Sint32 syRtcAicaSetWriteFlag(void);
Sint32 syRtcAicaSetDateLo(Uint32 value);
Sint32 syRtcAicaSetDateHi(Uint32 value);
Uint8 syRtcMakeDayOfWeek(Uint16 year, Uint8 month, Uint8 day);
Uint8 syRtcMakeAgeOfMoon(SYS_RTC_DATE *date);

char *const sygRtcBuild = "\nsyRtc Ver 1.02 Build:May 31 1999 09:05:20\n";
/* the last count read, and the server's mode, RTC_STAT_ bits.
 * syRtcExecServer runs in the vertical blank interrupt, where it reads both
 * and writes the count. both are volatile, so each use loads them again */
volatile Uint32 sygRtcCount;
volatile Sint32 sygRtcStat;
SYCHAIN sygRtcChain;
/* nothing reads or writes it */
Sint32 sygRtcChangeStatFlag;
/* the next log word's address, and the address the log stops at */
Uint32 sygRtcDbgLogAddr;
Uint32 sygRtcDbgLogMax;

Sint32 syRtcInit(void)
{
    sygRtcCount = syRtcGetCountForce();
    sygRtcStat = 0;
    syRtcExecServer();
    /* @bug syRtcExecServer takes no parameters. the chain passes a null
     * argument */
    sygRtcChain = syChainAddHandler(SYD_CHAIN_EVENT_IML6_VBLANK,
                                    (void (*)(void *))syRtcExecServer,
                                    SERVER_PRIORITY, NULL);
    return 0;
}

void syRtcFinish(void)
{
    sygRtcCount = 0;
    syChainDeleteHandler(sygRtcChain);
}

void syRtcExecServer(void)
{
    if (!(sygRtcStat & RTC_STAT_DIRECT)) {
        sygRtcCount = syRtcGetAndCheckCount(sygRtcCount);
    }
    if (sygRtcStat & RTC_STAT_FULL_READ) {
        sygRtcCount = syRtcGetCountForce();
    }
}

Sint32 syRtcGetDate(SYS_RTC_DATE *date)
{
    Uint32 count;

    if ((sygRtcStat & RTC_STAT_DIRECT) == RTC_STAT_DIRECT) {
        count = syRtcGetCountForce();
        syRtcCountToDate(count, date);
        sygRtcCount = count;
    } else {
        syRtcCountToDate(sygRtcCount, date);
    }
    date->dayofweek = syRtcMakeDayOfWeek(date->year, date->month, date->day);
    date->ageofmoon = syRtcMakeAgeOfMoon(date);
    return sygRtcStat;
}

Sint32 syRtcSetDate(const SYS_RTC_DATE *date)
{
    Uint32 count;
    Sint32 err;
    Uint32 read;

    syRtcDateToCount(date, &count);
    err = syRtcAicaSetWriteFlag();
    if (err == 0) {
        err = syRtcAicaSetDateLo(count & RTC_HALF_MASK);
        if (err == 0) {
            err = syRtcAicaSetDateHi((count >> RTC_HALF_BITS) & RTC_HALF_MASK);
            if (err == 0) {
                /* the clock can tick between the writes and this reading,
                 * which may then be count + 1 */
                read = syRtcGetCountForce();
                if (read == count || read == count + 1) {
                    sygRtcCount = read;
                    err = 0;
                } else {
                    err = -1;
                }
            }
        }
    }
    return err;
}

void syRtcSetServerMode(Sint32 mode)
{
    sygRtcStat = mode;
}

Sint32 syRtcGetStat(void)
{
    return sygRtcStat;
}

Sint32 syRtcCompareDate(const SYS_RTC_DATE *date1, const SYS_RTC_DATE *date2)
{
    Uint32 count1;
    Uint32 count2;
    Sint32 order;

    syRtcDateToCount(date1, &count1);
    syRtcDateToCount(date2, &count2);
    if (count1 == count2) {
        order = 0;
    } else if (count1 > count2) {
        order = 1;
    } else {
        order = -1;
    }
    return order;
}

/* a year counts as a leap year where 4 divides it. that agrees with the
 * calendar through 2099, and a 32-bit count of seconds from EPOCH_YEAR ends
 * in 2086 */
void syRtcDateToCount(const SYS_RTC_DATE *date, Uint32 *count)
{
    Uint32 years;
    Uint32 days;
    /* the days of a common year before each month */
    Uint32 days_before[12] = {0,   31,  59,  90,  120, 151,
                              181, 212, 243, 273, 304, 334};

    years = date->year - EPOCH_YEAR;
    /* add the leap years from EPOCH_YEAR through date's year. the + 2 counts
     * from 1948, the last leap year before EPOCH_YEAR */
    days = (years * 365) + ((years + 2) / 4);
    if ((years + 2) % 4 == 0 && date->month <= 2) {
        days--;
    }
    days += days_before[date->month - 1];
    days += date->day - 1;
    *count = ((((((days * 24) + date->hour) * 60) + date->minute) * 60) +
              date->second);
}

void syRtcCountToDate(Uint32 count, SYS_RTC_DATE *date)
{
    Uint32 rest;
    Uint32 years;
    Uint32 days;
    Uint32 month;
    Uint32 days_before[12] = {0,   31,  59,  90,  120, 151,
                              181, 212, 243, 273, 304, 334};

    date->second = count % 60;
    count /= 60;
    rest = count;
    date->minute = rest % 60;
    rest /= 60;
    date->hour = rest % 24;
    rest /= 24;
    years = rest / 365;
    days = rest % 365;
    /* rest becomes the leap days before the year EPOCH_YEAR + years */
    rest = (years + 1) / 4;
    if (rest <= days) {
        days -= rest;
        date->year = years + EPOCH_YEAR;
    } else {
        date->year = years + (EPOCH_YEAR - 1);
        days += 365 - rest;
        if (date->year % 4 == 0) {
            days++;
        }
    }
    month = 1;
    if (date->year % 4 == 0) {
        if (days >= days_before[1]) {
            for (month = 2; month < 12; month++) {
                if (days < days_before[month] + 1) {
                    break;
                }
            }
        }
    } else {
        for (month = 1; month < 12; month++) {
            if (days < days_before[month]) {
                break;
            }
        }
    }
    date->month = month;
    date->day = days - days_before[month - 1] + 1;
    if (date->year % 4 == 0 && date->month > 2) {
        date->day--;
    }
    date->dayofweek = syRtcMakeDayOfWeek(date->year, date->month, date->day);
    date->ageofmoon = syRtcMakeAgeOfMoon(date);
}

/* read the count CHECK_READINGS times, and return it where the readings
 * agree. where they differ, return previous. a reading that fails counts as
 * previous */
Uint32 syRtcGetAndCheckCount(Uint32 previous)
{
    Uint32 readings[CHECK_READINGS];
    Uint32 count;
    Sint32 i;
    Sint32 changed;

    count = previous;
    for (i = 0; i < CHECK_READINGS; i++) {
        if (syRtcAicaGetCount(&readings[i]) != 0) {
            readings[i] = previous;
        }
    }
    changed = 0;
    for (i = 0; i < CHECK_READINGS - 1; i++) {
        if (readings[i] != readings[i + 1]) {
            changed = 1;
            break;
        }
    }
    if (changed == 0) {
        count = readings[0];
    }
    return count;
}

/* return the count once FORCE_READINGS readings in a row have matched the
 * first reading that succeeded. a reading that fails or differs starts the
 * run again */
Uint32 syRtcGetCountForce(void)
{
    Sint32 i;
    Sint32 err;
    Sint32 done;
    Uint32 first;
    Uint32 next;

    done = 0;
    do {
        err = syRtcAicaGetCount(&first);
        if (err == 0) {
            done = 1;
        }
    } while (done == 0);
    if (done == 0) {
        return -1;
    }
    done = 0;
    do {
        for (i = 0; i < FORCE_READINGS; i++) {
            /* @bug first never takes a new reading. once the clock ticks
             * past it, no reading matches, and syRtcGetCountForce loops
             * forever */
            if (syRtcAicaGetCount(&next) != 0) {
                break;
            } else if (first != next) {
                break;
            }
            first = next;
        }
        if (i == FORCE_READINGS) {
            done = 1;
        }
    } while (done == 0);
    return next;
}

Sint32 syRtcAicaGetCount(Uint32 *count)
{
    Uint32 halves[2];

    if (syG2Read(RTC_HI, halves, SYE_G2_DATA_WIDTH_32BIT, 2,
                 SYE_G2_ADR_MODE_ADD, SYE_G2_ADR_MODE_ADD) != 0) {
        return -1;
    }
    *count = ((halves[0] << RTC_HALF_BITS) & 0xffff0000) |
             (halves[1] & RTC_HALF_MASK);
    syRtcDbgWriteLog(halves[0]);
    syRtcDbgWriteLog(halves[1]);
    return 0;
}

Sint32 syRtcAicaSetWriteFlag(void)
{
    union {
        Uint16 low;
        Uint32 word;
    } enable;

    enable.low = 1;
    /* @bug syG2Write sends four bytes but only the low half of enable is
     * initialized */
    syG2Write(&enable, RTC_WRITE_ENABLE, SYE_G2_DATA_WIDTH_32BIT, 1,
              SYE_G2_ADR_MODE_FIX, SYE_G2_ADR_MODE_FIX);
    return 0;
}

Sint32 syRtcAicaSetDateLo(Uint32 value)
{
    syG2Write(&value, RTC_LO, SYE_G2_DATA_WIDTH_32BIT, 1, SYE_G2_ADR_MODE_FIX,
              SYE_G2_ADR_MODE_FIX);
    return 0;
}

Sint32 syRtcAicaSetDateHi(Uint32 value)
{
    syG2Write(&value, RTC_HI, SYE_G2_DATA_WIDTH_32BIT, 1, SYE_G2_ADR_MODE_FIX,
              SYE_G2_ADR_MODE_FIX);
    return 0;
}

/* the day of the week, 0 for Sunday. like syRtcDateToCount, the formula takes
 * every fourth year for a leap year */
Uint8 syRtcMakeDayOfWeek(Uint16 year, Uint8 month, Uint8 day)
{
    if (month <= 2) {
        year--;
        month += 12;
    }
    return ((year / 4) + (((month * 13) + 8) / 5) + year + day - 15) % 7;
}

/* the moon's age on date: the whole days since the last new moon, 0 to 29 */
Uint8 syRtcMakeAgeOfMoon(SYS_RTC_DATE *date)
{
    Uint32 count;
    Uint32 phase;

    syRtcDateToCount(date, &count);
    if (count >= NEW_MOON) {
        phase = count - NEW_MOON;
        phase %= LUNAR_MONTH;
    } else {
        phase = NEW_MOON - count;
        phase %= LUNAR_MONTH;
        /* @bug a count whole lunar months before NEW_MOON leaves phase 0
         * here. it becomes LUNAR_MONTH, and the age 29, not 0 */
        phase = LUNAR_MONTH - phase;
    }
    return phase / DAY_SECONDS;
}

void syRtcDbgSetLogAddr(Uint32 begin, Uint32 limit)
{
    if (sygRtcStat & RTC_STAT_LOG) {
        sygRtcDbgLogAddr = begin;
        sygRtcDbgLogMax = limit;
    }
}

void syRtcDbgWriteLog(Uint32 value)
{
    if (sygRtcStat & RTC_STAT_LOG) {
        if (sygRtcDbgLogAddr < sygRtcDbgLogMax) {
            *(Uint32 *)sygRtcDbgLogAddr = value;
            sygRtcDbgLogAddr += 4;
        }
    }
}
