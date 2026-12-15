#ifndef JGR_SELECTOR_ASSETS_H
#define JGR_SELECTOR_ASSETS_H

#include "motion/motion.h"
#include "textures/texture.h"

/* the console's language, which init_selector sets. a code outside enum
 * Language becomes English */
extern int selector_language;
extern TextureList *test_textures, *menu_textures, *language_textures[];
extern char menu_sheet[], test_sheet[], english_french_sheet[],
    german_spanish_sheet[];

/* choice_models and choice_motions are indexed by selector_choice. the label
 * tables and language_textures are indexed by selector_language */
extern Model *choice_models[], *pal_label[], *ntsc_label[], *test_label[],
    *confirmation_label[];
extern KeyMotion *choice_motions[];
extern Model test_screen, menu_background, menu_title;

/* the French and Spanish test buttons, which setup_selector puts in
 * choice_models[TEST_60] and choice_motions[TEST_60] */
extern Model french_test_model, spanish_test_model;
extern KeyMotion french_test_motion, spanish_test_motion;

#endif
