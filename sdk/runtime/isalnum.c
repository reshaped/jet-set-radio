#include <ctype.h>

int isalnum(int c)
{
    return _ctype[(unsigned char)c] & (_UPPER | _LOWER | _DIGIT);
}
