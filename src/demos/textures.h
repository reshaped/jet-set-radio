#ifndef JGR_DEMO_TEXTURES_H
#define JGR_DEMO_TEXTURES_H

#include "textures/texture.h"
#include "task/demo.h"

/* each demo's texture table, by demo ID: DEMO01.AFS's is entry 0. a
 * binding whose list is null ends a table */
extern TextureBinding *demo_textures[DEMO_COUNT];

#endif
