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
    report(&f, 0, bank, 0, 0, "NO FRAME SWAP");
    expect(1, 18, "HANG ");
    expect(2, 2, "NO FRAME SWAP ");
    expect(5, 32, "            ");
    expect(13, 2, "INVALID STACK POINTER");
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
    /* check_progress runs once a second, with the flips and blanks counted
     * so far. it returns NO FRAME SWAP after HANG_SECONDS without a flip, and
     * NO VBLANK after STALL_SECONDS without a blank */
    Watch w = {0};
    for (int second = 1; second < HANG_SECONDS; second++) {
        assert(!check_progress(&w, 0, second * 60));
    }
    assert(!strcmp(check_progress(&w, 0, 1800), "NO FRAME SWAP"));
    assert(!check_progress(&w, 1, 1860));
    for (int second = 1; second < STALL_SECONDS; second++) {
        assert(!check_progress(&w, 1, 1860));
    }
    assert(!strcmp(check_progress(&w, 1, 1860), "NO VBLANK"));
    assert(!check_progress(&w, 2, 1920));
}

int main(void)
{
    test_report();
    test_drawing();
    test_watch();
}
