#include "text/text.h"

int plain_full_width(const char *text)
{
    return full_text_width(text, 1);
}
