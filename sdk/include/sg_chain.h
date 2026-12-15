/* interrupt chains: an event's handlers, called in ascending order of
 * priority */
#ifndef SG_CHAIN_H
#define SG_CHAIN_H
#include <sg_xpt.h>

/* a chain's event. an event below SYD_CHAIN_EVENT_IML6_VBLANK is the code of
 * a CPU exception or interrupt. the two blanks reach their chains through
 * Kamui's sync callbacks. the events from SYD_CHAIN_EVENT_IML4_NRM up are the
 * system bus's interrupt sources, 0x20 apart. its normal sources come first,
 * and its external ones from SYD_CHAIN_EVENT_IML4_EXT */
#define SYD_CHAIN_EVENT_IML6_VBLANK 0x0900
#define SYD_CHAIN_EVENT_IML6_HBLANK 0x0920
#define SYD_CHAIN_EVENT_IML4_NRM 0x0a00
/* normal sources: the Maple DMA's end, and a vertical blank during a Maple
 * transfer. then the ends of the four G2 DMA channels, in SYE_G2_DMA_TYPE's
 * order */
#define SYD_CHAIN_EVENT_IML4_MPDMAE 0x0a00
#define SYD_CHAIN_EVENT_IML4_MPVOVR 0x0a20
#define SYD_CHAIN_EVENT_IML4_AICADM 0x0a60
#define SYD_CHAIN_EVENT_IML4_EX0DMA 0x0a80
#define SYD_CHAIN_EVENT_IML4_EX1DMA 0x0aa0
#define SYD_CHAIN_EVENT_IML4_DADMAE 0x0ac0
/* the GD-ROM DMA's end, a normal source too */
#define SYD_CHAIN_EVENT_IML4_CDDMAE 0x0a40
#define SYD_CHAIN_EVENT_IML4_EXT 0x0b00
typedef Sint16 SY_CHAIN_EVENT;

/* a handler on a chain. the chain calls usrIsr with arg, and goes on to
 * next. priority has bit 31 set while the handler is in use */
typedef struct SYS_CHAIN_ISR_ {
    void (*usrIsr)(void *);
    struct SYS_CHAIN_ISR_ *next;
    void *arg;
    Uint32 priority;
} SYS_CHAIN_ISR;
/* a handler's number, 1 or above, as syChainAddHandler returns it */
typedef Uint32 SYCHAIN;

/* free every handler and empty every chain. the events' vectors, callbacks
 * and masks stay as they are */
void syChainInit(void);
/* add usrIsr, to be called with arg, to event's chain, and return the
 * handler's number. the handler goes before the first one of its priority or
 * above. when all 255 handlers are in use, it adds nothing and returns 0.
 *
 * a chain's first handler sets its event up. a CPU event's USER_VECT word
 * gets syChainMasterHandler, which runs the chain. a blank gets a Kamui sync
 * callback that runs the chain. a bus event's source is enabled at level 4,
 * and syChainClx1Handler takes the CPU's level 4 interrupt. a blank's chain
 * runs with the interrupt mask at 6, and a bus event's with it at 4 */
SYCHAIN syChainAddHandler(SY_CHAIN_EVENT event, void (*usrIsr)(void *),
                          Uint32 priority, void *arg);
/* take the handler numbered chain off its chain, and free it. a handler that
 * heads the chain of an event below 0x10 stays as it is.
 *
 * a chain's last handler shuts its event down. a blank's Kamui callback is
 * cleared. a bus event's source is disabled at level 4, and the level 4
 * interrupt keeps syChainClx1Handler. any event but a blank gets
 * syIntBrkRteRte in its USER_VECT word. for an event below 0x200, that word
 * lies 0x20000000 bytes above the one syChainAddHandler set */
void syChainDeleteHandler(SYCHAIN chain);

#endif
