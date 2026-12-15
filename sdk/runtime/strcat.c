#include <string.h>

char *strcat(char *s1, const char *s2)
{
    char *to = s1;
    const char *from = s2;

    while (*to != 0) {
        to++;
    }
    while ((unsigned char)(*to++ = *from++) != 0) {
    }
    return s1;
}
