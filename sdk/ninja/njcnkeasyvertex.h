#ifndef NJCNKEASYVERTEX_H
#define NJCNKEASYVERTEX_H

#include <ninja.h>
#include <sg_xpt.h>

typedef struct {
    Float x, y, ooz, intensity;
} EasyVertex;

void njCnkEasyPlist(Sint16 *plist, Int vtype, Int clipnum, EasyVertex *vbuf);

#endif
