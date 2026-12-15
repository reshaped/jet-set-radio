/* Kamui's strip, vertex and clipping commands, sent through the store
 * queues */
#include <kamui.h>
#include <machine.h>

/* the store queue address control registers, QACR0 for queue 0 and QACR1 for
 * queue 1. bits 2 to 4 of each hold bits 26 to 28 of the address its queue
 * writes to. an address shifted right by QACR_SHIFT puts them there */
#define QACR0 (*(volatile KMDWORD *)0xff000038)
#define QACR1 (*(volatile KMDWORD *)0xff00003c)
#define QACR_SHIFT 24
/* a write to SQ_BASE | (address & SQ_OFFSET) goes into a store queue. a
 * prefetch of that address then writes the queue's 32 bytes to address. the
 * queue's QACR register supplies bits 26 to 28 of address, which SQ_OFFSET
 * drops */
#define SQ_BASE 0xe0000000
#define SQ_OFFSET 0x03ffffff
/* the words a store queue holds, 32 bytes */
#define SQ_WORDS 8

/* the ListType bit of the two modifier volume lists, KM_OPAQUE_MODIFIER and
 * KM_TRANS_MODIFIER */
#define LIST_MODIFIER 1

/* blank_header's TSP word: no fog, a D adjust of KM_MIPMAP_D_ADJUST_1_00, and
 * KM_MODULATE texture shading */
#define BLANK_TSP                                                              \
    (((KMDWORD)KM_NOFOG << TSP_FOG_SHIFT) |                                    \
     ((KMDWORD)KM_MIPMAP_D_ADJUST_1_00 << TSP_MIPMAP_D_SHIFT) |                \
     ((KMDWORD)KM_MODULATE << TSP_SHADING_SHIFT))

/* send size bytes from source to list's write pointer through the store
 * queues. the pointer then moves past them. size must be 32 or 64: one queue's
 * bytes or both queues'. the write pointer must be 32-byte aligned, as each
 * list's start is. SEND64 is SEND of 64 bytes */
#define SEND(desc, list, source, size)                                         \
    do {                                                                       \
        KMDWORD *sq = (desc)->pCurrentPtr[list];                               \
        PKMDWORD from = (PKMDWORD)(source);                                    \
        QACR0 = (KMDWORD)sq >> QACR_SHIFT;                                     \
        QACR1 = (KMDWORD)sq >> QACR_SHIFT;                                     \
        sq = (KMDWORD *)(((KMDWORD)sq & SQ_OFFSET) | SQ_BASE);                 \
        kmiMemCopy8(sq, from, size);                                           \
        prefetch(sq);                                                          \
        if ((size) == 64) {                                                    \
            prefetch(sq + SQ_WORDS);                                           \
        }                                                                      \
        (desc)->pCurrentPtr[list] += (size) >> 2;                              \
    } while (0)
#define SEND64(desc, list, source)                                             \
    do {                                                                       \
        KMDWORD *sq = (desc)->pCurrentPtr[list];                               \
        PKMDWORD from = (PKMDWORD)(source);                                    \
        QACR0 = (KMDWORD)sq >> QACR_SHIFT;                                     \
        QACR1 = (KMDWORD)sq >> QACR_SHIFT;                                     \
        sq = (KMDWORD *)(((KMDWORD)sq & SQ_OFFSET) | SQ_BASE);                 \
        kmiMemCopy8(sq, from, 64);                                             \
        prefetch(sq);                                                          \
        prefetch(sq + SQ_WORDS);                                               \
        (desc)->pCurrentPtr[list] += 64 >> 2;                                  \
    } while (0)

/* the header kmSetUserClipping sends ahead of two blank_sprite copies.
 * kmSetUserClipping sets its control word for the list */
static KMDWORD blank_header[8] = {
    0xffffffff, ISP_OFFSET, BLANK_TSP, 0, 0, 0, 0xffffffff, 0xffffffff,
};
/* the sprite's z, 0.1. the two spellings below round to the same float,
 * 0x3dcccccd. the port's spelling has braces, since z sits in a union in
 * KMVERTEX16 */
#ifdef NONMATCHING
#define BLANK_SPRITE_Z {0.1F}
#else
#define BLANK_SPRITE_Z 0.100000002F
#endif
/* NOLINTBEGIN(clang-diagnostic-missing-braces) */
/* a sprite wholly above and left of the screen. its x runs from -1.5 to -0.5,
 * and its y from -1 to -0.5 */
static KMVERTEX16 blank_sprite = {
    KM_VERTEXPARAM_ENDOFSTRIP,
    -1.5F,
    -1.0F,
    BLANK_SPRITE_Z,
    -0.5F,
    -1.0F,
    BLANK_SPRITE_Z,
    -0.5F,
    -0.5F,
    BLANK_SPRITE_Z,
    -1.5F,
    -0.5F,
    0xffffffff,
    0xffffffff,
    0xffffffff,
    0xffffffff,
};
/* NOLINTEND(clang-diagnostic-missing-braces) */
#undef BLANK_SPRITE_Z

KMSTATUS kmStartVertexStrip(PKMVERTEXBUFFDESC pBufferDesc)
{
    KMDWORD list = pBufferDesc->pCurrentListState->ListType;
    KMDWORD size = pBufferDesc->pCurrentListState->GlobalParamSize;

    SEND(pBufferDesc, list, pBufferDesc->pGlobalParam, size);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetVertex(PKMVERTEXBUFFDESC pBufferDesc, void *pVertex,
                     KMVERTEXTYPE VertexType, KMINT32 StructSize)
{
    KMDWORD list;

    kmiCurrentListState.Reserved0 = VertexType;
    list = pBufferDesc->pCurrentListState->ListType;
    SEND(pBufferDesc, list, pVertex, StructSize);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetUserClipping(PKMVERTEXBUFFDESC pBufferDesc, KMINT32 ListType,
                           KMINT32 Xmin, KMINT32 Ymin, KMINT32 Xmax,
                           KMINT32 Ymax)
{
    /* the user clip: its control word, three more words, then its bounds in
     * tiles */
    KMDWORD clip[8];
    int i;

    if (kmGetCurrentVertexOffset(ListType) != LIST_HEADER_WORDS) {
        KMDWORD global = pBufferDesc->pGlobalParam[0];
        KMDWORD *header = blank_header;
        KMDWORD control = PCW_GROUP | PCW_CLIP;

        control &= global;
        if (ListType & LIST_MODIFIER) {
            header[0] =
                control | (PCW_POLYGON | PCW_MODIFIER_LIST | PCW_VOLUMES);
        } else {
            header[0] = control | PCW_SPRITE;
        }
        SEND(pBufferDesc, ListType, blank_header, sizeof(blank_header));
        for (i = 0; i < 2; i++) {
            SEND64(pBufferDesc, ListType, &blank_sprite);
        }
    }
    clip[0] = PCW_USER_CLIP;
    clip[4] = Xmin;
    clip[5] = Ymin;
    clip[6] = Xmax;
    clip[7] = Ymax;
    /* @bug clip[1] to clip[3] go out unset */
    SEND(pBufferDesc, ListType, clip, sizeof(clip));
    return KMSTATUS_SUCCESS;
}
