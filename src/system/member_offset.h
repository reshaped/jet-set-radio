#ifndef JGR_MEMBER_OFFSET_H
#define JGR_MEMBER_OFFSET_H

/* offsetof(type, field). CodeWarrior's arm spells it out, as an unsigned */
#ifdef __MWERKS__
#define MEMBER_OFFSET(type, field) ((unsigned)&((type *)0)->field)
#else
#include <stddef.h>
#define MEMBER_OFFSET(type, field) offsetof(type, field)
#endif

#endif
