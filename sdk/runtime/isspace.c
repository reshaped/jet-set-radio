#include <ctype.h>

int isspace(int c)
{
    return _ctype[(unsigned char)c] & _WHITE;
}
