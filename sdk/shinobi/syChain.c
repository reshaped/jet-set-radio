/* interrupt chains: each event's handlers, called in ascending order of
 * priority */
#include <kamui.h>
#include <machine.h>
#include <sg_chain.h>
#include <sg_xpt.h>
#include <shinobi.h>

/* the handlers in sygChainIsrPool. syChainAddHandler hands out handlers 1 to
 * POOL_HANDLERS - 1, and returns 0 for a full pool */
#define POOL_HANDLERS 256
/* bit 31 of a handler's priority marks it in use */
#define HANDLER_USED 0x80000000
/* an event's key, its index in sygChainKeyTbl, is its code divided by 16.
 * EVENT gives a key's code back. KEYS keys cover every code below 0xc00, the
 * bus events' included */
#define KEY(event) ((event) >> 4)
#define EVENT(key) ((key) << 4)
#define KEYS 192

/* the CPU interrupt events through which the system bus's interrupts
 * arrive, at levels 6, 4 and 2 */
#define EVENT_IML6 0x320
#define EVENT_IML4 0x360
#define EVENT_IML2 0x3a0

/* the system bus's interrupt registers, through P2. each has a word for its
 * normal sources and one for its external sources. the INT_STATUS_ words hold
 * the sources pending, and the INT_LEVEL4_ words those enabled at level 4 */
#define INT_STATUS_NORMAL (*(Uint32 *)0xa05f6900)
#define INT_STATUS_EXTERNAL (*(Uint32 *)0xa05f6904)
#define INT_LEVEL4_NORMAL (*(Uint32 *)0xa05f6920)
#define INT_LEVEL4_EXTERNAL (*(Uint32 *)0xa05f6924)
/* KIND gives a bus event's kind, KIND_NORMAL or KIND_EXTERNAL, from bit 8 of
 * its code up. SOURCE gives the number of its source, from bits SOURCE_SHIFT
 * to 7. a normal source's bit in the registers is its number plus
 * NORMAL_FIRST. an external source's bit is its number. syChainClx1Handler
 * serves normal sources 0 to NORMAL_SOURCES - 1 and external sources 0 to
 * EXTERNAL_SOURCES - 1 */
#define KIND(event) ((event) >> 8)
#define KIND_NORMAL 0xa
#define KIND_EXTERNAL 0xb
#define SOURCE_SHIFT 5
#define SOURCE(event) ((Uint8)(event) >> SOURCE_SHIFT)
#define NORMAL_FIRST 12
#define NORMAL_SOURCES 7
#define EXTERNAL_SOURCES 4
/* the interrupt masks that the blank callbacks and syChainClx1Handler set
 * before they run their chains */
#define IMASK_BLANK 6
#define IMASK_BUS 4

/* the library exports these names, which no header declares. no code reads the
 * build stamp and version */
/* NOLINTBEGIN(misc-use-internal-linkage) */
const char *const sygChainBuild =
    "\nsyChain Ver 1.50 Build:May 31 1999 16:35:21\n";
const Uint8 sygChainVer[4] = {1, 5, 0, 0};
/* the pool of handlers, and each key's chain by its first handler, or null
 * for an empty chain */
SYS_CHAIN_ISR sygChainIsrPool[POOL_HANDLERS];
SYS_CHAIN_ISR *sygChainKeyTbl[KEYS];

void syChainMasterHandler(SY_CHAIN_EVENT event);
void syChainMasterHandlerPVR_V(void *arg);
void syChainMasterHandlerPVR_H(void *arg);
void syChainClx1Handler(SY_CHAIN_EVENT event);
/* NOLINTEND(misc-use-internal-linkage) */

void syChainInit(void)
{
    Uint16 mask = get_imask();
    Uint32 i;

    set_imask(IMASK_ALL);
    for (i = 0; i < POOL_HANDLERS; i++) {
        sygChainIsrPool[i].priority = 0;
    }
    for (i = 0; i < KEYS; i++) {
        sygChainKeyTbl[i] = NULL;
    }
    set_imask(mask);
}

SYCHAIN syChainAddHandler(SY_CHAIN_EVENT event, void (*usrIsr)(void *),
                          Uint32 priority, void *arg)
{
    Uint16 mask = get_imask();
    SYS_CHAIN_ISR *isr;
    SYS_CHAIN_ISR *before;
    Uint32 i;
    SYCHAIN chain;

    set_imask(IMASK_ALL);
    /* find isr, the first handler whose priority is at least priority, or
     * null past the last. before is the handler ahead of isr, or isr itself
     * when isr heads the chain. both are null only for an empty chain */
    isr = sygChainKeyTbl[KEY(event)];
    before = isr;
    while (isr != NULL && isr->priority < (priority | HANDLER_USED)) {
        before = isr;
        isr = isr->next;
    }
    for (i = 1; i < POOL_HANDLERS; i++) {
        if (!(sygChainIsrPool[i].priority & HANDLER_USED)) {
            break;
        }
    }
    if (i < POOL_HANDLERS) {
        if (isr == NULL && before == NULL) {
            if (event < SYD_CHAIN_EVENT_IML6_VBLANK) {
                USER_VECT(event) = (Uint32)syChainMasterHandler;
            } else if (event == SYD_CHAIN_EVENT_IML6_VBLANK) {
                kmSetVSyncCallback(syChainMasterHandlerPVR_V, NULL);
            } else if (event == SYD_CHAIN_EVENT_IML6_HBLANK) {
                kmSetHSyncCallback(syChainMasterHandlerPVR_H, NULL);
            } else {
                USER_VECT(EVENT_IML4) = (Uint32)syChainClx1Handler;
            }
            sygChainKeyTbl[KEY(event)] = &sygChainIsrPool[i];
            sygChainIsrPool[i].next = NULL;
            sygChainIsrPool[i].usrIsr = usrIsr;
            sygChainIsrPool[i].arg = arg;
            sygChainIsrPool[i].priority = priority | HANDLER_USED;
            if (KIND(event) == KIND_NORMAL) {
                INT_LEVEL4_NORMAL |= 1 << (SOURCE(event) + NORMAL_FIRST);
            } else if (KIND(event) == KIND_EXTERNAL) {
                INT_LEVEL4_EXTERNAL |= 1 << SOURCE(event);
            }
        } else if (isr == sygChainKeyTbl[KEY(event)]) {
            sygChainIsrPool[i].next = isr;
            sygChainKeyTbl[KEY(event)] = &sygChainIsrPool[i];
            sygChainIsrPool[i].usrIsr = usrIsr;
            sygChainIsrPool[i].arg = arg;
            sygChainIsrPool[i].priority = priority | HANDLER_USED;
        } else {
            before->next = &sygChainIsrPool[i];
            sygChainIsrPool[i].next = isr;
            sygChainIsrPool[i].usrIsr = usrIsr;
            sygChainIsrPool[i].arg = arg;
            sygChainIsrPool[i].priority = priority | HANDLER_USED;
        }
        chain = i;
    } else {
        chain = 0;
    }
    set_imask(mask);
    return chain;
}

/* run event's chain. syChainAddHandler makes this the handler of a CPU event
 * whose chain it starts */
void syChainMasterHandler(SY_CHAIN_EVENT event)
{
    SYS_CHAIN_ISR *isr = sygChainKeyTbl[KEY(event)];

    while (isr != NULL) {
        isr->usrIsr(isr->arg);
        isr = isr->next;
    }
}

/* Kamui's vertical sync callback: run the vertical blank's chain with the
 * interrupt mask at IMASK_BLANK */
void syChainMasterHandlerPVR_V(void *arg)
{
    SYS_CHAIN_ISR *isr;

    set_imask(IMASK_BLANK);
    isr = sygChainKeyTbl[KEY(SYD_CHAIN_EVENT_IML6_VBLANK)];
    while (isr != NULL) {
        isr->usrIsr(isr->arg);
        isr = isr->next;
    }
}

/* Kamui's horizontal sync callback: run the horizontal blank's chain with
 * the interrupt mask at IMASK_BLANK */
void syChainMasterHandlerPVR_H(void *arg)
{
    SYS_CHAIN_ISR *isr;

    set_imask(IMASK_BLANK);
    isr = sygChainKeyTbl[KEY(SYD_CHAIN_EVENT_IML6_HBLANK)];
    while (isr != NULL) {
        isr->usrIsr(isr->arg);
        isr = isr->next;
    }
}

/* the level 4 interrupt's handler, which ignores any other event. it serves
 * the external sources only when no normal source is pending and enabled at
 * level 4. it runs each pending, enabled source's chain with the interrupt
 * mask at IMASK_BUS */
void syChainClx1Handler(SY_CHAIN_EVENT event)
{
    Uint32 pending;
    int source;

    switch (KEY(event)) {
    case KEY(EVENT_IML6):
        break;
    case KEY(EVENT_IML4):
        set_imask(IMASK_BUS);
        pending = (INT_STATUS_NORMAL & INT_LEVEL4_NORMAL) >> NORMAL_FIRST;
        if (pending != 0) {
            for (source = 0; (1 << source) != (1 << NORMAL_SOURCES); source++) {
                if (pending & (1 << source)) {
                    syChainMasterHandler(SYD_CHAIN_EVENT_IML4_NRM +
                                         (source << SOURCE_SHIFT));
                }
            }
        } else {
            pending = INT_STATUS_EXTERNAL & INT_LEVEL4_EXTERNAL;
            for (source = 0; (1 << source) != (1 << EXTERNAL_SOURCES);
                 source++) {
                if (pending & (1 << source)) {
                    syChainMasterHandler(SYD_CHAIN_EVENT_IML4_EXT +
                                         (source << SOURCE_SHIFT));
                }
            }
        }
        break;
    case KEY(EVENT_IML2):
        break;
    }
}

void syChainDeleteHandler(SYCHAIN chain)
{
    Uint16 mask = get_imask();
    Uint32 i;

    set_imask(IMASK_ALL);
    for (i = 1; i < POOL_HANDLERS; i++) {
        if (sygChainIsrPool[i].next == &sygChainIsrPool[chain] &&
            (sygChainIsrPool[i].priority & HANDLER_USED)) {
            break;
        }
    }
    if (i != POOL_HANDLERS) {
        sygChainIsrPool[i].next = sygChainIsrPool[chain].next;
        sygChainIsrPool[chain].priority = 0;
    } else {
        /* @bug the search starts at key 1, so the handler that heads key 0's
         * chain is never removed */
        for (i = 1; i < KEYS; i++) {
            if (sygChainKeyTbl[i] == &sygChainIsrPool[chain]) {
                sygChainKeyTbl[i] = sygChainIsrPool[chain].next;
                sygChainIsrPool[chain].priority = 0;
                if (sygChainKeyTbl[i] == NULL) {
                    if (i == KEY(SYD_CHAIN_EVENT_IML6_VBLANK)) {
                        kmSetVSyncCallback(NULL, NULL);
                    } else if (i == KEY(SYD_CHAIN_EVENT_IML6_HBLANK)) {
                        kmSetHSyncCallback(NULL, NULL);
                    } else {
                        SY_CHAIN_EVENT event = EVENT(i);

                        if (KIND(event) == KIND_NORMAL) {
                            INT_LEVEL4_NORMAL &=
                                ~(1 << (SOURCE(event) + NORMAL_FIRST));
                        } else if (KIND(event) == KIND_EXTERNAL) {
                            INT_LEVEL4_EXTERNAL &= ~(1 << SOURCE(event));
                        }
                        /* @bug EVENT(i) is unsigned, so for a code below
                         * 0x200 USER_VECT's offset wraps. the store lands
                         * 0x20000000 bytes above the word syChainAddHandler
                         * set */
                        USER_VECT(EVENT(i)) = (Uint32)syIntBrkRteRte;
                    }
                }
                break;
            }
        }
        if (i == KEYS) {
        }
    }
    set_imask(mask);
}
