/* Kamui's video memory allocator, for frame buffers, tile accelerator buffers,
 * textures and VQ pages. video memory is two banks, each a run of offsets in
 * the 64-bit view. each bank keeps two lists of block records from a pool: its
 * free blocks and its allocated ones. a pair is two allocated blocks of one
 * size at the same offset into each bank. each block of a pair is the other's
 * twin. small VQ textures share VQ pages, and each page takes one block */
#include <fballoc.h>
#include <kamui.h>
#include <sg_xpt.h>

/* the size of each pool, in block records and in VQ page records */
#define BLOCKS 4096
#define VQ_PAGES 1024

/* every allocation's size rounds up to a multiple of ALIGN bytes. a mipmap or a
 * VQ page is placed by video memory's PAGE-byte boundaries */
#define ALIGN 32
#define PAGE 0x800

/* the 64-bit view alternates two 4 MB halves of video memory a long at a time.
 * in each 8 bytes, the second half's long starts SECOND_HALF bytes in. so a
 * block there holds two interleaved buffers, the second SECOND_HALF bytes
 * after the first */
#define SECOND_HALF 4

/* a 16-bit mipmap's 32-by-32 level starts this many bytes into it, after the
 * smaller levels and the pad before them */
#define LEVEL_32X32 0x2b0

/* the video chip's texture control register, as an offset into its register
 * block */
#define TEXTURE_CONTROL 0x0e4

/* a block record's flags. an idle block is an allocated half of a pair that no
 * surface uses, which kmiMIPalloc can take */
#define BLOCK_TAKEN 0x0001 /* the record is out of the pool */
#define BLOCK_PAIRED 0x0002 /* the block is half of a pair */
#define BLOCK_LIVE 0x0004 /* the block is allocated and not idle */
/* what an allocated block holds, and the function that allocated it.
 * fb_alloc_at and fb_alloc_vq_at place their blocks at offsets their callers
 * choose */
#define BLOCK_FRAME 0x0008 /* frame buffers, by fb_alloc_frame */
#define BLOCK_TEXTURE0 0x0020 /* a texture in bank 0, by fb_alloc_texture */
#define BLOCK_TEXTURE1 0x0040 /* a texture in bank 1, by fb_alloc_texture */
#define BLOCK_PLACED0 0x0080 /* a texture in bank 0, by fb_alloc_at */
#define BLOCK_PLACED1 0x0100 /* a texture in bank 1, by fb_alloc_at */
#define BLOCK_VQ0 0x0200 /* a VQ page in bank 0, by fb_alloc_vq */
#define BLOCK_VQ1 0x0400 /* a VQ page in bank 1, by fb_alloc_vq */
#define BLOCK_VQ_PLACED0 0x0800 /* a VQ page in bank 0, by fb_alloc_vq_at */
#define BLOCK_VQ_PLACED1 0x1000 /* a VQ page in bank 1, by fb_alloc_vq_at */
#define BLOCK_TA 0x2000 /* tile accelerator buffers, by fb_alloc_frame */

/* a VQ page record's flags */
#define PAGE_TAKEN 0x0001 /* the record is out of the pool */
#define PAGE_USED 0x0002 /* a texture has taken a slot. nothing reads it */
#define PAGE_KIND 0xf000 /* the page's kind, a KIND_ value */

/* the kinds of VQ page, by the width of the textures in it and whether they
 * have mipmaps */
#define KIND_8 0x1000
#define KIND_8_MIPMAPS 0x2000
#define KIND_16 0x3000
#define KIND_16_MIPMAPS 0x4000
#define KIND_32 0x5000
#define KIND_32_MIPMAPS 0x6000
#define KIND_64 0x7000
#define KIND_64_MIPMAPS 0x8000

/* the most textures a VQ page holds */
#define SLOTS 16
/* the bytes at a VQ page's start that its slots divide among them. a shape's
 * slot count is how many of its codebook strides fit in PAGE_CODEBOOKS */
#define PAGE_CODEBOOKS 0x800

#define CHUNK 0x800 /* fb_move's buffer, in bytes */

/* a block record: a run of video memory in one bank, free or allocated. offset
 * is in the 64-bit view, and size in bytes. owner is what an allocated block
 * was allocated for, and the block's flags say which member that is */
struct fb_block {
    KMWORD flags;
    struct fb_block *prev;
    struct fb_block *next;
    KMINT32 offset;
    KMINT32 size;
    union {
        KMSURFACEDESC *surface;
        struct fb_vq_page *page;
        PKMDWORD *ta; /* kmiTAallocEx's first, which gets the offset */
    } owner;
};

/* a bank's used list of allocated blocks, live and idle, and its free list,
 * each with its tail. free_size counts the bytes on the free list */
struct fb_bank {
    struct fb_block *used;
    struct fb_block *used_tail;
    struct fb_block *free;
    struct fb_block *free_tail;
    KMDWORD free_size;
};

/* a VQ page: one block that up to SLOTS small VQ textures of one kind share, a
 * slot each. offset is the block's offset, and slot[i] the surface in slot i,
 * or null */
struct fb_vq_page {
    KMWORD flags;
    struct fb_vq_page *next;
    KMINT32 offset;
    KMSURFACEDESC *slot[SLOTS];
};

/* how a VQ page of one kind is laid out */
struct fb_vq_shape {
    KMINT32 kind; /* one of the KIND_ values */
    KMDWORD codebook; /* the slot stride: each texture's codebook bytes */
    KMDWORD index; /* each texture's index bytes, which nothing reads */
    KMDWORD size; /* the bytes the page takes */
    KMDWORD slots; /* how many textures the page holds */
};

/* 1 has kmiFBinit make all of texture memory bank 0, and bank 1 empty */
KMINT32 KM_TEXTURE_ONE_BANK = 0;
/* bank 0's size in bytes, as kmiFBinit sets it, and 0x800000 before it runs.
 * fb_find_idle and fb_find_idle_vq look only for blocks smaller than it */
KMDWORD KM_TEXTURE_BANK_SIZE = 0x800000;
/* each bank's first offset in the 64-bit view, and its size in bytes, as
 * kmiFBinit sets them */
static KMDWORD fb_bank0_base = 0;
static KMDWORD fb_bank0_size = 0x400000;
static KMDWORD fb_bank1_base = 0x400000;
static KMDWORD fb_bank1_size = 0x400000;
static struct fb_bank fb_banks[2] = {{NULL, NULL, NULL, NULL, 0},
                                     {NULL, NULL, NULL, NULL, 0}};
/* the list of VQ pages, newest first */
static struct fb_vq_page *fb_vq_pages = NULL;
/* the frame buffer kmiFBalloc keeps for the next request of its size.
 * fb_next_frame is the offset of its block in the 64-bit view. fb_next_size is
 * the size of each buffer, or 0 when no buffer waits */
static KMINT32 fb_next_frame = 0;
static KMINT32 fb_next_size = 0;
/* no code reads or writes these two words */
static KMDWORD dat_8c688014 = 0;
static KMDWORD dat_8c688018 = 0;
static struct fb_block fb_blocks[BLOCKS];
static struct fb_vq_page fb_vq_pool[VQ_PAGES];

KMSTATUS kmiFBreset(void);
KMSTATUS kmiFBallocEx(KMINT32 size, KMSURFACEDESC *first,
                      KMSURFACEDESC *second);
KMSTATUS kmiCBalloc(KMINT32 size, KMSURFACEDESC *first, KMSURFACEDESC *second);
KMSTATUS kmiMIPalloc(KMINT32 size, KMSURFACEDESC *surface);
KMSTATUS kmiFBgetfreememEx(KMINT32 *bank0, KMINT32 *bank1);
static KMINT32 fb_place_mipmap(struct fb_block *block, KMDWORD size,
                               KMSURFACEDESC *surface);
static KMINT32 fb_find_pair(KMINT32 size, KMSURFACEDESC *surface);
static KMSTATUS fb_check_free(short bank, KMINT32 offset, KMINT32 size);
static KMSTATUS fb_alloc_at(short bank, KMINT32 offset, KMINT32 size,
                            KMSURFACEDESC *surface, KMBOOLEAN paired,
                            KMBOOLEAN live);
static KMSTATUS fb_alloc_frame(short bank, KMINT32 size, void *owner,
                               short flag);
static KMSTATUS fb_alloc_texture(short bank, KMINT32 size,
                                 KMSURFACEDESC *surface);
static KMSTATUS fb_alloc_vq(short bank, KMINT32 size, struct fb_vq_page *page);
static struct fb_block *fb_find_idle(short bank, KMINT32 size,
                                     KMSURFACEDESC *surface);
static struct fb_block *fb_find_used(KMINT32 offset, short *bank);
static KMSTATUS fb_release(short bank, struct fb_block *block);
static struct fb_block *fb_block_take(void);
static void fb_block_drop(struct fb_block *block);
static void fb_list_push(struct fb_block **head, struct fb_block **tail,
                         struct fb_block *block);
static void fb_list_insert(struct fb_block **tail, struct fb_block *block,
                           struct fb_block *prev);
static void fb_list_remove(struct fb_block **head, struct fb_block **tail,
                           struct fb_block *block);
static void fb_move(KMDWORD dst, KMDWORD src, KMDWORD size);
static void fb_list_sort(struct fb_block **head, struct fb_block **tail);
static KMSTATUS fb_compact(struct fb_block **free, struct fb_block **free_tail,
                           struct fb_block **used, struct fb_block **used_tail);
static KMSTATUS fb_alloc_vq_at(short bank, KMINT32 offset, KMINT32 size,
                               struct fb_vq_page *page, KMBOOLEAN paired,
                               KMBOOLEAN live);
static KMINT32 fb_vq_shape_for(struct fb_vq_shape *shape,
                               KMSURFACEDESC *surface);
static struct fb_vq_page *fb_vq_take(void);
static void fb_vq_drop(struct fb_vq_page *page);
static void fb_vq_push(struct fb_vq_page **head, struct fb_vq_page *page);
static void fb_vq_remove(struct fb_vq_page **head, struct fb_vq_page *page);
static struct fb_block *fb_find_idle_vq(short bank, KMINT32 size,
                                        struct fb_vq_page *page);
static KMINT32 fb_find_pair_space(KMINT32 size);
static KMDWORD fb_to_32bit(KMDWORD offset);
static KMDWORD fb_to_64bit(KMDWORD offset);

/* return every block record, and each VQ page record on the list, to its pool.
 * each bank is left with no block and a free_size of 0. the list of VQ pages is
 * left empty. kmiFBreset returns KMSTATUS_SUCCESS */
KMSTATUS kmiFBreset(void)
{
    struct fb_block *block;
    struct fb_block *next;
    struct fb_vq_page *page;
    struct fb_vq_page *next_page;
    int i;

    for (block = fb_banks[0].free; block; block = next) {
        next = block->next;
        fb_block_drop(block);
    }
    for (block = fb_banks[0].used; block; block = next) {
        next = block->next;
        fb_block_drop(block);
    }
    for (block = fb_banks[1].free; block; block = next) {
        next = block->next;
        fb_block_drop(block);
    }
    for (block = fb_banks[1].used; block; block = next) {
        next = block->next;
        fb_block_drop(block);
    }
    for (i = 0; i < BLOCKS; i++) {
        fb_blocks[i].flags = 0;
    }
    fb_banks[0].used = NULL;
    fb_banks[0].used_tail = NULL;
    fb_banks[0].free = NULL;
    fb_banks[0].free_tail = NULL;
    fb_banks[0].free_size = 0;
    fb_banks[1].used = NULL;
    fb_banks[1].used_tail = NULL;
    fb_banks[1].free = NULL;
    fb_banks[1].free_tail = NULL;
    fb_banks[1].free_size = 0;
    for (page = fb_vq_pages; page; page = next_page) {
        next_page = page->next;
        fb_vq_drop(page);
    }
    fb_vq_pages = NULL;
    /* @bug fb_next_frame and fb_next_size outlive the reset. the next
     * kmiFBalloc of that size takes the waiting buffer, in memory the reset
     * freed. the port clears both here */
#ifdef NONMATCHING
    fb_next_frame = 0;
    fb_next_size = 0;
#endif
    /* the only calls of fb_find_idle_vq and fb_find_pair_space. this block
     * never runs */
    if (0) {
        fb_find_idle_vq(0, 0, NULL);
        fb_find_pair_space(0);
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiFBinit(void)
{
    struct fb_block *block;

    if (KM_TEXTURE_ONE_BANK == 1) {
        if (kmiGetProfileInt("HARDWARE", "EnableTexture16MB", 0) == 1) {
            kmiDeviceExtension.texture_memory_size = 0x1000000;
            KM_TEXTURE_BANK_SIZE = 0x1000000;
            fb_bank0_base = 0;
            fb_bank0_size = 0x1000000;
            fb_bank1_base = 0x1000000;
            fb_bank1_size = 0;
            kmiWriteRegister(TEXTURE_CONTROL, 0);
        } else {
            kmiDeviceExtension.texture_memory_size = 0x800000;
            KM_TEXTURE_BANK_SIZE = 0x800000;
            fb_bank0_base = 0;
            fb_bank0_size = 0x800000;
            fb_bank1_base = 0x800000;
            fb_bank1_size = 0;
            kmiWriteRegister(TEXTURE_CONTROL, 0);
        }
        kmiFBreset();
        fb_banks[0].free_size = fb_bank0_size;
        fb_banks[1].free_size = fb_bank1_size;
        block = fb_block_take();
        if (block == NULL) {
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        block->offset = fb_bank0_base;
        block->size = fb_bank0_size;
        block->next = fb_banks[0].free;
        fb_banks[0].free = block;
        block->prev = fb_banks[0].free_tail;
        fb_banks[0].free_tail = block;
        return KMSTATUS_SUCCESS;
    }
    if (kmiGetProfileInt("HARDWARE", "EnableTexture16MB", 0) == 1) {
        kmiDeviceExtension.texture_memory_size = 0x1000000;
        KM_TEXTURE_BANK_SIZE = 0x800000;
        fb_bank0_base = 0;
        fb_bank0_size = 0x800000;
        fb_bank1_base = 0x800000;
        fb_bank1_size = 0x800000;
        kmiWriteRegister(TEXTURE_CONTROL, 0);
    } else {
        kmiDeviceExtension.texture_memory_size = 0x800000;
        KM_TEXTURE_BANK_SIZE = 0x400000;
        fb_bank0_base = 0;
        fb_bank0_size = 0x400000;
        fb_bank1_base = 0x400000;
        fb_bank1_size = 0x400000;
        kmiWriteRegister(TEXTURE_CONTROL, 0);
    }
    kmiFBreset();
    fb_banks[0].free_size = fb_bank0_size;
    fb_banks[1].free_size = fb_bank1_size;
    block = fb_block_take();
    if (block == NULL) {
        return KMSTATUS_NOT_ENOUGH_MEMORY;
    }
    block->offset = fb_bank0_base;
    block->size = fb_bank0_size;
    block->next = fb_banks[0].free;
    fb_banks[0].free = block;
    block->prev = fb_banks[0].free_tail;
    fb_banks[0].free_tail = block;
    block = fb_block_take();
    if (block == NULL) {
        return KMSTATUS_NOT_ENOUGH_MEMORY;
    }
    block->offset = fb_bank1_base;
    block->size = fb_bank1_size;
    block->next = fb_banks[1].free;
    fb_banks[1].free = block;
    block->prev = fb_banks[1].free_tail;
    fb_banks[1].free_tail = block;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiFBalloc(KMINT32 size, KMSURFACEDESC *surface)
{
    KMSTATUS status;
    KMINT32 rest;
    KMDWORD offset;

    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    if (fb_next_size != size) {
        if (kmiDeviceExtension.capabilities & KMI_CAP_BALANCE_BANKS) {
            if (fb_banks[0].free_size < fb_banks[1].free_size) {
                status = fb_alloc_frame(1, size * 2, surface, BLOCK_FRAME);
            } else {
                status = fb_alloc_frame(0, size * 2, surface, BLOCK_FRAME);
            }
        } else {
            status = fb_alloc_frame(0, size * 2, surface, BLOCK_FRAME);
        }
        if (status == KMSTATUS_SUCCESS) {
            fb_next_size = size;
            fb_next_frame = (KMINT32)surface->pSurface;
            offset = (KMDWORD)surface->pSurface;
            surface->uSize.dwFrameBufferSize = size;
            surface->pSurface = (PKMDWORD)fb_to_32bit(offset);
        }
        return status;
    } else {
        surface->uSize.dwFrameBufferSize = size;
        surface->pSurface = (PKMDWORD)fb_to_32bit(fb_next_frame + SECOND_HALF);
        fb_next_size = 0;
        fb_next_frame = 0;
        return KMSTATUS_SUCCESS;
    }
}

/* allocate two frame buffers of size bytes each, rounded up to a multiple of
 * 32. the two share one block, interleaved a long at a time. first's and
 * second's pSurface get their offsets in the 32-bit view, and their
 * dwFrameBufferSize the rounded size. a chip with KMI_CAP_BALANCE_BANKS takes
 * the block from the bank with more free bytes. a tie goes to bank 1. any other
 * chip takes the block from bank 0. kmiFBallocEx returns
 * KMSTATUS_NOT_ENOUGH_MEMORY when no free block is large enough or no block
 * record is left. otherwise it returns KMSTATUS_SUCCESS. a failure writes
 * neither surface */
KMSTATUS kmiFBallocEx(KMINT32 size, KMSURFACEDESC *first, KMSURFACEDESC *second)
{
    KMSTATUS status;
    KMINT32 rest;
    KMDWORD offset;

    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    if (kmiDeviceExtension.capabilities & KMI_CAP_BALANCE_BANKS) {
        if (fb_banks[0].free_size <= fb_banks[1].free_size) {
            status = fb_alloc_frame(1, size * 2, first, BLOCK_FRAME);
        } else {
            status = fb_alloc_frame(0, size * 2, first, BLOCK_FRAME);
        }
    } else {
        status = fb_alloc_frame(0, size * 2, first, BLOCK_FRAME);
    }
    if (status == KMSTATUS_SUCCESS) {
        offset = (KMDWORD)first->pSurface;
        first->uSize.dwFrameBufferSize = size;
        first->pSurface = (PKMDWORD)fb_to_32bit(offset);
        second->uSize.dwFrameBufferSize = size;
        second->pSurface = (PKMDWORD)fb_to_32bit(offset + SECOND_HALF);
    }
    return status;
}

KMSTATUS kmiTAallocEx(KMINT32 size, PKMDWORD *first, PKMDWORD *second)
{
    KMSTATUS status;
    KMINT32 rest;
    KMDWORD offset;

    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    status = fb_alloc_frame(0, size * 2, (void *)first, BLOCK_TA);
    if (status == KMSTATUS_SUCCESS) {
        offset = (KMDWORD)*first;
        *first = (PKMDWORD)fb_to_32bit(offset);
        *second = (PKMDWORD)fb_to_32bit(offset + SECOND_HALF);
    }
    return status;
}

KMSTATUS kmiTXalloc(KMINT32 size, KMSURFACEDESC *surface)
{
    KMSTATUS status;
    KMINT32 bank0;
    KMINT32 bank1;

    if (kmiDeviceExtension.capabilities & KMI_CAP_BALANCE_BANKS) {
        kmiFBgetfreememEx(&bank0, &bank1);
        if (bank0 < bank1) {
            status = fb_alloc_texture(1, size, surface);
        } else {
            status = fb_alloc_texture(0, size, surface);
        }
    } else {
        status = fb_alloc_texture(1, size, surface);
    }
    return status;
}

/* allocate a pair for two textures of size bytes. first takes the half in bank
 * 0, and second its twin in bank 1. fb_find_pair places the pair by first's
 * flags. each surface's pSurface gets its half's offset in the 64-bit view.
 * when second's half fails, first's is freed. kmiCBalloc returns
 * KMSTATUS_NOT_ENOUGH_MEMORY when no pair fits or no block record is left.
 * otherwise it returns KMSTATUS_SUCCESS */
KMSTATUS kmiCBalloc(KMINT32 size, KMSURFACEDESC *first, KMSURFACEDESC *second)
{
    KMSTATUS status;
    KMINT32 offset;

    offset = fb_find_pair(size, first);
    if (offset == -1) {
        return KMSTATUS_NOT_ENOUGH_MEMORY;
    }
    status = fb_alloc_at(0, offset, size, first, TRUE, TRUE);
    if (status != KMSTATUS_SUCCESS) {
        return status;
    }
    status = fb_alloc_at(1, fb_bank0_size + offset, size, second, TRUE, TRUE);
    if (status != KMSTATUS_SUCCESS) {
        kmiFBfree((KMINT32)first->pSurface);
    }
    return status;
}

KMSTATUS kmiABSalloc(KMINT32 size, KMSURFACEDESC *surface)
{
    KMSTATUS status;
    KMINT32 offset = (KMINT32)surface->pSurface;

    if (offset < (KMINT32)fb_bank1_base) {
        status = fb_alloc_at(0, offset, size, surface, FALSE, TRUE);
    } else {
        status = fb_alloc_at(1, offset, size, surface, FALSE, TRUE);
    }
    return status;
}

/* allocate size bytes, rounded up to a multiple of 32, as half of a pair for
 * surface. surface takes an idle half when one fits: fb_find_idle's choice in
 * bank 0, or else in bank 1. with none, fb_find_pair places a new pair. surface
 * takes the half in bank 0, and the half in bank 1 is left idle. pSurface gets
 * surface's offset in the 64-bit view. kmiMIPalloc returns
 * KMSTATUS_NOT_ENOUGH_MEMORY when no pair fits or no block record is left.
 * otherwise it returns KMSTATUS_SUCCESS. when only bank 1's half fails, surface
 * keeps the half in bank 0 */
KMSTATUS kmiMIPalloc(KMINT32 size, KMSURFACEDESC *surface)
{
    struct fb_block *block;
    /* the idle half's owner keeps twin's address after kmiMIPalloc returns. no
     * code reads it. fb_compact leaves paired blocks where they are, and
     * fb_find_idle reads only a live half's owner */
    KMSURFACEDESC twin;
    KMINT32 rest;
    KMINT32 offset;
    KMSTATUS status;

    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    block = fb_find_idle(0, size, surface);
    if (block == NULL) {
        block = fb_find_idle(1, size, surface);
    }
    if (block != NULL) {
        surface->pSurface = (PKMDWORD)block->offset;
        block->owner.surface = surface;
        block->flags |= BLOCK_LIVE;
        return KMSTATUS_SUCCESS;
    }
    offset = fb_find_pair(size, surface);
    if (offset == -1) {
        return KMSTATUS_NOT_ENOUGH_MEMORY;
    }
    status = fb_alloc_at(0, offset, size, surface, TRUE, TRUE);
    if (status != KMSTATUS_SUCCESS) {
        return status;
    }
    goto idle_half;
idle_half:
    status = fb_alloc_at(1, fb_bank0_size + offset, size, &twin, TRUE, FALSE);
    return status;
}

KMSTATUS kmiVQalloc(KMSURFACEDESC *surface)
{
#ifdef NONMATCHING
    struct fb_vq_shape shape = {0};
#else
    struct fb_vq_shape shape;
#endif
    struct fb_vq_page *page;
    struct fb_vq_page *found;
    KMDWORD i;
    KMDWORD slot;
    KMINT32 bank0;
    KMINT32 bank1;
    KMINT32 size;
    KMSTATUS status;

    /* @bug a width other than 8, 16, 32 or 64 leaves shape holding values
     * nothing has set. the port zeroes it first */
    fb_vq_shape_for(&shape, surface);
    found = NULL;
    page = fb_vq_pages;
    if (page != NULL) {
        do {
            if ((page->flags & PAGE_KIND) == shape.kind) {
                for (i = 0; i < shape.slots; i++) {
                    if (page->slot[i] == NULL) {
                        found = page;
                        slot = i;
                        i = shape.slots;
                        page = NULL;
                    }
                }
            }
            if (found == NULL) {
                page = page->next;
            }
        } while (page != NULL);
    }
    if (found == NULL) {
        found = fb_vq_take();
        if (found == NULL) {
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        for (i = 0; i < SLOTS; i++) {
            found->slot[i] = NULL;
        }
        slot = 0;
        fb_vq_push(&fb_vq_pages, found);
        found->flags |= shape.kind;
        size = shape.size;
        if (kmiDeviceExtension.capabilities & KMI_CAP_BALANCE_BANKS) {
            kmiFBgetfreememEx(&bank0, &bank1);
            if (bank0 < bank1) {
                status = fb_alloc_vq(1, size, found);
            } else {
                status = fb_alloc_vq(0, size, found);
            }
        } else {
            status = fb_alloc_vq(1, size, found);
        }
        if (status != KMSTATUS_SUCCESS) {
            /* @bug the record goes back to the pool, but stays on
             * fb_vq_pages. a later kmiVQalloc can give a texture a slot in its
             * page, at an offset no block holds. it can also take the record
             * again and push it a second time, which joins the list into a
             * loop */
            fb_vq_drop(found);
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
    }
    surface->pSurface = (PKMDWORD)found->offset + (slot * (shape.codebook / 4));
    found->slot[slot] = surface;
    found->flags |= PAGE_USED;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiFBfree(KMINT32 offset)
{
    struct fb_block *block;
    struct fb_block *twin;
    short bank;
    short twin_bank;
    KMINT32 twin_offset;
    KMSTATUS status;

    block = fb_find_used(offset, &bank);
    if (block == NULL) {
        return KMSTATUS_INVALID_ADDRESS;
    }
    if (block->flags & BLOCK_PAIRED) {
        if (bank == 0) {
            twin_offset = fb_bank0_size;
            twin_offset += offset;
        } else {
            twin_offset = offset - fb_bank0_size;
        }
        twin = fb_find_used(twin_offset, &twin_bank);
        if (twin == NULL) {
            fb_release(bank, block);
            return KMSTATUS_SUCCESS;
        }
        if (twin->flags & BLOCK_LIVE) {
            block->flags &= ~BLOCK_LIVE;
            status = KMSTATUS_SUCCESS;
        } else {
            fb_release(bank, block);
            status = fb_release(twin_bank, twin);
        }
    } else {
        status = fb_release(bank, block);
    }
    return status;
}

KMSTATUS kmiFBfreeEx(PKMDWORD first, PKMDWORD second)
{
    KMSTATUS status;

    first = (PKMDWORD)fb_to_64bit((KMDWORD)first);
    status = kmiFBfree((KMINT32)first);
    if (status != KMSTATUS_SUCCESS) {
        first = (PKMDWORD)fb_to_64bit((KMDWORD)second);
        status = kmiFBfree((KMINT32)first);
    }
    return status;
}

KMSTATUS kmiVQFBfree(KMSURFACEDESC *surface)
{
#ifdef NONMATCHING
    struct fb_vq_shape shape = {0};
#else
    struct fb_vq_shape shape;
#endif
    struct fb_vq_page *page;
    struct fb_vq_page *found;
    KMDWORD i;
    KMDWORD slot;
    KMBOOLEAN used;
    KMDWORD address;
    KMSTATUS status;

    /* @bug a width other than 8, 16, 32 or 64 leaves shape holding values
     * nothing has set. the port zeroes it first */
    fb_vq_shape_for(&shape, surface);
    found = NULL;
    page = fb_vq_pages;
    if (page != NULL) {
        do {
            if ((page->flags & PAGE_KIND) == shape.kind) {
                for (i = 0; i < shape.slots; i++) {
                    if (page->slot[i] != NULL) {
                        address = (KMDWORD)((PKMDWORD)page->offset +
                                            (i * (shape.codebook / 4)));
                        if (address == (KMDWORD)surface->pSurface) {
                            found = page;
                            slot = i;
                            i = shape.slots;
                            page = NULL;
                        }
                    }
                }
            }
            if (found == NULL) {
                page = page->next;
            }
        } while (page != NULL);
    }
    if (found != NULL) {
        found->slot[slot] = NULL;
        used = FALSE;
        for (i = 0; i < shape.slots; i++) {
            if (found->slot[i] != NULL) {
                used = TRUE;
            }
        }
        if (!used) {
            status = kmiFBfree(found->offset);
            if (status != KMSTATUS_SUCCESS) {
                return status;
            }
            fb_vq_remove(&fb_vq_pages, found);
            fb_vq_drop(found);
        }
        return KMSTATUS_SUCCESS;
    }
    return KMSTATUS_INVALID_ADDRESS;
}

KMSTATUS kmiFBgetfreemem(KMINT32 *bank0, KMINT32 *bank1, KMINT32 *vq,
                         KMINT32 *largest)
{
    struct fb_block *block;
    struct fb_vq_page *page;
    KMINT32 free0;
    KMINT32 free1;
    KMINT32 idle0;
    KMINT32 idle1;
    KMINT32 largest0;
    KMINT32 largest1;
    KMINT32 vq_free;
    KMINT32 bytes;
    KMINT32 slots;
    int i;

    free0 = free1 = idle0 = idle1 = 0;
    largest0 = largest1 = 0;
    vq_free = 0;
    block = fb_banks[0].free;
    while (block != NULL) {
        if (block->size > largest0) {
            largest0 = block->size;
        }
        free0 += block->size;
        block = block->next;
    }
    block = fb_banks[0].used;
    while (block != NULL) {
        if (!(block->flags & BLOCK_LIVE)) {
            if (block->size > largest0) {
                largest0 = block->size;
            }
            idle0 += block->size;
        }
        block = block->next;
    }
    block = fb_banks[1].free;
    while (block != NULL) {
        if (block->size > largest1) {
            largest1 = block->size;
        }
        free1 += block->size;
        block = block->next;
    }
    block = fb_banks[1].used;
    while (block != NULL) {
        if (!(block->flags & BLOCK_LIVE)) {
            if (block->size > largest1) {
                largest1 = block->size;
            }
            idle1 += block->size;
        }
        block = block->next;
    }
    page = fb_vq_pages;
    while (page != NULL) {
        /* each free slot adds the bytes of one texture of the page's kind:
         * its codebook and its index */
        switch (page->flags & PAGE_KIND) {
        case KIND_8:
            bytes = 0x90;
            slots = 16;
            break;
        case KIND_8_MIPMAPS:
            bytes = 0xa0;
            slots = 16;
            break;
        case KIND_16:
            bytes = 0xc0;
            slots = 16;
            break;
        case KIND_16_MIPMAPS:
            bytes = 0xe0;
            slots = 16;
            break;
        case KIND_32:
            bytes = 0x200;
            slots = 8;
            break;
        case KIND_32_MIPMAPS:
            bytes = 0x360;
            slots = 4;
            break;
        case KIND_64:
            bytes = 0x800;
            slots = 2;
            break;
        case KIND_64_MIPMAPS:
            bytes = 0xd60;
            slots = 1;
            break;
        default:
            bytes = 0;
            slots = 0;
            break;
        }
        for (i = 0; i < slots; i++) {
            if (page->slot[i] == NULL) {
                vq_free += bytes;
            }
        }
        page = page->next;
    }
    *bank0 = free0 + idle0;
    *bank1 = free1 + idle1;
    *vq = vq_free;
    *largest = largest0 < largest1 ? largest1 : largest0;
    return KMSTATUS_SUCCESS;
}

/* store in *bank0 and *bank1 the bytes of the largest free or idle block in
 * each bank, or 0 for a bank with none. it returns KMSTATUS_SUCCESS */
KMSTATUS kmiFBgetfreememEx(KMINT32 *bank0, KMINT32 *bank1)
{
    struct fb_block *block;
    KMINT32 largest0;
    KMINT32 largest1;

    largest0 = largest1 = 0;
    block = fb_banks[0].free;
    while (block != NULL) {
        if (block->size > largest0) {
            largest0 = block->size;
        }
        block = block->next;
    }
    block = fb_banks[0].used;
    while (block != NULL) {
        if (!(block->flags & BLOCK_LIVE) && block->size > largest0) {
            largest0 = block->size;
        }
        block = block->next;
    }
    block = fb_banks[1].free;
    while (block != NULL) {
        if (block->size > largest1) {
            largest1 = block->size;
        }
        block = block->next;
    }
    block = fb_banks[1].used;
    while (block != NULL) {
        if (!(block->flags & BLOCK_LIVE) && block->size > largest1) {
            largest1 = block->size;
        }
        block = block->next;
    }
    *bank0 = largest0;
    *bank1 = largest1;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiFBSortQueue(void)
{
    fb_list_sort(&fb_banks[0].used, &fb_banks[0].used_tail);
    fb_list_sort(&fb_banks[1].used, &fb_banks[1].used_tail);
    fb_list_sort(&fb_banks[0].free, &fb_banks[0].free_tail);
    fb_list_sort(&fb_banks[1].free, &fb_banks[1].free_tail);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiFBGarbageCollect(void)
{
    KMSTATUS status;

    status = fb_compact(&fb_banks[0].free, &fb_banks[0].free_tail,
                        &fb_banks[0].used, &fb_banks[0].used_tail);
    if (status == KMSTATUS_SUCCESS) {
        status = fb_compact(&fb_banks[1].free, &fb_banks[1].free_tail,
                            &fb_banks[1].used, &fb_banks[1].used_tail);
    }
    return status;
}

/* the offset in block for a mipmap of size bytes, or -1 when none fits.
 * surface goes unread. a mipmap of at most LEVEL_32X32 bytes crosses no PAGE
 * boundary. it goes at the block's start, or else at the first boundary above
 * the start. a larger mipmap goes LEVEL_32X32 bytes below a boundary, so that
 * its 32-by-32 level starts on the boundary. that boundary is the first above
 * the block's start with LEVEL_32X32 bytes of the block below it. the mipmap
 * at the offset returned can end past the block's end */
static KMINT32 fb_place_mipmap(struct fb_block *block, KMDWORD size,
                               KMSURFACEDESC *surface)
{
    KMDWORD page;
    KMDWORD end;
    KMINT32 offset;

    page = (block->offset + PAGE) & ~(PAGE - 1);
    end = block->offset + block->size;
    if (size <= LEVEL_32X32) {
        if (page >= end || page - block->offset >= size) {
            offset = block->offset;
        } else if (end - page >= size) {
            offset = page;
        } else {
            offset = -1;
        }
    } else {
        /* @bug the test takes the mipmap's end as an offset into the block,
         * and the block's end as an offset into video memory. so it can pass
         * an offset that puts the mipmap past the block's end. fb_find_pair
         * tries no offset past the last that fits, so the test never meets
         * such an offset */
        if (page - block->offset >= LEVEL_32X32) {
            if (page - block->offset + size - LEVEL_32X32 <= end) {
                offset = page - LEVEL_32X32;
            } else {
                offset = -1;
            }
        } else {
            page += PAGE;
            if (page - block->offset + size - LEVEL_32X32 <= end) {
                offset = page - LEVEL_32X32;
            } else {
                offset = -1;
            }
        }
    }
    return offset;
}

/* the search fb_find_pair made in the last free block large enough.
 * SEARCH_STEPS tries offsets ALIGN bytes apart. SEARCH_MIPMAP tries
 * fb_place_mipmap's offset and those PAGE bytes apart above it first */
enum { SEARCH_NONE, SEARCH_STEPS, SEARCH_MIPMAP };

/* the offset of a free pair of size bytes, or -1 for none. size rounds up to a
 * multiple of ALIGN. the offset is bank 0's half's, and the twin lies at the
 * same offset into bank 1. the search walks bank 0's free blocks in list order.
 * it takes the first offset whose twin is free too. for most surfaces, it tries
 * each block's offsets ALIGN bytes apart from the block's start. a mipmap
 * without VQ or a palette tries fb_place_mipmap's offset instead, and those
 * PAGE bytes apart above it. with no such offset in any block, the mipmap takes
 * the first offset the ALIGN steps found */
static KMINT32 fb_find_pair(KMINT32 size, KMSURFACEDESC *surface)
{
    struct fb_block *block;
    KMINT32 rest;
    KMINT32 last;
    KMINT32 offset;
    KMINT32 fallback;
    KMINT32 placed;
    KMINT32 search;
    KMSTATUS status;

    fallback = 0;
    search = SEARCH_NONE;
    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    block = fb_banks[0].free;
    if (block != NULL) {
        do {
            if (block->size >= size) {
                last = block->offset + block->size - size;
                if ((surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) != 0 &&
                    (surface->fSurfaceFlags & KM_SURFACEFLAGS_VQ) == 0 &&
                    (surface->fSurfaceFlags & KM_SURFACEFLAGS_PALETTIZED) ==
                        0) {
                    placed = fb_place_mipmap(block, size, surface);
                    if (placed >= 0) {
                        for (offset = placed; offset <= last; offset += PAGE) {
                            status =
                                fb_check_free(1, fb_bank0_size + offset, size);
                            if (status == KMSTATUS_SUCCESS) {
                                return offset;
                            }
                        }
                    }
                    search = SEARCH_MIPMAP;
                    /* @bug zero doubles as the missing offset, so a valid
                     * fit at offset 0 can be lost */
                    if (fallback == 0) {
                        for (offset = block->offset; offset <= last;
                             offset += ALIGN) {
                            status =
                                fb_check_free(1, fb_bank0_size + offset, size);
                            if (status == KMSTATUS_SUCCESS) {
                                fallback = offset;
                                offset = last;
                            }
                        }
                    }
                } else {
                    search = SEARCH_STEPS;
                    for (offset = block->offset; offset <= last;
                         offset += ALIGN) {
                        status = fb_check_free(1, fb_bank0_size + offset, size);
                        if (status == KMSTATUS_SUCCESS) {
                            return offset;
                        }
                    }
                }
            }
            block = block->next;
        } while (block != NULL);
    }
    if (search == SEARCH_MIPMAP && fallback != 0) {
        return fallback;
    }
    return -1;
}

/* KMSTATUS_SUCCESS when one free block in bank holds the size bytes at offset,
 * and else KMSTATUS_NOT_ENOUGH_MEMORY. the test takes size as given */
static KMSTATUS fb_check_free(short bank, KMINT32 offset, KMINT32 size)
{
    struct fb_block *block;
    struct fb_block *found;
    KMINT32 end;

    end = offset + size;
    /* the rounding comes after end is set, so it changes nothing */
    if (size % ALIGN != 0) {
        size += ALIGN - (size % ALIGN);
    }
    found = NULL;
    block = fb_banks[bank].free;
    if (block != NULL) {
        do {
            if (block->offset <= offset &&
                block->offset + block->size > offset && block->offset <= end &&
                block->offset + block->size >= end) {
                found = block;
                block = NULL;
            } else {
                block = block->next;
            }
        } while (block != NULL);
    }
    if (found == NULL) {
        return KMSTATUS_NOT_ENOUGH_MEMORY;
    }
    return KMSTATUS_SUCCESS;
}

/* allocate size bytes at offset in bank for surface, from the free block that
 * holds them. the allocation rounds size up to a multiple of 32. when the free
 * block has that size, surface takes all of it. pSurface then gets the block's
 * start, which can lie below offset. the block takes BLOCK_PLACED0 or
 * BLOCK_PLACED1 by bank, and BLOCK_PAIRED and BLOCK_LIVE as paired and live
 * say. fb_alloc_at returns KMSTATUS_NOT_ENOUGH_MEMORY when no free block holds
 * the bytes or no block record is left. otherwise it returns
 * KMSTATUS_SUCCESS */
static KMSTATUS fb_alloc_at(short bank, KMINT32 offset, KMINT32 size,
                            KMSURFACEDESC *surface, KMBOOLEAN paired,
                            KMBOOLEAN live)
{
    struct fb_block *block;
    struct fb_block *found;
    struct fb_block *taken;
    struct fb_block *after;
    KMINT32 end;
    KMINT32 rest;
    KMINT32 left;
    KMINT32 whole;
    KMINT32 before;

    end = offset + size;
    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    found = NULL;
    block = fb_banks[bank].free;
    if (block != NULL) {
        do {
            if (block->offset <= offset &&
                block->offset + block->size > offset && block->offset <= end &&
                block->offset + block->size >= end) {
                found = block;
                block = NULL;
            } else {
                block = block->next;
            }
        } while (block != NULL);
    }
    if (found == NULL) {
        return KMSTATUS_NOT_ENOUGH_MEMORY;
    }
    if (found->size == size) {
        fb_list_remove(&fb_banks[bank].free, &fb_banks[bank].free_tail, found);
        fb_list_push(&fb_banks[bank].used, &fb_banks[bank].used_tail, found);
        surface->pSurface = (PKMDWORD)found->offset;
        found->owner.surface = surface;
        found->flags = BLOCK_TAKEN;
        if (bank == 0) {
            found->flags |= BLOCK_PLACED0;
        } else {
            found->flags |= BLOCK_PLACED1;
        }
        if (paired) {
            found->flags |= BLOCK_PAIRED;
        }
        if (live) {
            found->flags |= BLOCK_LIVE;
        }
        fb_banks[bank].free_size -= found->size;
    } else if (found->offset == offset) {
        taken = fb_block_take();
        if (taken == NULL) {
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        taken->offset = found->offset;
        taken->size = size;
        left = found->size - size;
        found->size = left;
        found->offset += size;
        fb_list_push(&fb_banks[bank].used, &fb_banks[bank].used_tail, taken);
        surface->pSurface = (PKMDWORD)taken->offset;
        taken->owner.surface = surface;
        if (bank == 0) {
            taken->flags |= BLOCK_PLACED0;
        } else {
            taken->flags |= BLOCK_PLACED1;
        }
        if (paired) {
            taken->flags |= BLOCK_PAIRED;
        }
        if (live) {
            taken->flags |= BLOCK_LIVE;
        }
        fb_banks[bank].free_size -= taken->size;
    } else if (found->offset + found->size == end) {
        taken = fb_block_take();
        if (taken == NULL) {
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        left = found->size - size;
        found->size = left;
        taken->offset = offset;
        taken->size = size;
        fb_list_push(&fb_banks[bank].used, &fb_banks[bank].used_tail, taken);
        surface->pSurface = (PKMDWORD)taken->offset;
        taken->owner.surface = surface;
        if (bank == 0) {
            taken->flags |= BLOCK_PLACED0;
        } else {
            taken->flags |= BLOCK_PLACED1;
        }
        if (paired) {
            taken->flags |= BLOCK_PAIRED;
        }
        if (live) {
            taken->flags |= BLOCK_LIVE;
        }
        fb_banks[bank].free_size -= taken->size;
    } else {
        taken = fb_block_take();
        if (taken == NULL) {
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        after = fb_block_take();
        if (after == NULL) {
            fb_block_drop(taken);
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        whole = found->size;
        before = offset - found->offset;
        found->size = before;
        taken->offset = offset;
        taken->size = size;
        fb_list_push(&fb_banks[bank].used, &fb_banks[bank].used_tail, taken);
        after->offset = offset + size;
        after->size = whole - size - before;
        fb_list_insert(&fb_banks[bank].free_tail, after,
                       fb_banks[bank].free_tail);
        surface->pSurface = (PKMDWORD)taken->offset;
        taken->owner.surface = surface;
        if (bank == 0) {
            taken->flags |= BLOCK_PLACED0;
        } else {
            taken->flags |= BLOCK_PLACED1;
        }
        if (paired) {
            taken->flags |= BLOCK_PAIRED;
        }
        if (live) {
            taken->flags |= BLOCK_LIVE;
        }
        fb_banks[bank].free_size -= taken->size;
    }
    return KMSTATUS_SUCCESS;
}

/* allocate size bytes at the start of the first free block in bank that holds
 * them. size is rounded up to a multiple of 32 first. flag must be BLOCK_FRAME
 * or BLOCK_TA. for BLOCK_FRAME, owner points to a surface whose pSurface gets
 * the offset in the 64-bit view. for BLOCK_TA, it points to a PKMDWORD that
 * gets it. the block takes flag and BLOCK_LIVE. fb_alloc_frame returns
 * KMSTATUS_NOT_ENOUGH_MEMORY when no free block holds the bytes or no block
 * record is left. otherwise it returns KMSTATUS_SUCCESS */
static KMSTATUS fb_alloc_frame(short bank, KMINT32 size, void *owner,
                               short flag)
{
    struct fb_block *block;
    struct fb_block *found;
    struct fb_block *taken;
    KMINT32 rest;
    KMINT32 left;
    KMSURFACEDESC *surface;
    PKMDWORD *ta;

    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    found = NULL;
    block = fb_banks[bank].free;
    if (block != NULL) {
        do {
            if (block->size >= size) {
                found = block;
                block = NULL;
            } else {
                block = block->next;
            }
        } while (block != NULL);
    }
    if (found == NULL) {
        return KMSTATUS_NOT_ENOUGH_MEMORY;
    }
    if (found->size == size) {
        fb_list_remove(&fb_banks[bank].free, &fb_banks[bank].free_tail, found);
        fb_list_push(&fb_banks[bank].used, &fb_banks[bank].used_tail, found);
        found->flags = BLOCK_TAKEN;
        switch (flag) {
        case BLOCK_FRAME:
            surface = owner;
            surface->pSurface = (PKMDWORD)found->offset;
            found->owner.surface = surface;
            found->flags |= BLOCK_FRAME;
            break;
        case BLOCK_TA:
            ta = (PKMDWORD *)owner;
            *ta = (PKMDWORD)found->offset;
            found->owner.ta = ta;
            found->flags |= BLOCK_TA;
            break;
        default:
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        found->flags |= BLOCK_LIVE;
        fb_banks[bank].free_size -= found->size;
    } else {
        taken = fb_block_take();
        if (taken == NULL) {
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        taken->offset = found->offset;
        taken->size = size;
        left = found->size - size;
        found->size = left;
        found->offset = size + found->offset;
        fb_list_push(&fb_banks[bank].used, &fb_banks[bank].used_tail, taken);
        switch (flag) {
        case BLOCK_FRAME:
            surface = owner;
            surface->pSurface = (PKMDWORD)taken->offset;
            taken->owner.surface = surface;
            taken->flags |= BLOCK_FRAME;
            break;
        case BLOCK_TA:
            ta = (PKMDWORD *)owner;
            *ta = (PKMDWORD)taken->offset;
            taken->owner.ta = ta;
            taken->flags |= BLOCK_TA;
            break;
        default:
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        taken->flags |= BLOCK_LIVE;
        fb_banks[bank].free_size -= taken->size;
    }
    return KMSTATUS_SUCCESS;
}

/* allocate size bytes for surface as fb_alloc_frame does with BLOCK_FRAME, but
 * mark the block BLOCK_TEXTURE0 or BLOCK_TEXTURE1 by bank */
static KMSTATUS fb_alloc_texture(short bank, KMINT32 size,
                                 KMSURFACEDESC *surface)
{
    struct fb_block *block;
    struct fb_block *found;
    struct fb_block *taken;
    KMINT32 rest;
    KMINT32 left;

    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    found = NULL;
    block = fb_banks[bank].free;
    if (block != NULL) {
        do {
            if (block->size >= size) {
                found = block;
                block = NULL;
            } else {
                block = block->next;
            }
        } while (block != NULL);
    }
    if (found == NULL) {
        return KMSTATUS_NOT_ENOUGH_MEMORY;
    }
    if (found->size == size) {
        fb_list_remove(&fb_banks[bank].free, &fb_banks[bank].free_tail, found);
        fb_list_push(&fb_banks[bank].used, &fb_banks[bank].used_tail, found);
        surface->pSurface = (PKMDWORD)found->offset;
        found->owner.surface = surface;
        found->flags = BLOCK_TAKEN;
        if (bank == 0) {
            found->flags |= BLOCK_TEXTURE0;
        } else {
            found->flags |= BLOCK_TEXTURE1;
        }
        found->flags |= BLOCK_LIVE;
        fb_banks[bank].free_size -= found->size;
    } else {
        taken = fb_block_take();
        if (taken == NULL) {
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        taken->offset = found->offset;
        taken->size = size;
        left = found->size - size;
        found->size = left;
        found->offset += size;
        fb_list_push(&fb_banks[bank].used, &fb_banks[bank].used_tail, taken);
        surface->pSurface = (PKMDWORD)taken->offset;
        taken->owner.surface = surface;
        if (bank == 0) {
            taken->flags |= BLOCK_TEXTURE0;
        } else {
            taken->flags |= BLOCK_TEXTURE1;
        }
        taken->flags |= BLOCK_LIVE;
        fb_banks[bank].free_size -= taken->size;
    }
    return KMSTATUS_SUCCESS;
}

/* where fb_alloc_vq puts a VQ page in the free block it takes. VQ_AT_PAGE is
 * the first PAGE boundary above the block's start */
enum { VQ_NOWHERE, VQ_AT_START, VQ_AT_PAGE };

/* allocate size bytes in bank for page, rounded up to a multiple of 32, and set
 * page's offset. fb_alloc_vq takes the first free block that holds the page at
 * a PAGE boundary or across none. the page goes at the block's start when the
 * start is a boundary. it also goes there when it crosses no boundary from the
 * start. otherwise fb_alloc_vq_at puts it at the first boundary above the
 * start. with no such block, the page goes at the start of the first free block
 * that holds it. fb_alloc_vq returns KMSTATUS_NOT_ENOUGH_MEMORY when no free
 * block holds the page or no block record is left. otherwise it returns
 * KMSTATUS_SUCCESS */
static KMSTATUS fb_alloc_vq(short bank, KMINT32 size, struct fb_vq_page *page)
{
    struct fb_block *block;
    struct fb_block *found;
    struct fb_block *fallback;
    struct fb_block *taken;
    KMINT32 rest;
    KMINT32 placement;
    KMINT32 start;
    KMINT32 end;
    KMINT32 left;

    placement = VQ_NOWHERE;
    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    fallback = NULL;
    found = NULL;
    block = fb_banks[bank].free;
    if (block != NULL) {
        do {
            if (block->size >= size) {
                if (fallback == NULL) {
                    fallback = block;
                }
                if (block->offset % PAGE != 0) {
                    start = (block->offset + PAGE) & ~(PAGE - 1);
                    end = block->offset + block->size;
                    if (start >= end) {
                        placement = VQ_AT_START;
                        found = block;
                        block = NULL;
                    } else if (start - block->offset >= size) {
                        placement = VQ_AT_START;
                        found = block;
                        block = NULL;
                    } else if (end - start >= size) {
                        placement = VQ_AT_PAGE;
                        found = block;
                        block = NULL;
                    } else {
                        block = block->next;
                    }
                } else {
                    start = block->offset;
                    placement = VQ_AT_START;
                    found = block;
                    block = NULL;
                }
            } else {
                block = block->next;
            }
        } while (block != NULL);
    }
    if (placement == VQ_NOWHERE && fallback != NULL) {
        placement = VQ_AT_START;
        found = fallback;
    }
    if (found == NULL) {
        return KMSTATUS_NOT_ENOUGH_MEMORY;
    }
    if (placement == VQ_AT_PAGE) {
        return fb_alloc_vq_at(bank, start, size, page, FALSE, TRUE);
    }
    if (found->size == size) {
        fb_list_remove(&fb_banks[bank].free, &fb_banks[bank].free_tail, found);
        fb_list_push(&fb_banks[bank].used, &fb_banks[bank].used_tail, found);
        page->offset = found->offset;
        found->owner.page = page;
        found->flags = BLOCK_TAKEN;
        if (bank == 0) {
            found->flags |= BLOCK_VQ0;
        } else {
            found->flags |= BLOCK_VQ1;
        }
        found->flags |= BLOCK_LIVE;
        fb_banks[bank].free_size -= found->size;
    } else {
        taken = fb_block_take();
        if (taken == NULL) {
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        taken->offset = found->offset;
        taken->size = size;
        left = found->size - size;
        found->size = left;
        found->offset += size;
        fb_list_push(&fb_banks[bank].used, &fb_banks[bank].used_tail, taken);
        page->offset = taken->offset;
        taken->owner.page = page;
        if (bank == 0) {
            taken->flags |= BLOCK_VQ0;
        } else {
            taken->flags |= BLOCK_VQ1;
        }
        taken->flags |= BLOCK_LIVE;
        fb_banks[bank].free_size -= taken->size;
    }
    return KMSTATUS_SUCCESS;
}

/* the smallest idle half of a texture pair in bank that holds size bytes, or
 * null. its twin's surface must have surface's flags. of two the same size,
 * the one nearer the used list's head wins */
static struct fb_block *fb_find_idle(short bank, KMINT32 size,
                                     KMSURFACEDESC *surface)
{
    struct fb_block *block;
    struct fb_block *best;
    struct fb_block *twin;
    KMINT32 smallest;
    KMINT32 twin_offset;
    short twin_bank;

    smallest = KM_TEXTURE_BANK_SIZE;
    best = NULL;
    block = fb_banks[bank].used;
    if (block != NULL) {
        do {
            if (!(block->flags & BLOCK_LIVE) && (block->flags & BLOCK_PAIRED) &&
                (block->flags & (BLOCK_PLACED0 | BLOCK_PLACED1)) &&
                block->size >= size && block->size < smallest) {
                if (bank == 0) {
                    twin_offset = block->offset + fb_bank0_size;
                } else {
                    twin_offset = block->offset - fb_bank0_size;
                }
                twin = fb_find_used(twin_offset, &twin_bank);
                if (twin != NULL && twin->owner.surface->fSurfaceFlags ==
                                        surface->fSurfaceFlags) {
                    smallest = block->size;
                    best = block;
                }
            }
            block = block->next;
        } while (block != NULL);
    }
    return best;
}

/* the allocated block that starts at offset, or null. *bank gets the bank
 * offset lies in, either way */
static struct fb_block *fb_find_used(KMINT32 offset, short *bank)
{
    struct fb_block *block;
    struct fb_block *found;

    if (offset < (KMINT32)fb_bank1_base) {
        *bank = 0;
    } else {
        *bank = 1;
    }
    found = NULL;
    block = fb_banks[*bank].used;
    if (block != NULL) {
        do {
            if (block->offset == offset) {
                found = block;
                block = NULL;
            } else {
                block = block->next;
            }
        } while (block != NULL);
    }
    return found;
}

/* move block from bank's used list to the head of its free list, merged with
 * each free block it touches. each merge returns a record to the pool.
 * fb_release returns KMSTATUS_SUCCESS */
static KMSTATUS fb_release(short bank, struct fb_block *block)
{
    struct fb_block *cursor;
    struct fb_block *touching;

    block->flags &= ~BLOCK_LIVE;
    fb_list_remove(&fb_banks[bank].used, &fb_banks[bank].used_tail, block);
    fb_banks[bank].free_size += block->size;
    touching = NULL;
    cursor = fb_banks[bank].free;
    if (cursor != NULL) {
        do {
            if (cursor->offset == block->offset + block->size ||
                block->offset == cursor->offset + cursor->size) {
                touching = cursor;
                cursor = NULL;
            } else {
                cursor = cursor->next;
            }
        } while (cursor != NULL);
    }
    if (touching != NULL) {
        do {
            if (touching->offset == block->offset + block->size) {
                touching->offset = block->offset;
                touching->size += block->size;
            } else {
                touching->size += block->size;
            }
            fb_block_drop(block);
            fb_list_remove(&fb_banks[bank].free, &fb_banks[bank].free_tail,
                           touching);
            block = touching;
            touching = NULL;
            cursor = fb_banks[bank].free;
            if (cursor != NULL) {
                do {
                    if (cursor->offset == block->offset + block->size ||
                        block->offset == cursor->offset + cursor->size) {
                        touching = cursor;
                        cursor = NULL;
                    } else {
                        cursor = cursor->next;
                    }
                } while (cursor != NULL);
            }
        } while (touching != NULL);
        fb_list_push(&fb_banks[bank].free, &fb_banks[bank].free_tail, block);
    } else {
        fb_list_push(&fb_banks[bank].free, &fb_banks[bank].free_tail, block);
    }
    return KMSTATUS_SUCCESS;
}

/* a record from the pool, with BLOCK_TAKEN its only flag, or null when every
 * record is taken */
static struct fb_block *fb_block_take(void)
{
    int i;

    for (i = 0; i < BLOCKS; i++) {
        if ((fb_blocks[i].flags & BLOCK_TAKEN) == 0) {
            fb_blocks[i].flags = BLOCK_TAKEN;
            return &fb_blocks[i];
        }
    }
    return NULL;
}

static void fb_block_drop(struct fb_block *block)
{
    int i;

    for (i = 0; i < BLOCKS; i++) {
        if (&fb_blocks[i] == block) {
            fb_blocks[i].flags &= ~BLOCK_TAKEN;
        }
    }
}

static void fb_list_push(struct fb_block **head, struct fb_block **tail,
                         struct fb_block *block)
{
    struct fb_block *first;

    if (*head == NULL) {
        block->prev = NULL;
        block->next = NULL;
        *head = block;
        *tail = block;
    } else {
        first = *head;
        block->prev = first->prev;
        block->next = *head;
        first->prev = block;
        *head = block;
    }
}

/* insert block after prev, in a list whose tail is *tail */
static void fb_list_insert(struct fb_block **tail, struct fb_block *block,
                           struct fb_block *prev)
{
    struct fb_block *next;

    if (prev->next == NULL) {
        *tail = block;
        block->prev = prev;
        block->next = NULL;
    } else {
        next = prev->next;
        next->prev = block;
        block->prev = prev;
        block->next = prev->next;
    }
    prev->next = block;
}

struct fb_links {
    struct fb_block *prev;
    struct fb_block *next;
};

static void fb_list_remove(struct fb_block **head, struct fb_block **tail,
                           struct fb_block *block)
{
    /* block's links, copied to the stack. the volatile makes each use below
     * load its link back from the stack, and not from block */
    volatile struct fb_links links;
    struct fb_block *prev = block->prev;

    links.prev = prev;
    links.next = block->next;
    if (prev == NULL) {
        *head = block->next;
    } else {
        links.prev->next = block->next;
    }
    if (block->next == NULL) {
        *tail = block->prev;
    } else {
        links.next->prev = block->prev;
    }
}

/* copy size bytes of video memory from src down to dst through a buffer on the
 * stack. the runs can overlap, but dst must not be above src. src and dst are
 * offsets in the 64-bit view */
static void fb_move(KMDWORD dst, KMDWORD src, KMDWORD size)
{
    KMDWORD buffer[CHUNK / 4];
    KMDWORD line;
    int i;

    if (size > CHUNK) {
        do {
            kmiCopyFromFrameBuffer(&buffer[0], src, CHUNK);
            line = (KMDWORD)&buffer[0];
            for (i = 0; i < CHUNK / CACHE_LINE; i++) {
                kmiPurgeCache((void *)line);
                line += CACHE_LINE;
            }
            kmiCopyToFrameBuffer(dst, &buffer[0], CHUNK);
            src += CHUNK;
            dst += CHUNK;
            size -= CHUNK;
        } while (size > CHUNK);
    }
    kmiCopyFromFrameBuffer(&buffer[0], src, size);
    line = (KMDWORD)&buffer[0];
    for (i = 0; i < CHUNK / CACHE_LINE; i++) {
        kmiPurgeCache((void *)line);
        line += CACHE_LINE;
    }
    kmiCopyToFrameBuffer(dst, &buffer[0], size);
}

/* sort a list by offset, lowest first. each pass moves the unsorted part's
 * block with the largest offset to the end of that part */
static void fb_list_sort(struct fb_block **head, struct fb_block **tail)
{
    struct fb_block *cursor;
    struct fb_block *largest;
    int count = 0;
    int left;
    int i;
    int j;

    if (*head == NULL) {
        return;
    }
    largest = cursor = *head;
    do {
        if (cursor->offset > largest->offset) {
            largest = cursor;
        }
        cursor = cursor->next;
        count++;
    } while (cursor != NULL);
    if (count > 1) {
        if (*tail != largest) {
            fb_list_remove(head, tail, largest);
            fb_list_insert(tail, largest, *tail);
        }
        count -= 2;
        left = count;
        for (i = 0; i < count; i++) {
            largest = cursor = *head;
            for (j = 0; j < left; j++) {
                cursor = cursor->next;
                if (cursor->offset > largest->offset) {
                    largest = cursor;
                }
            }
            if (cursor != largest) {
                fb_list_remove(head, tail, largest);
                fb_list_insert(tail, largest, cursor);
            }
            --left;
        }
    }
}

/* what fb_compact does with an allocated block: leaves it, or moves a texture
 * or a VQ page */
enum { STAYS, MOVES_TEXTURE, MOVES_VQ_PAGE };

/* move a bank's unpaired textures and VQ pages down, each into the free block
 * right below it. the free block moves up past the moved one, and joins the
 * next free block if they touch. both lists must be sorted by offset. frame
 * buffers, tile accelerator buffers and paired blocks stay where they are.
 *
 * a move first splits the free block at the next multiple of ALIGN, when its
 * offset isn't one. the bytes below the split stay a free block of their own. a
 * moved texture's surface takes the new offset. so do a moved page and the
 * surfaces in its slots. fb_compact returns KMSTATUS_NOT_ENOUGH_MEMORY when a
 * split finds no block record left, and the compaction stops there. otherwise
 * it returns KMSTATUS_SUCCESS */
static KMSTATUS fb_compact(struct fb_block **free, struct fb_block **free_tail,
                           struct fb_block **used, struct fb_block **used_tail)
{
    struct fb_block *gap;
    struct fb_block *block;
    struct fb_block *next;
    struct fb_block *head;
    struct fb_block *prev;
    KMDWORD move;
    KMDWORD moved;
    int i;

    gap = *free;
    block = *used;
    if (gap == NULL) {
        return KMSTATUS_SUCCESS;
    }
    if (block == NULL) {
        return KMSTATUS_SUCCESS;
    }
    do {
        move = STAYS;
        if ((block->flags & BLOCK_TEXTURE0) != 0 ||
            (block->flags & BLOCK_TEXTURE1) != 0 ||
            ((block->flags & BLOCK_PAIRED) == 0 &&
             (block->flags & BLOCK_PLACED0) != 0) ||
            ((block->flags & BLOCK_PAIRED) == 0 &&
             (block->flags & BLOCK_PLACED1) != 0)) {
            move = MOVES_TEXTURE;
        }
        if ((block->flags & BLOCK_VQ0) != 0 ||
            (block->flags & BLOCK_VQ1) != 0 ||
            ((block->flags & BLOCK_PAIRED) == 0 &&
             (block->flags & BLOCK_VQ_PLACED0) != 0) ||
            ((block->flags & BLOCK_PAIRED) == 0 &&
             (block->flags & BLOCK_VQ_PLACED1) != 0)) {
            move = MOVES_VQ_PAGE;
        }
        if (move != STAYS) {
            if (gap->offset + gap->size == block->offset) {
                if (gap->offset % ALIGN != 0) {
                    head = fb_block_take();
                    if (head == NULL) {
                        return KMSTATUS_NOT_ENOUGH_MEMORY;
                    }
                    head->offset = gap->offset;
                    gap->offset = (gap->offset + (ALIGN - 1)) & ~(ALIGN - 1);
                    head->size = gap->offset - head->offset;
                    gap->size = gap->size - head->size;
                    prev = gap->prev;
                    if (prev == NULL) {
                        fb_list_push(free, free_tail, head);
                    } else {
                        fb_list_insert(free_tail, head, prev);
                    }
                }
                fb_move(gap->offset, block->offset, block->size);
                moved = block->offset - gap->offset;
                block->offset = gap->offset;
                gap->offset = gap->offset + block->size;
                if (move == MOVES_TEXTURE) {
                    block->owner.surface->pSurface = (PKMDWORD)block->offset;
                } else {
                    block->owner.page->offset = block->offset;
                    for (i = 0; i < SLOTS; i++) {
                        if (block->owner.page->slot[i] != NULL) {
                            block->owner.page->slot[i]->pSurface -= moved / 4;
                        }
                    }
                }
                next = gap->next;
                if (next != NULL) {
                    if (gap->offset + gap->size == next->offset) {
                        gap->size = gap->size + next->size;
                        fb_list_remove(free, free_tail, next);
                        fb_block_drop(next);
                    }
                }
            }
            while (block != NULL && gap->offset > block->offset) {
                block = block->next;
            }
            if (block == NULL) {
                return KMSTATUS_SUCCESS;
            }
        } else {
            while (gap != NULL && gap->offset < block->offset) {
                gap = gap->next;
            }
            if (gap == NULL) {
                return KMSTATUS_SUCCESS;
            }
            while (block != NULL && gap->offset > block->offset) {
                block = block->next;
            }
            if (block == NULL) {
                return KMSTATUS_SUCCESS;
            }
        }
    } while (gap != NULL);
    return KMSTATUS_SUCCESS;
}

/* allocate size bytes at offset in bank for page, as fb_alloc_at does for a
 * surface. page's offset gets the block's offset. the block takes
 * BLOCK_VQ_PLACED0 or BLOCK_VQ_PLACED1 by bank */
static KMSTATUS fb_alloc_vq_at(short bank, KMINT32 offset, KMINT32 size,
                               struct fb_vq_page *page, KMBOOLEAN paired,
                               KMBOOLEAN live)
{
    struct fb_block *block;
    struct fb_block *found;
    struct fb_block *taken;
    struct fb_block *after;
    KMINT32 end;
    KMINT32 rest;
    KMINT32 left;
    KMINT32 whole;
    KMINT32 before;

    end = offset + size;
    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    found = NULL;
    block = fb_banks[bank].free;
    if (block != NULL) {
        do {
            if (block->offset <= offset &&
                block->offset + block->size > offset && block->offset <= end &&
                block->offset + block->size >= end) {
                found = block;
                block = NULL;
            } else {
                block = block->next;
            }
        } while (block != NULL);
    }
    if (found == NULL) {
        return KMSTATUS_NOT_ENOUGH_MEMORY;
    }
    if (found->size == size) {
        fb_list_remove(&fb_banks[bank].free, &fb_banks[bank].free_tail, found);
        fb_list_push(&fb_banks[bank].used, &fb_banks[bank].used_tail, found);
        page->offset = found->offset;
        found->owner.page = page;
        found->flags = BLOCK_TAKEN;
        if (bank == 0) {
            found->flags |= BLOCK_VQ_PLACED0;
        } else {
            found->flags |= BLOCK_VQ_PLACED1;
        }
        if (paired) {
            found->flags |= BLOCK_PAIRED;
        }
        if (live) {
            found->flags |= BLOCK_LIVE;
        }
        fb_banks[bank].free_size -= found->size;
    } else if (found->offset == offset) {
        taken = fb_block_take();
        if (taken == NULL) {
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        taken->offset = found->offset;
        taken->size = size;
        left = found->size - size;
        found->size = left;
        found->offset += size;
        fb_list_push(&fb_banks[bank].used, &fb_banks[bank].used_tail, taken);
        page->offset = taken->offset;
        taken->owner.page = page;
        if (bank == 0) {
            taken->flags |= BLOCK_VQ_PLACED0;
        } else {
            taken->flags |= BLOCK_VQ_PLACED1;
        }
        if (paired) {
            taken->flags |= BLOCK_PAIRED;
        }
        if (live) {
            taken->flags |= BLOCK_LIVE;
        }
        fb_banks[bank].free_size -= taken->size;
    } else if (found->offset + found->size == end) {
        taken = fb_block_take();
        if (taken == NULL) {
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        left = found->size - size;
        found->size = left;
        taken->offset = offset;
        taken->size = size;
        fb_list_push(&fb_banks[bank].used, &fb_banks[bank].used_tail, taken);
        page->offset = taken->offset;
        taken->owner.page = page;
        if (bank == 0) {
            taken->flags |= BLOCK_VQ_PLACED0;
        } else {
            taken->flags |= BLOCK_VQ_PLACED1;
        }
        if (paired) {
            taken->flags |= BLOCK_PAIRED;
        }
        if (live) {
            taken->flags |= BLOCK_LIVE;
        }
        fb_banks[bank].free_size -= taken->size;
    } else {
        taken = fb_block_take();
        if (taken == NULL) {
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        after = fb_block_take();
        if (after == NULL) {
            fb_block_drop(taken);
            return KMSTATUS_NOT_ENOUGH_MEMORY;
        }
        whole = found->size;
        before = offset - found->offset;
        found->size = before;
        taken->offset = offset;
        taken->size = size;
        fb_list_push(&fb_banks[bank].used, &fb_banks[bank].used_tail, taken);
        after->offset = offset + size;
        after->size = whole - size - before;
        fb_list_insert(&fb_banks[bank].free_tail, after,
                       fb_banks[bank].free_tail);
        page->offset = taken->offset;
        taken->owner.page = page;
        if (bank == 0) {
            taken->flags |= BLOCK_VQ_PLACED0;
        } else {
            taken->flags |= BLOCK_VQ_PLACED1;
        }
        if (paired) {
            taken->flags |= BLOCK_PAIRED;
        }
        if (live) {
            taken->flags |= BLOCK_LIVE;
        }
        fb_banks[bank].free_size -= taken->size;
    }
    return KMSTATUS_SUCCESS;
}

/* fill in shape for surface's VQ page, by surface's width and whether surface
 * has mipmaps, and return 1. for a width other than 8, 16, 32 or 64, it leaves
 * shape unset and returns 0. no caller reads the result */
static KMINT32 fb_vq_shape_for(struct fb_vq_shape *shape,
                               KMSURFACEDESC *surface)
{
    switch (surface->u0.USize) {
    case 8:
        if (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
            shape->kind = KIND_8_MIPMAPS;
            shape->codebook = 0x80;
            shape->index = 0x20;
            shape->size = 0xfa0;
        } else {
            shape->kind = KIND_8;
            shape->codebook = 0x80;
            shape->index = 0x20;
            shape->size = 0xf90;
        }
        break;
    case 16:
        if (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
            shape->kind = KIND_16_MIPMAPS;
            shape->codebook = 0x80;
            shape->index = 0x60;
            shape->size = 0xfe0;
        } else {
            shape->kind = KIND_16;
            shape->codebook = 0x80;
            shape->index = 0x40;
            shape->size = 0xfc0;
        }
        break;
    case 32:
        if (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
            shape->kind = KIND_32_MIPMAPS;
            shape->codebook = 0x200;
            shape->index = 0x160;
            shape->size = 0xf60;
        } else {
            shape->kind = KIND_32;
            shape->codebook = 0x100;
            shape->index = 0x100;
            shape->size = 0x1000;
        }
        break;
    case 64:
        if (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
            shape->kind = KIND_64_MIPMAPS;
            shape->codebook = 0x800;
            shape->index = 0x560;
            shape->size = 0xd60;
        } else {
            shape->kind = KIND_64;
            shape->codebook = 0x400;
            shape->index = 0x400;
            shape->size = 0x1000;
        }
        break;
    default:
        return 0;
        break;
    }
    shape->slots = PAGE_CODEBOOKS / shape->codebook;
    return 1;
}

/* a VQ page record from the pool, with PAGE_TAKEN its only flag, or null when
 * every record is taken. its slots hold what they held when it was dropped */
static struct fb_vq_page *fb_vq_take(void)
{
    int i;

    for (i = 0; i < VQ_PAGES; i++) {
        if ((fb_vq_pool[i].flags & PAGE_TAKEN) == 0) {
            fb_vq_pool[i].flags = PAGE_TAKEN;
            return &fb_vq_pool[i];
        }
    }
    return NULL;
}

static void fb_vq_drop(struct fb_vq_page *page)
{
    int i;

    for (i = 0; i < VQ_PAGES; i++) {
        if (&fb_vq_pool[i] == page) {
            fb_vq_pool[i].flags &= ~PAGE_TAKEN;
        }
    }
}

static void fb_vq_push(struct fb_vq_page **head, struct fb_vq_page *page)
{
    if (*head == NULL) {
        page->next = NULL;
        *head = page;
    } else {
        page->next = *head;
        *head = page;
    }
}

/* unlink page from the list at *head, which must hold it */
static void fb_vq_remove(struct fb_vq_page **head, struct fb_vq_page *page)
{
    struct fb_vq_page *cursor = *head;
    struct fb_vq_page *prev = NULL;

    while (cursor != NULL) {
        if (cursor->next == page) {
            prev = cursor;
            cursor = NULL;
        } else {
            cursor = cursor->next;
        }
    }
    if (*head == page) {
        *head = page->next;
    } else {
        prev->next = page->next;
    }
}

/* the smallest idle half of a VQ page pair in bank that holds size bytes, or
 * null. its twin's page must have page's kind. its only call is in
 * kmiFBreset's if (0) block, which never runs */
static struct fb_block *fb_find_idle_vq(short bank, KMINT32 size,
                                        struct fb_vq_page *page)
{
    struct fb_block *block;
    struct fb_block *best;
    struct fb_block *twin;
    KMINT32 smallest;
    KMINT32 twin_offset;
    short twin_bank;

    smallest = KM_TEXTURE_BANK_SIZE;
    best = NULL;
    block = fb_banks[bank].used;
    if (block != NULL) {
        do {
            if (!(block->flags & BLOCK_LIVE) && (block->flags & BLOCK_PAIRED) &&
                (block->flags & (BLOCK_VQ_PLACED0 | BLOCK_VQ_PLACED1)) &&
                block->size >= size && block->size < smallest) {
                if (bank == 0) {
                    twin_offset = block->offset + fb_bank0_size;
                } else {
                    twin_offset = block->offset - fb_bank0_size;
                }
                twin = fb_find_used(twin_offset, &twin_bank);
                if (twin != NULL) {
                    if ((twin->owner.page->flags & PAGE_KIND) ==
                        (page->flags & PAGE_KIND)) {
                        smallest = block->size;
                        best = block;
                    }
                }
            }
            block = block->next;
        } while (block != NULL);
    }
    return best;
}

/* the offset fb_find_pair returns for size bytes of a surface that isn't a
 * mipmap. its only call is in kmiFBreset's if (0) block, which never runs */
static KMINT32 fb_find_pair_space(KMINT32 size)
{
    struct fb_block *block;
    KMINT32 offset;
    KMINT32 last;
    KMINT32 rest;
    KMSTATUS status;

    rest = size % ALIGN;
    if (rest != 0) {
        size += ALIGN - rest;
    }
    block = fb_banks[0].free;
    if (block != NULL) {
        do {
            if (block->size >= size) {
                last = block->offset + block->size - size;
                for (offset = block->offset; offset <= last; offset += ALIGN) {
                    status = fb_check_free(1, fb_bank0_size + offset, size);
                    if (status == KMSTATUS_SUCCESS) {
                        return offset;
                    }
                }
            }
            block = block->next;
        } while (block != NULL);
    }
    return -1;
}

/* convert offset from the 64-bit view of video memory to the 32-bit view.
 * kmiFBalloc, kmiFBallocEx and kmiTAallocEx return offsets in the 32-bit view.
 * each 8 MB of the 32-bit view is two 4 MB halves, one after the other. the
 * matching 8 MB of the 64-bit view alternates the halves a long at a time */
static KMDWORD fb_to_32bit(KMDWORD offset)
{
    KMDWORD converted;

    converted = ((offset & ~7) >> 1) + (offset & 3);
    if (offset & SECOND_HALF) {
        converted += 0x400000;
    }
    if (offset >= 0x800000) {
        converted += 0x400000;
    }
    return converted;
}

/* convert offset from the 32-bit view of video memory to the 64-bit view, the
 * inverse of fb_to_32bit. half is SECOND_HALF for an offset in a second half,
 * and 0 in a first */
static KMDWORD fb_to_64bit(KMDWORD offset)
{
    KMDWORD converted;
    KMINT32 half;

    half = 0;
    if (offset < 0x800000) {
        if (offset >= 0x400000) {
            half = SECOND_HALF;
            offset -= 0x400000;
        }
        converted = ((offset & ~3) << 1) + (offset & 3) + half;
    } else {
        if (offset >= 0xc00000) {
            half = SECOND_HALF;
            offset -= 0x400000;
        }
        converted = ((offset & ~3) << 1) + (offset & 3) + half - 0x800000;
    }
    return converted;
}
