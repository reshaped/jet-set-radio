/* the loading screen centers loading_messages[n] by its width in pixels,
 * loading_width[n] */
#include "text/text.h"

short loading_width[LANGUAGE_COUNT] = {84, 132, 132, 132, 132, 132};

extern char loading_japanese[], loading_english[];
char *loading_messages[LANGUAGE_COUNT] = {
    loading_japanese, loading_english, loading_english,
    loading_english,  loading_english, loading_english,
};

char loading_japanese[15] = {
#include "content/loading_japanese.inc"
};
char loading_english[12] = {
#include "content/loading_english.inc"
};
