/* kmiIntStatisticData's declaration. SHC lays bss out in the order names are
 * first declared, and interupt_kamui_lib.c defines slot_busy first. a
 * declaration in kamui.h, which that file includes, would put
 * kmiIntStatisticData ahead of slot_busy */
#ifndef KMISTAT_H
#define KMISTAT_H

#include <kamui.h>

#ifdef NONMATCHING
extern volatile struct kmi_interrupt_statistics kmiIntStatisticData;
#else
extern struct kmi_interrupt_statistics kmiIntStatisticData;
#endif

#endif
