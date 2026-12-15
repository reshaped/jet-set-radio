/* the C runtime's character classes */
#ifndef CTYPE_H
#define CTYPE_H

/* the class bits of _ctype's entries, of which a character can have
 * several. _SPACE is the space alone. _WHITE is the space and the controls
 * 0x09 to 0x0d. _HEX is a hexadecimal digit */
#define _UPPER 0x01
#define _LOWER 0x02
#define _DIGIT 0x04
#define _SPACE 0x08
#define _PUNCT 0x10
#define _CNTRL 0x20
#define _WHITE 0x40
#define _HEX 0x80

/* the class bits of each of the 256 character codes. the codes from 0x80
 * up have none */
extern const unsigned char _ctype[];

#define isdigit(c) (_ctype[(c) & 0xff] & _DIGIT)
int toupper(int c);

#endif
