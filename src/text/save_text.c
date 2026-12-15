#include "text/text.h"

typedef struct {
#if defined(JGR_EU) || defined(JGR_JP)
    char question_jp[17], question_en[17], question_de[17];
    char question_fr[17], question_es[17];
    char yes_jp[9], yes_en[9], yes_de[9], yes_fr[9], yes_es[9];
    char no_jp[5], no_en[5], no_de[5], no_fr[5], no_es[5];
#else
    char question_jp[17];
    char question_en[17];
    char yes_jp[9];
    char yes_en[9];
    char no_jp[5];
    char no_en[5];
#endif
} SavePrompts;

extern SavePrompts save_prompts;

/* Italian has no prompts of its own. it takes the English question and yes
 * and the Spanish no, as PROMPT's italian argument names. the US release
 * holds only Japanese and English, and any other language takes English */
#if defined(JGR_EU) || defined(JGR_JP)
#define PROMPT(key, italian)                                                   \
    {save_prompts.key##_jp, save_prompts.key##_en, save_prompts.key##_de,      \
     save_prompts.key##_fr, save_prompts.key##_es, save_prompts.italian}
#else
#define PROMPT(key, italian)                                                   \
    {save_prompts.key##_jp, save_prompts.key##_en, save_prompts.key##_en,      \
     save_prompts.key##_en, save_prompts.key##_en, save_prompts.key##_en}
#endif

LocalizedText save_question = PROMPT(question, question_en);
LocalizedText save_yes = PROMPT(yes, yes_en);
LocalizedText save_no = PROMPT(no, no_es);

LocalizedText *save_text[3] = {&save_question, &save_yes, &save_no};

SavePrompts save_prompts = {
#include "content/save_prompts.inc"
};
