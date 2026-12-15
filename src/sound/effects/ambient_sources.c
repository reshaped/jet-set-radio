#include "sound/ambient_source.h"

AmbientSource ambient_sources[AMBIENT_SOURCE_COUNT] = {
#include "content/ambient_sources.inc"
};
