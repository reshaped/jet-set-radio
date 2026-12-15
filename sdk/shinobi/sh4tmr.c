/* the SH-4's timer unit. timer 0 is a free-running count, timer 1 a one-shot
 * interrupt and timer 2 the general-purpose timer */
#include <sg_xpt.h>
#include <shinobi.h>

/* the timer unit's registers, by their SH-4 names: the output control and
 * start registers, then each timer's constant, count and control registers */
#define TOCR (*(volatile Uint8 *)0xffd80000)
#define TSTR (*(volatile Sint8 *)0xffd80004)
#define TCOR0 (*(volatile Uint32 *)0xffd80008)
#define TCNT0 (*(volatile Uint32 *)0xffd8000c)
#define TCR0 (*(volatile Uint16 *)0xffd80010)
#define TCOR1 (*(volatile Uint32 *)0xffd80014)
#define TCNT1 (*(volatile Uint32 *)0xffd80018)
#define TCR1 (*(volatile Sint16 *)0xffd8001c)
#define TCOR2 (*(volatile Uint32 *)0xffd80020)
#define TCNT2 (*(volatile Uint32 *)0xffd80024)
#define TCR2 (*(volatile Sint16 *)0xffd80028)

/* each timer's start bit, in TSTR */
#define STR0 0x1
#define STR1 0x2
#define STR2 0x4
/* a TCR's bits. UNF is set at an underflow, and UNIE enables the underflow's
 * interrupt. TPSC selects the count's clock, an SYD_TMR_CLOCK_ */
#define UNF 0x100
#define UNIE 0x20
#define TPSC 0x7

/* the interrupt priority register that holds timer 1's field and timer 2's.
 * syTmrInt1SetEx and syTmrGenSetInt, given a handler, set all four bits of
 * their timer's field: priority 15 */
#define IPRA (*(volatile Sint16 *)0xffd00004)
#define IPRA_TMU1 0x0f00
#define IPRA_TMU2 0x00f0

#define COUNT_MAX 0xffffffff

/* a tick's length under each clock, in hundredths of a microsecond. a tick
 * lasts the clock's divisor in cycles of the 50 MHz peripheral clock. a
 * cycle lasts 2 hundredths. timer 0 counts under SYD_TMR_CLOCK_P64, whose
 * TICK_P64 is 1 << TICK_P64_SHIFT */
#define HUNDREDTHS_PER_US 100
#define TICK_P4 8
#define TICK_P16 32
#define TICK_P64 128
#define TICK_P64_SHIFT 7
#define TICK_P256 512
#define TICK_P1024 2048

typedef void (*timer_func)(void *arg);

const char *const sygTmrBuild = "\nsyTmr Ver 1.04 Build:Apr 26 1999 14:43:51\n";

static timer_func timer_one_shot_func;
static void *timer_one_shot_arg;
static timer_func timer_gen_func;
static void *timer_gen_arg;

static void timer_one_shot_handler(void);
static void timer_gen_handler(void);

void syTmrInit(void)
{
    TOCR = 0;
    TSTR &= ~STR0;
    TCR0 = SYD_TMR_CLOCK_P64;
    TCOR0 = COUNT_MAX;
    TCNT0 = COUNT_MAX;
    TSTR |= STR0;
}

Uint32 syTmrGetCount(void)
{
    return COUNT_MAX - (Uint32)TCNT0;
}

Uint32 syTmrDiffCount(Uint32 count1, Uint32 count2)
{
    return count2 - count1;
}

/* count is split at HUNDREDTHS_PER_US, and syTmrMicroToCount's micro at
 * TICK_P64. no product then passes 32 bits unless the result does */
Uint32 syTmrCountToMicro(Uint32 count)
{
    return ((count / HUNDREDTHS_PER_US) * TICK_P64) +
           ((count % HUNDREDTHS_PER_US) * TICK_P64 / HUNDREDTHS_PER_US);
}

Uint32 syTmrMicroToCount(Uint32 micro)
{
    return ((micro >> TICK_P64_SHIFT) * HUNDREDTHS_PER_US) +
           ((micro & (TICK_P64 - 1)) * HUNDREDTHS_PER_US >> TICK_P64_SHIFT);
}

Sint32 syTmrInt1Set(Uint32 count, void (*func)(void *), void *arg)
{
    return syTmrInt1SetEx(count, func, arg, SYD_TMR_CLOCK_P64);
}

Sint32 syTmrInt1SetEx(Uint32 count, void (*func)(void *), void *arg,
                      SY_TMR_CLOCK clock)
{
    if (TSTR & STR1) {
        return SYD_TMR_ERR_EXIST;
    }
    TOCR = 0;
    TSTR &= ~STR1;
    TCR1 = clock;
    if (func != NULL) {
        USER_VECT(SYD_INT_EVENT_TUNI1) = (Uint32)timer_one_shot_handler;
        timer_one_shot_func = func;
        timer_one_shot_arg = arg;
        TCR1 |= UNIE;
        IPRA = (IPRA & ~IPRA_TMU1) | IPRA_TMU1;
        TCR1 &= ~UNF;
    }
    TCOR1 = count;
    TCNT1 = count;
    TSTR |= STR1;
    if (func == NULL) {
        while (!(TCR1 & UNF)) {
        }
        TSTR &= ~STR1;
        TCR1 &= ~UNF;
    }
    return SYD_TMR_ERR_OK;
}

void syTmrInt1Cancel(void)
{
    TSTR &= ~STR1;
    TCR1 &= ~UNIE;
}

static void timer_one_shot_handler(void)
{
    TSTR &= ~STR1;
    TCR1 &= ~UNIE;
    TCR1 &= ~UNF;
    timer_one_shot_func(timer_one_shot_arg);
}

static void timer_gen_handler(void)
{
    TSTR &= ~STR2;
    TCR2 &= ~UNIE;
    TCR2 &= ~UNF;
    timer_gen_func(timer_gen_arg);
}

void syTmrGenStart(void)
{
    TOCR = 0;
    TSTR |= STR2;
}

void syTmrGenStop(void)
{
    TSTR &= ~STR2;
}

void syTmrGenSetInt(void (*func)(void *), void *arg)
{
    Sint8 started;

    started = TSTR;
    TSTR &= ~STR2;
    if (func != NULL) {
        USER_VECT(SYD_INT_EVENT_TUNI2) = (Uint32)timer_gen_handler;
        timer_gen_func = func;
        timer_gen_arg = arg;
        TCR2 |= UNIE;
        IPRA = (IPRA & ~IPRA_TMU2) | IPRA_TMU2;
        TCR2 &= ~UNF;
    }
    TSTR = started;
    if (func == NULL) {
        TOCR = 0;
        TSTR |= STR2;
        while (!(TCR2 & UNF)) {
        }
        TSTR &= ~STR2;
        TCR2 &= ~UNF;
    }
}

void syTmrGenCancelInt(void)
{
    Sint8 started;

    started = TSTR;
    TSTR &= ~STR2;
    TCR2 &= ~UNIE;
    TSTR = started;
}

void syTmrGenSetClock(SY_TMR_CLOCK clock)
{
    Sint8 started;

    if (clock != SYD_TMR_CLOCK_P4 && clock != SYD_TMR_CLOCK_P16 &&
        clock != SYD_TMR_CLOCK_P64 && clock != SYD_TMR_CLOCK_P256 &&
        clock != SYD_TMR_CLOCK_P1024) {
        clock = SYD_TMR_CLOCK_P64;
    }
    started = TSTR;
    TSTR &= ~STR2;
    TCR2 = (TCR2 & ~TPSC) | clock;
    TSTR = started;
}

void syTmrGenSetCount(Uint32 count)
{
    Sint8 started;

    started = TSTR;
    TSTR &= ~STR2;
    TCOR2 = COUNT_MAX;
    TCNT2 = -count;
    TSTR = started;
}

Uint32 syTmrGenGetCount(void)
{
    return COUNT_MAX - (Uint32)TCNT2;
}

/* the microseconds in count ticks of clock. scale is a tick's length, and a
 * clock no case names counts as SYD_TMR_CLOCK_P64. syTmrGenMicroToCount
 * converts back alike, and each splits its products as syTmrCountToMicro
 * does */
Uint32 syTmrGenCountToMicro(Uint32 count, SY_TMR_CLOCK clock)
{
    Uint32 scale;

    switch (clock) {
    case SYD_TMR_CLOCK_P4:
        scale = TICK_P4;
        break;
    case SYD_TMR_CLOCK_P16:
        scale = TICK_P16;
        break;
    case SYD_TMR_CLOCK_P256:
        scale = TICK_P256;
        break;
    case SYD_TMR_CLOCK_P1024:
        scale = TICK_P1024;
        break;
    default:
        scale = TICK_P64;
        break;
    }
    return ((count / HUNDREDTHS_PER_US) * scale) +
           ((count % HUNDREDTHS_PER_US) * scale / HUNDREDTHS_PER_US);
}

Uint32 syTmrGenMicroToCount(Uint32 micro, SY_TMR_CLOCK clock)
{
    Uint32 scale;

    switch (clock) {
    case SYD_TMR_CLOCK_P4:
        scale = TICK_P4;
        break;
    case SYD_TMR_CLOCK_P16:
        scale = TICK_P16;
        break;
    case SYD_TMR_CLOCK_P256:
        scale = TICK_P256;
        break;
    case SYD_TMR_CLOCK_P1024:
        scale = TICK_P1024;
        break;
    default:
        scale = TICK_P64;
        break;
    }
    return ((micro / scale) * HUNDREDTHS_PER_US) +
           ((micro % scale) * HUNDREDTHS_PER_US / scale);
}

Uint32 syTmrGenDiffCount(Uint32 count1, Uint32 count2)
{
    return syTmrDiffCount(count1, count2);
}
