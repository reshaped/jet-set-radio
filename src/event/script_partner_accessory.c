#include "event/script_partner.h"

void change_partner_accessory(int index)
{
    ScriptPartner *partner = script_partner;
    if (partner) {
        partner->accessory = index;
        set_partner_accessory(partner, partner->accessory);
        if (index == 1) {
            partner->extra_frame = 130.0F;
        } else {
            partner->extra_frame = 0.0F;
        }
    }
}

void clear_script_partner(void)
{
#if defined(JGR_EU) || defined(JGR_JP)
    if (script_partner) {
        delete_task(&script_partner->task);
    }
#else
    delete_task(&script_partner->task);
#endif
}
