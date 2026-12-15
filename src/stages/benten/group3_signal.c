#include "stages/benten/script_prop.h"

void enable_stage3_script_prop(void)
{
#ifdef __MWERKS__
    /* the asm reads stage3_script_prop through R2, as the original does */
    register Stage3ScriptProp **slot = &stage3_script_prop;
    register Stage3ScriptProp *prop;
    /* clang-format off */
    asm {
        MOV slot, R2
        MOV.L @R2, prop
    }
/* clang-format on */
#else
    Stage3ScriptProp *prop = stage3_script_prop;
#endif
    if (prop)
    {
        prop->flags |= SCRIPT_PROP_ENABLED;
    }
}
