#include "stages/kogane/once.h"
#include "stages/shibuya/hit_prop.h"
#include "collision/contact.h"

#define MIRROR
#define UPDATE update_mirror_prop
#define PREPARE prepare_mirror_prop
#include "stages/once_update.inc"
