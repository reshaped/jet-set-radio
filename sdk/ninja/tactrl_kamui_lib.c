/* Kamui's tile accelerator: its two banks' layout, their region arrays and
 * its registers */
#include <kamui.h>
#include <sg_xpt.h>

/* video memory's 32-bit view, through the uncached area. kmiCopyToPVRMemory
 * writes the region arrays at offsets into the same view */
#define VIEW_32BIT 0xa5000000UL

/* the video chip's registers, as the offsets kmiWriteRegister takes */
#define SOFT_RESET 0x008
#define TA_OL_BASE 0x124
#define TA_ISP_BASE 0x128
#define TA_OL_LIMIT 0x12c
#define TA_ISP_LIMIT 0x130
#define TA_GLOB_TILE_CLIP 0x13c
#define TA_ALLOC_CTRL 0x140
#define TA_LIST_INIT 0x144
/* TA_GLOB_TILE_CLIP holds the last column of tiles in its low bits, and the
 * last row from bit TILE_CLIP_Y_SHIFT */
#define TILE_CLIP_Y_SHIFT 16

/* TA_ALLOC_CTRL holds each list's object pointer block size code, two bits
 * from bit ALLOC_SHIFT(list), list a ListType */
#define ALLOC_SHIFT(list) (4 * (list))
/* opb_downward's bit in TA_ALLOC_CTRL, by kmiDeviceExtension.core. on core 6,
 * the punch-through list's code takes bit 16 and opb_downward bit 20. on any
 * other core, Kamui writes no punch-through code and opb_downward takes bit
 * 16 */
#define ALLOC_DOWNWARD_SHIFT_CORE6 20
#define ALLOC_DOWNWARD_SHIFT 16

/* OPB_CODE extracts list's two-bit block size code from the options word */
#define OPB_CODE(options, list)                                                \
    (((options) & (3UL << OPB_SHIFT(list))) >> OPB_SHIFT(list))

/* REGION_X and REGION_Y place a tile's x and y, 6 bits each, in its region
 * array entry's control word */
#define REGION_X(x) (((x) & 63) << 2)
#define REGION_Y(y) (((y) & 63) << 8)
/* the control word's bit for the array's last entry */
#define REGION_LAST_ENTRY_SHIFT 31
#define REGION_LAST_ENTRY (1UL << REGION_LAST_ENTRY_SHIFT)
/* the control word's bit that keeps the tile's depth values rather than
 * clearing them before the entry draws */
#define REGION_KEEP_Z 0x40000000
/* the control word's bit that leaves translucent polygons in the order they
 * were sent, as kmiDeviceExtension.presort asks */
#define REGION_PRESORT_SHIFT 29
#define REGION_PRESORT (1UL << REGION_PRESORT_SHIFT)
/* the control word's bit that keeps the tile from being written to the frame
 * buffer after it draws */
#define REGION_NO_FLUSH 0x10000000

/* a region array entry's bit for a list the tile doesn't draw: the whole list
 * word, or ORed into the list's start */
#define LIST_EMPTY 0x80000000

/* an entry of the region array. a tile takes one, two or four of them. an
 * entry holds a control word, then where each list's object pointer blocks for
 * the tile start. the lists go in ListType order */
struct region_entry {
    KMDWORD control;
    KMDWORD opaque;
    KMDWORD opaque_modifier;
    KMDWORD translucent;
    KMDWORD translucent_modifier;
    KMDWORD punchthrough;
};

/* the dummy translucent triangle's parameters: its ISP, TSP and texture words,
 * then its vertices */
struct dummy_triangle {
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    struct {
        KMFLOAT x;
        KMFLOAT y;
        KMFLOAT z;
        KMDWORD color;
    } vertex[3];
};

/* the dummy triangle's ISP word: Gouraud shading, and depth compare mode 0.
 * no DepthMode value in kamui.h selects mode 0 */
#define DUMMY_ISP 0x00800000
/* the dummy triangle's TSP word: blend factors one and one, no fog, and the
 * vertices' alpha */
#define DUMMY_TSP 0x24900000

/* the dummy translucent object: an object list of OL_WORDS words for one
 * triangle, then the triangle */
#define OL_WORDS 2
struct dummy_object {
    KMDWORD list[OL_WORDS];
    struct dummy_triangle triangle;
};

/* the dummy object's object list. OL_ONE_TRIANGLE is an entry for an array of
 * one triangle. it says each vertex holds one word past x, y and z: the color.
 * the entry's bits 0 to 20 take the triangle's address, in words from the ISP
 * parameters' start. OL_END ends the list */
#define OL_ONE_TRIANGLE 0x80200000
#define OL_END 0xf0000000

/* the bytes past isp_limit that kmiSetTAEnvironment leaves in a bank's ISP
 * parameters. on a chip without KMI_CAP_ISP_CURRENT, kmiFinalizeRender copies
 * the background packet to isp_limit, into them */
#define ISP_SPARE_BYTES 256

/* the words in an object pointer block, by its size code */
static KMDWORD opb_words[4] = {0, 8, 16, 32};
/* when set, each tile's first region array entry gives the punch-through list
 * the translucent list's object pointer blocks. nothing sets it */
KMBOOLEAN gkmCopyTransToPunchthrough = 0;

/* the bytes of the first object pointer blocks. each list has a block of its
 * size for each of the tiles */
static KMDWORD opb_bytes(KMDWORD tiles)
{
    KMDWORD bytes;

    bytes = (opb_words[kmiDeviceExtension.opaque_opb] +
             opb_words[kmiDeviceExtension.opaque_modifier_opb] +
             opb_words[kmiDeviceExtension.translucent_opb] +
             opb_words[kmiDeviceExtension.translucent_modifier_opb] +
             opb_words[kmiDeviceExtension.punchthrough_opb]) *
            tiles * 4;
    return bytes;
}

/* set the tile accelerator up for bank and width by height tiles, then start
 * its lists afresh. every other setup of a bank writes TA_NEXT_OPB_INIT before
 * TA_LIST_INIT. this one doesn't, so the register keeps what the last setup
 * wrote */
static void set_ta_registers(KMDWORD width, KMDWORD height, KMDWORD bank)
{
    KMDWORD sizes;

    kmiWriteRegister(TA_OL_BASE, kmiDeviceExtension.ta_bank[bank].ol_base);
    kmiWriteRegister(TA_OL_LIMIT, kmiDeviceExtension.ta_bank[bank].ol_limit);
    kmiWriteRegister(TA_ISP_BASE, kmiDeviceExtension.ta_bank[bank].isp_base);
    kmiWriteRegister(TA_ISP_LIMIT, kmiDeviceExtension.ta_bank[bank].isp_limit);
    kmiWriteRegister(TA_GLOB_TILE_CLIP,
                     ((height - 1) << TILE_CLIP_Y_SHIFT) + width - 1);
    sizes = ((kmiDeviceExtension.opaque_opb & 3)
             << ALLOC_SHIFT(KM_OPAQUE_POLYGON)) |
            ((kmiDeviceExtension.opaque_modifier_opb & 3)
             << ALLOC_SHIFT(KM_OPAQUE_MODIFIER)) |
            ((kmiDeviceExtension.translucent_opb & 3)
             << ALLOC_SHIFT(KM_TRANS_POLYGON)) |
            ((kmiDeviceExtension.translucent_modifier_opb & 3)
             << ALLOC_SHIFT(KM_TRANS_MODIFIER));
    if (kmiDeviceExtension.core == 6) {
        sizes |= (kmiDeviceExtension.opb_downward & 1)
                 << ALLOC_DOWNWARD_SHIFT_CORE6;
        sizes |= (kmiDeviceExtension.punchthrough_opb & 3)
                 << ALLOC_SHIFT(KM_PUNCHTHROUGH_POLYGON);
    } else {
        sizes |= (kmiDeviceExtension.opb_downward & 1) << ALLOC_DOWNWARD_SHIFT;
    }
    kmiWriteRegister(TA_ALLOC_CTRL, sizes);
    kmiWriteRegister(TA_LIST_INIT, INIT_LISTS);
}

/* write the dummy translucent object at offset in video memory's 32-bit
 * view, and return offset. base is the offset where the bank's ISP parameters
 * start. the object list gives the triangle's address in words from base */
KMDWORD kmiCreateDummyTranslucentObject(KMDWORD offset, KMDWORD base)
{
    union {
        KMDWORD list[OL_WORDS];
        struct dummy_triangle triangle;
    } *at = (void *)(VIEW_32BIT | offset);

    at->list[0] = (((offset - base) >> 2) + OL_WORDS) | OL_ONE_TRIANGLE;
    at->list[1] = OL_END;
    at = (void *)((KMDWORD *)at + OL_WORDS);
    at->triangle.isp = DUMMY_ISP;
    at->triangle.tsp = DUMMY_TSP;
    at->triangle.texture = 0;
    at->triangle.vertex[0].x = 0.0F;
    at->triangle.vertex[0].y = 0.0F;
    at->triangle.vertex[0].z = 1.0e-10F;
    at->triangle.vertex[0].color = 0x80ff0000;
    at->triangle.vertex[1].x = 0.0F;
    at->triangle.vertex[1].y = 1280.0F;
    at->triangle.vertex[1].z = 1.0e-10F;
    at->triangle.vertex[1].color = 0x8000ff00;
    at->triangle.vertex[2].x = 2560.0F;
    at->triangle.vertex[2].y = 0.0F;
    at->triangle.vertex[2].z = 1.0e-10F;
    at->triangle.vertex[2].color = 0x800000ff;
    return offset;
}

void kmiCreateDummyRegionforAvoidCacheBug(void *destination)
{
    struct region_entry blank;

    blank.control = REGION_NO_FLUSH;
    blank.opaque = LIST_EMPTY;
    blank.opaque_modifier = LIST_EMPTY;
    blank.translucent = LIST_EMPTY;
    blank.translucent_modifier = LIST_EMPTY;
    blank.punchthrough = LIST_EMPTY;
    kmiCopyToPVRMemory(destination, &blank, sizeof blank);
}

void kmiCreateRegionArray(KMDWORD width, KMDWORD height, KMDWORD index,
                          KMINT32 unused, KMINT32 bank, KMDWORD order)
{
    struct region_entry first;
    struct region_entry second;
    struct region_entry third;
    struct region_entry fourth;
    struct list_mask {
        KMDWORD bits;
    } translucent_modifier_empty;
    KMDWORD tiles;
    KMDWORD array_bytes;
    char *destination;
    char *cursor;
    KMDWORD dummy_list;
    KMDWORD opaque_dummy = 0;
    KMDWORD presort;
    KMDWORD i;
    int x;
    int y;
    KMDWORD last;
    KMDWORD presort_bit;
    KMDWORD opaque_start;
    KMDWORD opaque_modifier_start;
    KMDWORD translucent_start;
    KMDWORD translucent_modifier_start;
    KMDWORD punchthrough_start;
    KMDWORD opaque_stride;
    KMDWORD opaque_modifier_stride;
    KMDWORD translucent_stride;
    KMDWORD translucent_modifier_stride;
    KMDWORD punchthrough_stride;
    KMDWORD opaque_empty;
    KMDWORD opaque_modifier_empty;
    KMDWORD translucent_empty;
    KMDWORD punchthrough_empty;
    KMDWORD tile;
    KMDWORD clipped;

#ifdef NONMATCHING
    /* dummy_list is set under a test of capabilities and dummy_translucent.
     * the tile loop reads it only under the same test. kmiDeviceExtension
     * is volatile, so a compiler can't tell that the two tests agree. the
     * port sets dummy_list first, so that no path reads it unset */
    dummy_list = LIST_EMPTY;
#endif
    if (kmiDeviceExtension.presort == TRUE) {
        presort = 1;
    } else {
        presort = 0;
    }
    if (!kmiDeviceExtension.ta_busy) {
        set_ta_registers(width, height, bank);
    }
    tiles = width * height;
    /* array_bytes is tiles * sizeof(struct region_entry) */
    array_bytes = tiles;
    array_bytes *= sizeof(struct region_entry);
    destination = (char *)(kmiDeviceExtension.ta_bank[bank].region_base +
                           (array_bytes * index));
    if ((kmiDeviceExtension.capabilities & KMI_CAP_TWO_ENTRIES) &&
        kmiDeviceExtension.dummy_translucent) {
        dummy_list = kmiCreateDummyTranslucentObject(
            kmiDeviceExtension.ta_bank[bank].region_base + (array_bytes * 4),
            kmiDeviceExtension.ta_bank[bank].start);
        opaque_dummy = kmiDeviceExtension.opaque_opb == 0 &&
                       kmiDeviceExtension.translucent_opb != 0 && presort;
    }
    if (kmiDeviceExtension.capabilities & KMI_CAP_DUMMY_REGION) {
        kmiCreateDummyRegionforAvoidCacheBug(destination);
        destination += sizeof(struct region_entry);
    }
    if (kmiDeviceExtension.opaque_opb == 0) {
        opaque_empty = LIST_EMPTY;
    } else {
        opaque_empty = 0;
    }
    if (kmiDeviceExtension.opaque_modifier_opb == 0) {
        opaque_modifier_empty = LIST_EMPTY;
    } else {
        opaque_modifier_empty = 0;
    }
    if (kmiDeviceExtension.translucent_opb == 0) {
        translucent_empty = LIST_EMPTY;
    } else {
        translucent_empty = 0;
    }
    if (kmiDeviceExtension.translucent_modifier_opb == 0) {
        translucent_modifier_empty.bits = LIST_EMPTY;
    } else {
        translucent_modifier_empty.bits = 0;
    }
    if (kmiDeviceExtension.punchthrough_opb == 0) {
        punchthrough_empty = LIST_EMPTY;
    } else {
        punchthrough_empty = 0;
    }
    opaque_stride = opb_words[kmiDeviceExtension.opaque_opb] * 4;
    opaque_modifier_stride =
        opb_words[kmiDeviceExtension.opaque_modifier_opb] * 4;
    translucent_stride = opb_words[kmiDeviceExtension.translucent_opb] * 4;
    translucent_modifier_stride =
        opb_words[kmiDeviceExtension.translucent_modifier_opb] * 4;
    punchthrough_stride = opb_words[kmiDeviceExtension.punchthrough_opb] * 4;
    /* the lists' first object pointer blocks lie end to end from the bank's
     * ol_base, in ListType order. each list has one block for each tile */
    opaque_start = kmiDeviceExtension.ta_bank[bank].ol_base;
    opaque_modifier_start =
        opaque_start + (opb_words[kmiDeviceExtension.opaque_opb] * tiles * 4);
    translucent_start =
        opaque_modifier_start +
        (opb_words[kmiDeviceExtension.opaque_modifier_opb] * tiles * 4);
    translucent_modifier_start =
        translucent_start +
        (opb_words[kmiDeviceExtension.translucent_opb] * tiles * 4);
    punchthrough_start =
        translucent_modifier_start +
        (opb_words[kmiDeviceExtension.translucent_modifier_opb] * tiles * 4);
    i = 0;
    last = tiles - 1;
    presort_bit = (presort & 1) << REGION_PRESORT_SHIFT;
    /* the do-while below runs its first pass untested, so the function returns
     * here for an empty array. (1.0F ? 0 : 0) is the int 0, and the test holds
     * only when tiles is 0 */
    if ((1.0F ? 0 : 0) >= tiles) {
        return;
    }
    do {
        clipped = 0;
        switch (order) {
        case BY_COLUMNS:
            x = i / kmiDeviceExtension.tiles_y;
            y = i % kmiDeviceExtension.tiles_y;
            break;
        case BY_ROWS:
            x = i % kmiDeviceExtension.tiles_x;
            y = i / kmiDeviceExtension.tiles_x;
            break;
#ifdef NONMATCHING
        /* the port returns on an order kamui.h doesn't allow. such an order
         * would leave x and y unset */
        default:
            return;
#endif
        }
        if (kmiDeviceExtension.global_clip == TRUE &&
            (kmiDeviceExtension.global_clip_width < (KMDWORD)x ||
             kmiDeviceExtension.global_clip_height < (KMDWORD)y)) {
            clipped = LIST_EMPTY;
        }
        tile = (y * kmiDeviceExtension.tiles_x) + x;
        first.control = ((KMDWORD)(i == last) << REGION_LAST_ENTRY_SHIFT) |
                        REGION_Y(y) | REGION_X(x) | presort_bit;
        first.opaque =
            ((opaque_stride * tile) + opaque_start) | opaque_empty | clipped;
        first.opaque_modifier =
            ((opaque_modifier_stride * tile) + opaque_modifier_start) |
            opaque_modifier_empty | clipped;
        first.translucent = ((translucent_stride * tile) + translucent_start) |
                            translucent_empty | clipped;
        first.translucent_modifier = ((translucent_modifier_stride * tile) +
                                      translucent_modifier_start) |
                                     translucent_modifier_empty.bits | clipped;
        if (*(volatile KMBOOLEAN *)&gkmCopyTransToPunchthrough) {
            first.punchthrough = first.translucent;
            if (0) {
                kmiFatalErrorEntry(first.punchthrough);
            }
        } else {
            first.punchthrough =
                ((punchthrough_stride * tile) + punchthrough_start) |
                punchthrough_empty | clipped;
        }
        if (kmiDeviceExtension.another_modifier) {
            if (kmiDeviceExtension.another_modifier_list ==
                KM_OPAQUE_MODIFIER) {
                first.translucent_modifier = first.opaque_modifier;
            } else {
                first.opaque_modifier = first.translucent_modifier;
            }
        }
        if (kmiDeviceExtension.capabilities & KMI_CAP_TWO_ENTRIES) {
            if (kmiDeviceExtension.dummy_translucent) {
                /* four entries a tile. the first draws the tile's opaque,
                 * opaque modifier and punch-through lists. with opaque_dummy
                 * set, the dummy object stands in for its opaque list, which
                 * has no blocks. the second draws the dummy object as its
                 * translucent list. the third draws the tile's translucent
                 * and translucent modifier lists. the fourth draws nothing
                 * and writes the tile out */
                fourth.control = third.control = second.control = first.control;
                first.control &= ~REGION_LAST_ENTRY;
                second.control &= ~REGION_LAST_ENTRY;
                third.control &= ~REGION_LAST_ENTRY;
                first.control &= ~REGION_KEEP_Z;
                second.control |= REGION_KEEP_Z;
                third.control |= REGION_KEEP_Z;
                fourth.control |= REGION_KEEP_Z;
                first.control |= REGION_NO_FLUSH;
                second.control |= REGION_NO_FLUSH;
                third.control |= REGION_NO_FLUSH;
                fourth.control &= ~REGION_NO_FLUSH;
                second.control &= ~REGION_PRESORT;
                if (opaque_dummy) {
                    first.opaque = dummy_list;
                }
                second.opaque_modifier = second.opaque = LIST_EMPTY;
                second.translucent = dummy_list;
                second.translucent_modifier = LIST_EMPTY;
                second.punchthrough = LIST_EMPTY;
                third.opaque = LIST_EMPTY;
                third.opaque_modifier = LIST_EMPTY;
                third.translucent = first.translucent;
                third.translucent_modifier = first.translucent_modifier;
                third.punchthrough = LIST_EMPTY;
                first.translucent = LIST_EMPTY;
                first.translucent_modifier = LIST_EMPTY;
                fourth.opaque = LIST_EMPTY;
                fourth.opaque_modifier = LIST_EMPTY;
                fourth.translucent = LIST_EMPTY;
                fourth.translucent_modifier = LIST_EMPTY;
                fourth.punchthrough = LIST_EMPTY;
                cursor = destination + (i * sizeof(struct region_entry) * 4);
                kmiCopyToPVRMemory(cursor, &first, sizeof first);
                kmiCopyToPVRMemory(cursor + sizeof first, &second,
                                   sizeof second);
                kmiCopyToPVRMemory(cursor + (sizeof first * 2), &third,
                                   sizeof third);
                kmiCopyToPVRMemory(cursor + (sizeof first * 3), &fourth,
                                   sizeof fourth);
            } else {
                /* two entries a tile. the first draws the tile's lists. the
                 * second draws nothing and writes the tile out */
                second.control = first.control;
                first.control &= ~REGION_LAST_ENTRY;
                first.control &= ~REGION_KEEP_Z;
                first.control |= REGION_NO_FLUSH;
                second.control |= REGION_KEEP_Z;
                second.control &= ~REGION_NO_FLUSH;
                second.opaque = LIST_EMPTY;
                second.opaque_modifier = LIST_EMPTY;
                second.translucent = LIST_EMPTY;
                second.translucent_modifier = LIST_EMPTY;
                second.punchthrough = LIST_EMPTY;
                cursor = destination + (i * sizeof(struct region_entry) * 2);
                kmiCopyToPVRMemory(cursor, &first, sizeof first);
                kmiCopyToPVRMemory(cursor + sizeof first, &second,
                                   sizeof second);
            }
        } else {
            cursor = destination + (i * sizeof(struct region_entry));
            kmiCopyToPVRMemory(cursor, &first, sizeof first);
        }
    } while (++i < tiles);
}

void kmiInitializeTA(void)
{
    kmiWriteRegister(SOFT_RESET, RESET_TA);
    kmiWriteRegister(SOFT_RESET, 0);
    kmiInitializeDMA();
    kmiDeviceExtension.unk_440 = 0x00800000;
    kmiDeviceExtension.unk_448 = 0x00600000;
    kmiDeviceExtension.unk_44c = kmiDeviceExtension.unk_448;
    kmiDeviceExtension.ta_bank[0].start = kmiDeviceExtension.unk_440 >> 1;
    kmiDeviceExtension.ta_bank[1].start = 0;
    kmiDeviceExtension.opb_downward = 1;
}

void kmiSetTAEnvironment(KMDWORD region_array, KMDWORD object_list,
                         KMDWORD isp_params, KMDWORD tsp_params,
                         KMDWORD options, KMDWORD unk)
{
    KMDWORD order;
    KMDWORD opb_area;
    int bank;

    kmiDeviceExtension.ta_options = options;
    if (options & OPTION_BY_COLUMNS) {
        order = BY_COLUMNS;
    } else {
        order = BY_ROWS;
    }
    kmiDeviceExtension.opb_downward =
        (options & OPB_DOWNWARD) >> OPB_DOWNWARD_SHIFT;
    kmiDeviceExtension.opaque_opb = OPB_CODE(options, KM_OPAQUE_POLYGON);
    kmiDeviceExtension.opaque_modifier_opb =
        OPB_CODE(options, KM_OPAQUE_MODIFIER);
    kmiDeviceExtension.translucent_opb = OPB_CODE(options, KM_TRANS_POLYGON);
    kmiDeviceExtension.translucent_modifier_opb =
        OPB_CODE(options, KM_TRANS_MODIFIER);
    kmiDeviceExtension.punchthrough_opb =
        OPB_CODE(options, KM_PUNCHTHROUGH_POLYGON);
    kmiDeviceExtension.isp_bytes = (kmiDeviceExtension.ta_buffer_size >> 2) * 3;
    opb_area =
        opb_bytes(kmiDeviceExtension.tiles_x * kmiDeviceExtension.tiles_y);
    for (bank = 0; bank < 2; bank++) {
        /* region_base starts the region array, and any dummy translucent
         * object lies between the array and the bank's end.
         * kmiCreateRegionArray writes the object four entries a tile past
         * region_base. with a KMI_CAP_DUMMY_REGION entry, the array's last
         * entry would overlap it. kmiInitializeDevice never sets that bit
         * with KMI_CAP_TWO_ENTRIES */
        kmiDeviceExtension.ta_bank[bank].region_base =
            kmiDeviceExtension.ta_bank[bank].start +
            kmiDeviceExtension.ta_buffer_size;
        if (kmiDeviceExtension.capabilities & KMI_CAP_TWO_ENTRIES) {
            if (kmiDeviceExtension.dummy_translucent) {
                kmiDeviceExtension.ta_bank[bank].region_base -=
                    sizeof(struct dummy_object);
                kmiDeviceExtension.ta_bank[bank].region_base -=
                    kmiDeviceExtension.tiles_x * kmiDeviceExtension.tiles_y *
                    sizeof(struct region_entry) * 4;
            } else {
                kmiDeviceExtension.ta_bank[bank].region_base -=
                    kmiDeviceExtension.tiles_x * kmiDeviceExtension.tiles_y *
                    sizeof(struct region_entry) * 2;
            }
        } else {
            kmiDeviceExtension.ta_bank[bank].region_base -=
                kmiDeviceExtension.tiles_x * kmiDeviceExtension.tiles_y *
                sizeof(struct region_entry);
        }
        if (kmiDeviceExtension.capabilities & KMI_CAP_DUMMY_REGION) {
            kmiDeviceExtension.ta_bank[bank].region_base -=
                sizeof(struct region_entry);
        }
        /* the first object pointer blocks take opb_area bytes. the tile
         * accelerator adds blocks from next_opb_init toward ol_limit. without
         * opb_downward, the first blocks follow the ISP parameters and the
         * added ones grow up. with opb_downward, the first blocks end below
         * the region array and the added ones grow down */
        if (!kmiDeviceExtension.opb_downward) {
            kmiDeviceExtension.ta_bank[bank].ol_base =
                (kmiDeviceExtension.ta_bank[bank].start +
                 kmiDeviceExtension.isp_bytes) &
                ~31UL;
            kmiDeviceExtension.ta_bank[bank].ol_limit =
                (kmiDeviceExtension.ta_bank[bank].region_base - opb_area) &
                ~127UL;
            kmiDeviceExtension.ta_bank[bank].next_opb_init =
                kmiDeviceExtension.ta_bank[bank].ol_base + opb_area;
        } else {
            kmiDeviceExtension.ta_bank[bank].ol_base =
                (kmiDeviceExtension.ta_bank[bank].region_base - opb_area) &
                ~127UL;
            kmiDeviceExtension.ta_bank[bank].ol_limit =
                (kmiDeviceExtension.ta_bank[bank].start +
                 kmiDeviceExtension.isp_bytes) &
                ~31UL;
            kmiDeviceExtension.ta_bank[bank].next_opb_init =
                kmiDeviceExtension.ta_bank[bank].ol_base;
        }
        kmiDeviceExtension.ta_bank[bank].isp_base =
            kmiDeviceExtension.ta_bank[bank].start;
        kmiDeviceExtension.ta_bank[bank].isp_limit =
            kmiDeviceExtension.ta_bank[bank].start +
            kmiDeviceExtension.isp_bytes - ISP_SPARE_BYTES;
    }
    kmiCreateRegionArray(kmiDeviceExtension.tiles_x, kmiDeviceExtension.tiles_y,
                         0, 1, 0, order);
    kmiCreateRegionArray(kmiDeviceExtension.tiles_x, kmiDeviceExtension.tiles_y,
                         0, 1, 1, order);
}

void kmiResetTA(void)
{
    kmiWriteRegister(SOFT_RESET, RESET_TA);
    kmiWriteRegister(SOFT_RESET, 0);
}

void kmiFastTA(void)
{
}

void kmiFastTADirect(void)
{
}

void kmiVertexTransferTADirect(void)
{
}
