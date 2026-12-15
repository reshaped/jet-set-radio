#include <assert.h>
#include "sound/effect_banks.h"
#include "archives/requests.h"

void lookup_effect(SoundEffect *effect);

int main(void)
{
    static const int ports[] = {
        0, 0, 1, 2, 0, 0, 1, 2, 2, 3, 4, 2, 3, 4, 5, 1, 6, 2, PART_E_SND_SE};
    static PlaybackInfo *const tables[] = {effect_bank_0,
                                           effect_bank_1,
                                           effect_bank_2,
                                           effect_bank_3,
                                           effect_bank_4,
                                           effect_bank_5,
                                           effect_bank_6,
                                           effect_bank_7,
                                           effect_bank_8,
                                           effect_bank_9,
                                           effect_bank_10,
                                           0,
                                           0,
                                           0,
                                           0,
                                           effect_bank_15,
                                           effect_bank_16,
                                           effect_bank_17,
                                           effect_bank_18};
    static const int streams[] = {3, 4, 0, 1, 2};
    PlaybackInfo original;
    SoundEffect effect = {0};
    int bank, sound;

    for (bank = -1; bank <= BANK_STAGE_VOICE + 1; ++bank) {
        for (sound = 0; sound < 5; ++sound) {
            effect.bank = bank;
            effect.sound = sound;
            effect.port_bank = -1;
            effect.info = &original;
            lookup_effect(&effect);

            assert(effect.bank == bank);
            assert(effect.sound ==
                   (bank == BANK_STAGE_VOICE ? streams[sound] : sound));
            if (bank < 0 || bank > BANK_STAGE_VOICE) {
                assert(effect.port_bank == -1 && effect.info == &original);
            } else {
                assert(effect.port_bank == ports[bank]);
                if (tables[bank]) {
                    assert(effect.info == &tables[bank][sound]);
                } else {
                    assert(effect.info == &original);
                }
            }
        }
    }
    return 0;
}
