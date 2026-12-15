#pragma optimization_level 0

#include "system/jpeg_codec.h"

short jpeg_magnitude(short coefficient)
{
    int value = coefficient;
    if (!value) {
        return 0;
    }
    if (value >= -1 && value <= 1) {
        return 1;
    }
    if (value >= -3 && value <= 3) {
        return 2;
    }
    if (value >= -7 && value <= 7) {
        return 3;
    }
    if (value >= -15 && value <= 15) {
        return 4;
    }
    if (value >= -31 && value <= 31) {
        return 5;
    }
    if (value >= -63 && value <= 63) {
        return 6;
    }
    if (value >= -127 && value <= 127) {
        return 7;
    }
    if (value >= -255 && value <= 255) {
        return 8;
    }
    if (value >= -511 && value <= 511) {
        return 9;
    }
    if (value >= -1023 && value <= 1023) {
        return 10;
    }
    if (value >= -2047 && value <= 2047) {
        return 11;
    }
    if (value >= -4095 && value <= 4095) {
        return 12;
    }
    if (value >= -8191 && value <= 8191) {
        return 13;
    }
    if (value >= -16383 && value <= 16383) {
        return 14;
    }
    return 15;
}
