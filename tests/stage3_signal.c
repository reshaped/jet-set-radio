#include <assert.h>
#include "stages/benten/script_prop.h"

Stage3ScriptProp *stage3_script_prop;

int main(void)
{
    Stage3ScriptProp prop = {0};
    enable_stage3_script_prop();
    assert(!stage3_script_prop);
    stage3_script_prop = &prop;
    /* enable_stage3_script_prop sets bit 0, SCRIPT_PROP_ENABLED, and keeps the
     * others */
    prop.flags = 0x80000004;
    enable_stage3_script_prop();
    assert(prop.flags == 0x80000005);
    enable_stage3_script_prop();
    assert(prop.flags == 0x80000005);
    return 0;
}
