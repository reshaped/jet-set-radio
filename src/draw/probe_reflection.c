#include "player/player_reflection.h"
#include "collision/query.h"

#define REFLECTION_MASK 8
/* how far below the skater's previous probe position the probe ends */
#define PROBE_LENGTH 100.0F

#ifdef __MWERKS__
#pragma inline_depth(8)

/* end.y's offset from R15. end is probe_reflection's only local, and lies at
 * the stack pointer until the call pushes its arguments */
#define END_Y_OFFSET 4

/* the image's instructions for three parts of the function. the endpoint is
 * copied a word at a time. y is read and written through R1, and the mask is
 * loaded through R2 */
static inline void copy_endpoint(register Vec3 *out, register Vec3 *in)
{
    /* clang-format off */
    asm {
        MOV.L @in, R6
        MOV.L @(4,in), R3
        MOV.L R6, @out
        MOV.L R3, @(4,out)
        MOV.L @(8,in), R3
        MOV.L R3, @(8,out)
    }
    /* clang-format on */
}

static inline float read_height(void)
{
    register float value;
    /* clang-format off */
    asm {
        MOV END_Y_OFFSET, R1
        ADD R15, R1
        FMOV.S @R1, value
    }
    /* clang-format on */
    return value;
}

static inline void write_height(register float value)
{
    /* clang-format off */
    asm {
        MOV END_Y_OFFSET, R1
        ADD R15, R1
        FMOV.S value, @R1
    }
    /* clang-format on */
}

static inline int reflection_mask(void)
{
    register int mask;
    /* clang-format off */
    asm {
        MOV REFLECTION_MASK, R2
        MOV R2, mask
    }
    /* clang-format on */
    return mask;
}

#define END_Y(v) read_height()
#define SET_END_Y(v, y) write_height(y)
#else
#define copy_endpoint(out, in) (*(out) = *(in))
#define END_Y(v) ((v).y)
#define SET_END_Y(v, value) ((v).y = (value))
#define reflection_mask() REFLECTION_MASK
#endif

void probe_reflection(Reflection *effect, Player *player)
{
    Vec3 end;
    copy_endpoint(&end, &player->previous_probe_position);
    SET_END_Y(end, END_Y(end) - PROBE_LENGTH);
    register_segment(effect->probe, &player->previous_probe_position, &end,
                     &effect->hits, effect->task.id, reflection_mask());
}
