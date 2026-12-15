#ifndef JGR_CPP_UNWIND_H
#define JGR_CPP_UNWIND_H

/* CodeWarrior's compressed exception tables. a table opens with its frame,
 * then its ranges up to a 0 byte, then their actions. a range's last number is
 * the table offset of its first action. an action opens with its kind, which
 * has LAST set on the last action of a range's chain */
enum {
    FRAME_POINTER = 0x20,
    DESTROY_LOCAL = 2,
    CATCH = 12,
    ACTIVE_CATCH = 13,
    TERMINATE = 14,
    SPECIFICATION = 15,
    LAST = 0x80
};

/* a table's numbers. SMALL(n) is one byte, n * 2, for n below 128. LARGE(n)
 * is two bytes, for n below 16384, with bit 0 of the first set. that bit tells
 * the two apart */
#define SMALL(n) ((n) << 1)
#define LARGE(n) ((((n) >> 8) << 2) | 1), ((n) & 255)
#define FRAME(gprs, bytes) (FRAME_POINTER | (gprs)), SMALL(bytes)
#define RANGE(delta, length, actions)                                          \
    SMALL(delta), SMALL(length), SMALL(actions)
#define ACTIVE(info) ACTIVE_CATCH, SMALL(info)
#define END_CATCH(info) (LAST | ACTIVE_CATCH), SMALL(info)
/* the last action of a chain: an empty exception specification, throw() */
#define NO_THROW(pc, info)                                                     \
    (LAST | SPECIFICATION), SMALL(0), SMALL(pc), SMALL(info)

/* the table of a function declared throw() with nothing to destroy. its first
 * range's action is the specification, and its second's an active catch */
#define CLEANUP(regs, frame, start)                                            \
    FRAME(regs, frame), RANGE(start, 0, 9), RANGE(10, 0, 13), 0,               \
        NO_THROW((start) + 4, 0), END_CATCH(0)

#define NESTED_CLEANUP(regs, frame, start)                                     \
    FRAME(regs, frame), RANGE(start, 0, 12), RANGE(10, 0, 20),                 \
        RANGE(16, 0, 26), 0, SPECIFICATION, SMALL(0), SMALL((start) + 4),      \
        SMALL(0), NO_THROW((start) + 18, 24), ACTIVE(0),                       \
        NO_THROW((start) + 18, 24), END_CATCH(24)

#endif
