#include <assert.h>
#include <string.h>

/* read RAM through any mirror. the top six words of RAM are a stack, read
 * 32 bits at a time. the four instructions at 0x0c010000 are JSR, BSRF, BSR
 * and NOP, read 16 bits at a time. any other read fails */
static unsigned read_ram(unsigned address, unsigned size)
{
    static const unsigned stack[] = {0x8c010004, 0x8c010007, 0xac010006,
                                     0x0c010008, 0x8c000002, 0xff00000c};
    static const unsigned code[] = {0x450b, 0x0703, 0xbfff, 0x0009};
    address &= 0x1fffffff;
    if (size == 4) {
        assert(address >= 0x0cffffe8 && address < 0x0d000000 && !(address & 3));
        return stack[(address - 0x0cffffe8) / 4];
    }
    assert(address >= 0x0c010000 && address < 0x0c010008 && !(address & 1));
    return code[(address - 0x0c010000) / 2];
}

#define CRASH_TEST
#define UNMAPPED(type, address) read_ram(address, sizeof(type))
#include "../engine/dc/crash.c"

int stage_number = 3, stage_area = 2, stage_elapsed = 0x1234;
Presentation presentation;
static volatile ShineHwStats fake_hw_stats;
volatile Int _nj_fatal_err_callback_;

const volatile ShineHwStats *shine_hw_stats(void)
{
    return &fake_hw_stats;
}

static void expect(int y, int x, const char *s)
{
    assert(x + strlen(s) <= COLUMNS);
    assert(!memcmp(&screen[y][x], s, strlen(s)));
}

static void test_report(void)
{
    Frame f = {.pc = 0x8c010004, .pr = 0x8c01340a, .r = {0x89abcdef}};
    Uint32 bank[8] = {0x12345678};
    report(&f, 0x8cffffe8, bank, 0xe0, 0x123, NULL);
    expect(2, 2, "00E0  ADDRESS ERROR ON READ OR FETCH");
    expect(4, 2, "PC 8C010004    PR 8C01340A    SP 8CFFFFE8");
    expect(5, 32, "TEA 00000123");
    expect(7, 2, "R00 12345678");
    expect(10, 36, "8CFFFFE8");
    /* the stack's other words aren't return addresses. one is odd, one would
     * follow a call below RAM, and one lies outside RAM */
    expect(13, 2, "+000 8C010004  +008 AC010006  +00C 0C010008");
    expect(17, 2, "STAGE 0003   AREA 0002   TICK 00001234");
    expect(18, 2, "       ");
    /* a call returns four bytes past itself, after its delay slot. the
     * instruction four bytes before 0x8c01000a is the NOP, so no call returns
     * there */
    assert(!return_address(0x8c01000a));
    /* with SR_RB set, the frame holds R0 to R7 rather than bank. an
     * unaligned stack pointer lists no callers */
    f.sr = SR_RB;
    report(&f, 0x8c000001, bank, 0x160, 0xff, NULL);
    expect(5, 32, "TRA 000000FF");
    expect(7, 2, "R00 89ABCDEF");
    expect(13, 2, "INVALID STACK POINTER");
    crash_disc_error(-8, 0x123, 0x812ab);
    presentation.ticks = 0x123;
    presentation.pictures = 0x456;
    fake_hw_stats.shown = 0x451;
    fake_hw_stats.blanks = 0x712;
    fake_hw_stats.ta_busy = fake_hw_stats.flip_pending = 1;
    fake_hw_stats.lists_sent = 0x1f;
    fake_hw_stats.lists_done = 0x17;
    fake_hw_stats.active_ta_bank = 1;
    fake_hw_stats.display_fb = 2;
    fake_hw_stats.ready_count = 1;
    _nj_fatal_err_callback_ = 4;
    report(&f, 0, bank, 0, 0, "NO FRAME SWAP");
    expect(18, 2, "LAST GD FFFFFFF8 EXT 00000123 FAD 000812AB");
    expect(1, 18, "HANG ");
    expect(2, 2, "NO FRAME SWAP ");
    expect(3, 2, "UPD 00000123  DRAW 00000456  SHOW 00000451");
    expect(6, 2, "BLANK 00000712  TA 1  GPU 0  FLIP 1  ERR 04");
    expect(11, 2, "SENT 1F DONE 17 BANK 1 DISP 02 READY 01");
    expect(5, 32, "            ");
    expect(13, 2, "INVALID STACK POINTER");
    task_heap_report(0x1e, 0xb200, 0xd000, 0x7500);
    expect(1, 18, "TASK HEAP ERROR");
    expect(2, 2, "TASK 0000001E   BYTES 0000B200");
    expect(4, 2, "TOTAL FREE 0000D000  LARGEST 00007500");
    collision_heap_report(0x07, 0x1130, 0x9f20, 0x0ba0);
    expect(1, 18, "COLLISION HEAP ERROR");
    expect(2, 2, "POOL 00000007   BYTES 00001130");
    expect(4, 2, "TOTAL FREE 00009F20  LARGEST 00000BA0");
    expect(17, 2, "STAGE 0003   AREA 0002   TICK 00001234");
    ++presentation.ticks;
    dma_report(0x0c010000, 3, 0x12c1);
    expect(2, 2, "TA DMA RESET TIMEOUT");
    expect(3, 2, "UPD 00000124  DRAW 00000456  SHOW 00000451");
    expect(7, 2, "SRC 0C010000  LEFT 00000003  CHCR 000012C1");
}

static void test_drawing(void)
{
    static Uint32 video[VRAM_BYTES / 4];
    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLUMNS; x++) {
            assert(screen[y][x] == ' ' || glyph(screen[y][x]));
        }
    }
    /* at each of the four depths, the report draws from the lower field's
     * address. it writes nothing before or after its rectangle, and skips a
     * field too near the end of VRAM */
    screen[0][0] = '0';
    for (int depth = 0; depth < 4; depth++) {
        unsigned bytes = (unsigned[]){2, 2, 3, 4}[depth];
        unsigned start = 1024 + (TOP * WIDTH + LEFT) * bytes;
        unsigned end =
            start + ((ROWS * CELL_H - 1) * WIDTH + COLUMNS * CELL_W) * bytes;
        memset(video, 0x55, sizeof video);
        draw(video, depth << 2, 1024 + WIDTH * bytes, 1024);
        assert(video[start / 4 - 1] == 0x55555555);
        assert(video[start / 4] == 0xffffffff);
        assert(video[start / 4 + CELL_W * bytes / 4 - 1] == 0);
        assert(video[end / 4 - 1] == 0);
        assert(video[end / 4] == 0x55555555);
        draw(video, depth << 2, VRAM_BYTES - 4, 0);
        assert(video[VRAM_BYTES / 4 - 1] == 0x55555555);
    }
}

static void test_watch(void)
{
    /* Initial disc loads can run longer than an in-game stall. */
    Watch w = {0};
    for (int second = 1; second < STARTUP_SECONDS; second++) {
        assert(!check_progress(&w, 0, second * 60, 0));
    }
    assert(!strcmp(check_progress(&w, 0, 1800, 0), "NO FRAME SWAP"));
    assert(!check_progress(&w, 1, 1860, 1));
    for (int second = 1; second < STALL_SECONDS; second++) {
        assert(!check_progress(&w, 1, 1860, 1));
    }
    assert(!strcmp(check_progress(&w, 1, 1860, 1), "NO VBLANK"));
    assert(!check_progress(&w, 2, 1920, 2));
    /* The game can keep updating without a single frame making it out. */
    for (int second = 1; second < STALL_SECONDS; second++) {
        assert(!check_progress(&w, 2, 1920 + second * 60, 2 + second * 30));
    }
    assert(!strcmp(check_progress(&w, 2, 2520, 302), "NO FRAME SWAP"));
    assert(!check_progress(&w, 3, 2580, 332));
}

int main(void)
{
    test_report();
    test_drawing();
    test_watch();
}
