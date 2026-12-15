#ifndef JGR_SYSTEM_CONFIG_H
#define JGR_SYSTEM_CONFIG_H

/* the work area main and the selector pass syCfgInit to read the console's
 * language. syCfgInit needs SYD_BT_CFG_WORKSIZE bytes there until syCfgExit.
 * the game's save_buffer lies at the same address (config/1ST_READ.symbols) */
#define SYSTEM_CONFIG_WORK ((void *)0x8cfc0000)

int syCfgExit(void);
int syCfgGetLanguage(int *language);
int syCfgGetSoundMode(int *mode);
int syCfgInit(void *work);
int syCfgSetSoundMode(int mode);

#endif
