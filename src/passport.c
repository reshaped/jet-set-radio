/* the request to leave the game for the disc's browser, which the SDK calls
 * Passport. the menu offers it where the console holds network settings, and
 * main serves it */
#include "game.h"

int passport_request;
int passport_status;

/* ntInfIsNetworkInfo's result when the settings are valid, as the SDK names
 * it */
#define NTD_OK 0
long ntInfIsNetworkInfo(void);

void init_passport(void)
{
    passport_status = ntInfIsNetworkInfo();
    passport_request = 0;
}

int passport_available(void)
{
    return passport_status == NTD_OK;
}

void request_passport(void)
{
    passport_request = 1;
}

int passport_requested(void)
{
    return passport_request;
}
