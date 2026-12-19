/* Crash screen drawn directly into scanout VRAM without heap or PVR calls. */
#if defined(DREAMCAST) || defined(CRASH_TEST)
#include "crash.h"
#include "port.h"
#include "stages/stage_time.h"
#include "task/stage.h"
#include <shine/dc_hw.h>

extern volatile Int _nj_fatal_err_callback_;

#ifdef DREAMCAST
#include <machine.h>
/* Only the timer calls are needed here. shinobi.h and the game disagree
 * on the C type of the free-running counter. */
Sint32 syTmrInt1Set(Uint32 count, void (*func)(void *), void *arg);
void syTmrInt1Cancel(void);

#define REG(address) (*(volatile Uint32 *)(address))
#define FB_R_CTRL REG(0xa05f8044)
#define FB_R_SOF1 REG(0xa05f8050)
#define FB_R_SOF2 REG(0xa05f8054)
#define TEA REG(0xff00000c)
#define TRA REG(0xff000020)
#define EXPEVT REG(0xff000024)
#define VIDEO_RAM ((volatile Uint32 *)0xa5000000)
/* read the RAM at address through P1 or P2, which the TLB doesn't translate.
 * so a read here can't raise another TLB miss */
#define P1 0x80000000U
#define UNMAPPED(type, address) (*(const volatile type *)((address) | P1))
#endif

/* the registers crash.s and Shinobi's syIntMasterISR push, fpscr at the
 * lowest address. handler_sr is SR as the handler runs, and sr is SR as the
 * exception or interrupt found it. an exception selects bank 1, so r[0] to
 * r[7] are bank 1's. where the code that failed ran in bank 0, the screen
 * shows that bank's R0 to R7 instead */
typedef struct {
    Uint32 fpscr, fpul, handler_sr, r[15];
    Uint32 macl, mach, vbr, gbr, pr, pc, sr;
} Frame;

#define EXPEVT_TRAPA 0x160
/* a cell is DOTS_ACROSS by DOTS_DOWN dots. it holds a 3 by 5 glyph, then a
 * blank column and row */
#define DOTS_ACROSS 4
#define DOTS_DOWN 6

enum {
    SR_RB = 0x20000000,
    WIDTH = 640,
    LEFT = 44,
    TOP = 68,
    /* a dot is SCALE pixels square */
    SCALE = 3,
    CELL_W = DOTS_ACROSS * SCALE,
    CELL_H = DOTS_DOWN * SCALE,
    COLUMNS = 46,
    ROWS = 19,
    VRAM_BYTES = 8 * 1024 * 1024,
    STACK_WORDS = 512,
    MAX_CALLERS = 12,
    STARTUP_SECONDS = 30,
    STALL_SECONDS = 10
};

static char screen[ROWS][COLUMNS];

/* return c's 3 by 5 glyph, an octal digit to a row, the top row first. a
 * digit's high bit is its row's left dot. a character with no glyph gets 0, a
 * blank */
static Uint16 glyph(char c)
{
    static const Uint16 numbers[] = {075557, 026227, 071747, 071717, 055711,
                                     074717, 074757, 071111, 075757, 075717};
    static const Uint16 letters[] = {
        025755, 065656, 074447, 065556, 074647, 074644, 074557, 055755, 072227,
        011157, 055655, 044447, 057755, 057775, 075557, 075744, 075571, 065655,
        074717, 072222, 055557, 055552, 055775, 055255, 055222, 071247};

    if (c >= '0' && c <= '9') {
        return numbers[c - '0'];
    }
    if (c >= 'A' && c <= 'Z') {
        return letters[c - 'A'];
    }
    return c == '+' ? 002720 : 0;
}

/* FB_R_CTRL's depth field */
#define FB_DEPTH_SHIFT 2
#define FB_DEPTH_MASK 3

/* draw the characters in screen into the frame buffer at video. field1 and
 * field2 are the fields' starts, FB_R_SOF1 and FB_R_SOF2. interlaced fields
 * take alternate lines of one buffer, so one draw from the lower start covers
 * both. draw starts at field1 when field2 is 0. control is FB_R_CTRL, whose
 * depth field gives a pixel's bytes. every store is 32 bits, even at 24-bit
 * depth, since each cell starts on a word */
static void draw(volatile Uint32 *video, Uint32 control, Uint32 field1,
                 Uint32 field2)
{
    static const Uint8 pixel_bytes[] = {2, 2, 3, 4};
    unsigned bytes = pixel_bytes[(control >> FB_DEPTH_SHIFT) & FB_DEPTH_MASK];
    unsigned stride = WIDTH * bytes / 4;
    unsigned words = CELL_W * bytes / 4;

    field1 &= VRAM_BYTES - 4;
    field2 &= VRAM_BYTES - 4;
    if (field2 && field2 < field1) {
        field1 = field2;
    }
    if (field1 > VRAM_BYTES - (TOP + ROWS * CELL_H) * WIDTH * bytes) {
        return;
    }
    video += field1 / 4 + TOP * stride + LEFT * bytes / 4;
    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLUMNS; x++) {
            volatile Uint32 *out = video + y * CELL_H * stride + x * words;
            unsigned bits = glyph(screen[y][x]);
            for (int row = 0; row < DOTS_DOWN; row++) {
                Uint32 pixels[CELL_W];
                Uint8 *p = (Uint8 *)pixels;
                for (int dot = 0; dot < DOTS_ACROSS; dot++) {
                    Uint8 value = dot < 3 && (bits & (040000 >> dot)) ? 255 : 0;
                    for (unsigned i = 0; i < SCALE * bytes; i++) {
                        *p++ = value;
                    }
                }
                for (int i = 0; i < SCALE; i++) {
                    for (unsigned j = 0; j < words; j++) {
                        out[j] = pixels[j];
                    }
                    out += stride;
                }
                bits <<= 3;
            }
        }
    }
}

static void text(int row, int column, const char *s)
{
    while (*s && column < COLUMNS) {
        screen[row][column++] = *s++;
    }
}

static void hex(int row, int column, Uint32 value, int digits)
{
    while (digits) {
        screen[row][column + --digits] = "0123456789ABCDEF"[value & 15];
        value >>= 4;
    }
}

static const char *cause(Uint32 code)
{
    switch (code) {
    case 0x040:
    case 0x060:
        return "TLB MISS";
    case 0x080:
        return "INITIAL PAGE WRITE";
    case 0x0a0:
    case 0x0c0:
        return "PAGE PROTECTION";
    case 0x0e0:
        return "ADDRESS ERROR ON READ OR FETCH";
    case 0x100:
        return "ADDRESS ERROR ON WRITE";
    case 0x120:
        return "FPU EXCEPTION";
    case EXPEVT_TRAPA:
        return "TRAPA";
    case 0x180:
        return "ILLEGAL INSTRUCTION";
    case 0x1a0:
        return "ILLEGAL DELAY SLOT";
    case 0x1c0:
        return "NMI";
    case 0x1e0:
        return "USER BREAK";
    case 0x800:
    case 0x820:
        return "FPU DISABLED";
    default:
        return code >= 0x200 ? "UNHANDLED INTERRUPT" : "EXCEPTION";
    }
}

/* the top byte of a system RAM address in P1, P2 and P0 */
#define RAM_P1 0x8c
#define RAM_P2 0xac
#define RAM_P0 0x0c

/* whether address lies in system RAM, through P0, P1 or P2 */
static int in_ram(Uint32 address)
{
    Uint32 view = address >> 24;
    return view == RAM_P1 || view == RAM_P2 || view == RAM_P0;
}

/* the opcode bits of a JSR or BSRF but Rn, and of a BSR but its
 * displacement */
#define REGISTER_CALL_BITS 0xf0ff
#define JSR_OPCODE 0x400b
#define BSRF_OPCODE 0x0003
#define BSR_BITS 0xf000
#define BSR_OPCODE 0xb000

/* whether address could be a return address. such an address is even and in
 * RAM, 4 bytes past a JSR, BSRF or BSR. the call's delay slot fills the bytes
 * between */
static int return_address(Uint32 address)
{
    if ((address & 1) || !in_ram(address) || !in_ram(address - 4)) {
        return 0;
    }
    Uint16 op = UNMAPPED(Uint16, address - 4);
    return (op & REGISTER_CALL_BITS) == JSR_OPCODE ||
           (op & REGISTER_CALL_BITS) == BSRF_OPCODE ||
           (op & BSR_BITS) == BSR_OPCODE;
}

static void callers(Uint32 sp)
{
    unsigned count = 0;
    text(12, 2, "POSSIBLE CALLERS   +OFFSET FROM SP");
    if ((sp & 3) || !in_ram(sp)) {
        text(13, 2, "INVALID STACK POINTER");
        return;
    }
    for (unsigned i = 0; i < STACK_WORDS && count < MAX_CALLERS; i++) {
        Uint32 address = sp + i * 4;
        if (!in_ram(address)) {
            break;
        }
        Uint32 word = UNMAPPED(Uint32, address);
        if (return_address(word)) {
            int row = 13 + count / 3, column = 2 + count % 3 * 15;
            text(row, column, "+");
            hex(row, column + 1, i * 4, 3);
            hex(row, column + 5, word, 8);
            count++;
        }
    }
    if (!count) {
        text(13, 2, "NONE FOUND");
    }
}

static void clear_screen(void)
{
    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLUMNS; x++) {
            screen[y][x] = ' ';
        }
    }
    text(1, 2, "JET SET RADIO");
}

static volatile int drive_error, drive_detail;
static volatile unsigned drive_fad;

void crash_disc_error(int error, int detail, unsigned fad)
{
    drive_detail = detail;
    drive_fad = fad;
    drive_error = error;
}

static void last_read(unsigned row)
{
    if (drive_error) {
        text(row, 2, "LAST GD          EXT          FAD");
        hex(row, 10, drive_error, 8);
        hex(row, 23, drive_detail, 8);
        hex(row, 36, drive_fad, 8);
    }
}

/* Sample the main loop independently of the display interrupt. A rising
 * update or draw count on a frozen picture means the CPU is still running. */
static void graphics_status(void)
{
    const volatile Presentation *p = &presentation;
    const volatile ShineHwStats *st = shine_hw_stats();
    text(3, 2, "UPD           DRAW           SHOW");
    hex(3, 6, p->ticks, 8);
    hex(3, 21, p->pictures, 8);
    hex(3, 36, st->shown, 8);
    text(6, 2, "BLANK           TA    GPU    FLIP    ERR");
    hex(6, 8, st->blanks, 8);
    hex(6, 21, st->ta_busy, 1);
    hex(6, 28, st->core_busy, 1);
    hex(6, 36, st->flip_pending, 1);
    hex(6, 43, (Uint32)_nj_fatal_err_callback_, 2);
    text(11, 2, "SENT    DONE    BANK   DISP    READY");
    hex(11, 7, st->lists_sent, 2);
    hex(11, 15, st->lists_done, 2);
    hex(11, 23, st->active_ta_bank, 1);
    hex(11, 30, st->display_fb, 2);
    hex(11, 39, st->ready_count, 2);
}

static void task_heap_report(unsigned id, unsigned bytes, unsigned total,
                             unsigned largest)
{
    clear_screen();
    text(1, 18, "TASK HEAP ERROR");
    text(2, 2, "TASK            BYTES");
    hex(2, 7, id, 8);
    hex(2, 24, bytes, 8);
    text(4, 2, "TOTAL FREE           LARGEST");
    hex(4, 13, total, 8);
    hex(4, 31, largest, 8);
    graphics_status();
    last_read(18);
}

static void collision_heap_report(unsigned kind, unsigned bytes, unsigned total,
                                  unsigned largest)
{
    clear_screen();
    text(1, 18, "COLLISION HEAP ERROR");
    text(2, 2, "POOL            BYTES");
    hex(2, 7, kind, 8);
    hex(2, 24, bytes, 8);
    text(4, 2, "TOTAL FREE           LARGEST");
    hex(4, 13, total, 8);
    hex(4, 31, largest, 8);
    graphics_status();
    text(17, 2, "STAGE        AREA        TICK");
    hex(17, 8, stage_number, 4);
    hex(17, 20, stage_area, 4);
    hex(17, 32, stage_elapsed, 8);
    last_read(18);
}

static void dma_report(Uint32 source, Uint32 remaining, Uint32 control)
{
    clear_screen();
    text(1, 18, "HANG");
    text(2, 2, "TA DMA RESET TIMEOUT");
    graphics_status();
    text(7, 2, "SRC           LEFT           CHCR");
    hex(7, 6, source, 8);
    hex(7, 21, remaining, 8);
    hex(7, 36, control, 8);
    last_read(18);
}

static void report(const Frame *f, Uint32 sp, const Uint32 bank[8], Uint32 code,
                   Uint32 detail, const char *hang)
{
    static const char *const groups[] = {"R00", "R04", "R08", "R12"};
    clear_screen();
    graphics_status();
    text(1, 18, hang ? "HANG" : "CRASH");
    if (hang) {
        text(2, 2, hang);
    } else {
        hex(2, 2, code, 4);
        text(2, 8, cause(code));
    }
    text(4, 2, "PC             PR             SP");
    hex(4, 5, f->pc, 8);
    hex(4, 20, f->pr, 8);
    hex(4, 35, sp, 8);
    text(5, 2, "SR             FPSCR");
    hex(5, 5, f->sr, 8);
    hex(5, 23, f->fpscr, 8);
    if (code == EXPEVT_TRAPA || (code >= 0x040 && code <= 0x100)) {
        text(5, 32, code == EXPEVT_TRAPA ? "TRA" : "TEA");
        hex(5, 36, detail, 8);
    }
    for (int i = 0; i < 16; i++) {
        int row = 7 + i / 4;
        Uint32 value = i == 15 ? sp : f->r[i];
        if (i < 8 && !(f->sr & SR_RB)) {
            value = bank[i];
        }
        if ((i & 3) == 0) {
            text(row, 2, groups[i / 4]);
        }
        hex(row, 6 + i % 4 * 10, value, 8);
    }
    callers(sp);
    text(17, 2, "STAGE        AREA        TICK");
    hex(17, 8, stage_number, 4);
    hex(17, 20, stage_area, 4);
    hex(17, 32, stage_elapsed, 8);
    last_read(18);
}

typedef struct {
    Uint32 flips, blanks;
    unsigned idle, stalled;
} Watch;

static const char *check_progress(Watch *w, Uint32 flips, Uint32 blanks,
                                  Uint32 ticks)
{
    w->idle = flips == w->flips ? w->idle + 1 : 0;
    w->stalled = blanks == w->blanks ? w->stalled + 1 : 0;
    w->flips = flips;
    w->blanks = blanks;
    if (w->stalled >= STALL_SECONDS) {
        return "NO VBLANK";
    }
    /* Allow the initial disc loads their longer grace period. */
    unsigned limit = ticks ? STALL_SECONDS : STARTUP_SECONDS;
    return w->idle >= limit ? "NO FRAME SWAP" : NULL;
}

#ifdef DREAMCAST
static void capture(const Frame *frame, Uint32 sp, Uint32 code,
                    const char *hang)
{
    Uint32 bank[8];
    __asm__ volatile("stc r0_bank,%0" : "=r"(bank[0]));
    __asm__ volatile("stc r1_bank,%0" : "=r"(bank[1]));
    __asm__ volatile("stc r2_bank,%0" : "=r"(bank[2]));
    __asm__ volatile("stc r3_bank,%0" : "=r"(bank[3]));
    __asm__ volatile("stc r4_bank,%0" : "=r"(bank[4]));
    __asm__ volatile("stc r5_bank,%0" : "=r"(bank[5]));
    __asm__ volatile("stc r6_bank,%0" : "=r"(bank[6]));
    __asm__ volatile("stc r7_bank,%0" : "=r"(bank[7]));
    report(frame, sp, bank, code, code == EXPEVT_TRAPA ? TRA >> 2 : TEA, hang);
}

static _Noreturn void stop(void)
{
    for (;;) {
        draw(VIDEO_RAM, FB_R_CTRL, FB_R_SOF1, FB_R_SOF2);
    }
}

_Noreturn void crash_task_heap(unsigned id, unsigned bytes, unsigned total,
                               unsigned largest)
{
    crash_watch_stop();
    task_heap_report(id, bytes, total, largest);
    stop();
}

_Noreturn void crash_collision_heap(unsigned kind, unsigned bytes,
                                    unsigned total, unsigned largest)
{
    crash_watch_stop();
    collision_heap_report(kind, bytes, total, largest);
    stop();
}

_Noreturn void crash_dma_stuck(Uint32 source, Uint32 remaining, Uint32 control)
{
    crash_watch_stop();
    dma_report(source, remaining, control);
    stop();
}

_Noreturn void crash_archive(const char *name, int error)
{
    crash_watch_stop();
    clear_screen();
    text(1, 18, "ARCHIVE ERROR");
    text(3, 2, name);
    text(5, 2, "ADXF");
    hex(5, 7, error, 8);
    last_read(7);
    stop();
}

_Noreturn void crash_exception(const Frame *frame)
{
    crash_watch_stop();
    Uint32 sp;
    __asm__ volatile("stc sgr,%0" : "=r"(sp));
    capture(frame, sp, EXPEVT, NULL);
    stop();
}

/* saved points at the DBR that syIntBrkRteRte pushed last. SGR, the R15 the
 * interrupt found, is the next word, then bank 0's R0 to R7. the 32 float
 * registers syIntMasterISR pushed lie above those, and its Frame above them */
#define SAVED_SGR 1
#define SAVED_BANK0 2
#define SAVED_FRAME 42

_Noreturn void crash_interrupt(Uint16 code, const Uint32 *saved)
{
    crash_watch_stop();
    report((const Frame *)(saved + SAVED_FRAME), saved[SAVED_SGR],
           saved + SAVED_BANK0, code, TEA, NULL);
    stop();
}

static Watch watch;
static volatile int ticking;

/* Timer 1's count for one second. it counts down at 50 MHz / 64, and
 * interrupts at priority 15 as the count passes 0. tick starts it again each
 * time */
enum { ONE_SECOND = 50000000 / 64 - 1 };

/* Timer 1 calls tick each second. while pictures or blanks have stopped,
 * each call draws the HANG screen and returns. a crash's stop loops forever
 * instead. so a game held up by a slow disc can resume, and its next picture
 * replaces the screen */
static void tick(void *arg)
{
    const volatile Presentation *p = &presentation;
    const volatile ShineHwStats *st = shine_hw_stats();
    const char *hang = check_progress(&watch, st->shown, st->blanks, p->ticks);
    (void)arg;
    if (hang) {
        Uint32 sp;
        __asm__ volatile("stc sgr,%0" : "=r"(sp));
        /* syIntMasterISR pushed its Frame on the interrupted stack, so the
         * Frame ends at SGR */
        capture((const Frame *)(sp - sizeof(Frame)), sp, 0, hang);
        draw(VIDEO_RAM, FB_R_CTRL, FB_R_SOF1, FB_R_SOF2);
    }
    ticking = syTmrInt1Set(ONE_SECOND, tick, NULL) == 0;
}

void crash_watch_start(void)
{
    const volatile ShineHwStats *st = shine_hw_stats();
    watch = (Watch){st->shown, st->blanks, 0, 0};
    /* syTmrInit only takes over Timer 0. The watchdog owns Timer 1 in
     * this build. Stop any inherited count before syTmrInt1Set checks it. */
    syTmrInt1Cancel();
    ticking = syTmrInt1Set(ONE_SECOND, tick, NULL) == 0;
}

void crash_watch_stop(void)
{
    int mask = get_imask();
    set_imask(IMASK_ALL);
    if (ticking) {
        syTmrInt1Cancel();
        ticking = 0;
    }
    set_imask(mask);
}
#endif
#endif
