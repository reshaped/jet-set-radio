/* the console's settings. the sound mode and the language come from flash
 * memory through syBtCfgSet. the country, the default language, the
 * broadcast standard and the individual ID come from kbCfgGetId's record */
#include <sg_xpt.h>
#include <shinobi.h>
#include <string.h>

/* bytes 21 and 22 of kbCfgGetId's record, the language and the sound mode.
 * syBtCfgSet saves them under SYD_BT_CFGWRT_LG and SYD_BT_CFGWRT_SM. these
 * addresses put the record at 0x8c000068, which the library never names */
#define CFG_LANGUAGE (*(volatile char *)0x8c00007d)
#define CFG_SOUND_MODE (*(volatile char *)0x8c00007e)
/* CFG_LANGUAGE's value while the console has no language set */
#define CFG_LANGUAGE_UNSET (-1)
/* the value of the record's default language byte that stands for none.
 * syCfgGetLanguage answers SYD_CFG_ENGLISH for it */
#define DEFAULT_LANGUAGE_NONE (-1)

/* bytes of kbCfgGetId's record. the individual ID's check bytes come first,
 * then the ID. the country, the default language and the broadcast standard
 * are each an ASCII digit */
#define ID_CHECK_COMPLEMENT 0
#define ID_CHECK_SUM 1
#define ID_INDIVIDUAL 2
#define ID_COUNTRY 10
#define ID_LANGUAGE 11
#define ID_BROADCAST 12

/* the library exports these names, which no header declares */
/* NOLINTBEGIN(misc-use-internal-linkage) */
/* the work area syCfgInit took, or null before syCfgInit and after
 * syCfgExit */
void *sygCfgBufAddr = NULL;

char *sygCfgBuild = "\nsyCfg Ver 1.15 Build:Apr 26 1999 14:38:59\n";
/* run kbCfgIni(0) and return kbCfgGetId's record, or null where kbCfgIni
 * fails */
Sint8 *syCfgGetIDAddress(void);
/* check the individual ID in record against its two check bytes.
 * ID_CHECK_SUM must be the low byte of the sum of the ID's bytes, and
 * ID_CHECK_COMPLEMENT that byte's complement. return TRUE where both hold,
 * and FALSE otherwise */
Bool syCfgIIDCheckSum(const Sint8 *record);
/* NOLINTEND(misc-use-internal-linkage) */

Sint32 syCfgInit(void *work)
{
    if (work == NULL) {
        return SYD_CFG_NG;
    }
    sygCfgBufAddr = work;
    return SYD_CFG_OK;
}

Sint32 syCfgExit(void)
{
    sygCfgBufAddr = NULL;
    return SYD_CFG_OK;
}

Sint32 syCfgSetSoundMode(Sint32 mode)
{
    Sint32 result;

    if (sygCfgBufAddr == NULL) {
        return SYD_CFG_NG;
    }
    if (mode != SYD_CFG_STEREO && mode != SYD_CFG_MONO) {
        return SYD_CFG_NG;
    }
    CFG_SOUND_MODE = mode;
    result = syBtCfgSet(SYD_BT_CFGWRT_SM, sygCfgBufAddr);
    if (result == SYD_BT_CFG_ERR) {
        return SYD_CFG_NG;
    }
    return SYD_CFG_OK;
}

Sint32 syCfgGetSoundMode(Sint32 *mode)
{
    Sint32 result;
    char setting;

    if (mode == NULL) {
        return SYD_CFG_NG;
    }
    *mode = SYD_CFG_STEREO;
    if (sygCfgBufAddr == NULL) {
        return SYD_CFG_NG;
    }
    result = syBtCfgSet(SYD_BT_CFGINI, sygCfgBufAddr);
    if (result == SYD_BT_CFG_ERR) {
        return SYD_CFG_NG;
    }
    setting = CFG_SOUND_MODE;
    if (setting == SYD_CFG_STEREO) {
        *mode = SYD_CFG_STEREO;
    } else if (setting == SYD_CFG_MONO) {
        *mode = SYD_CFG_MONO;
    } else {
        return SYD_CFG_NG;
    }
    return SYD_CFG_OK;
}

Sint32 syCfgGetCountryCode(Sint32 *country)
{
    Sint8 *record;

    if (country == NULL) {
        return SYD_CFG_NG;
    }
    *country = SYD_CFG_JAPAN;
    record = syCfgGetIDAddress();
    if (record == NULL) {
        return SYD_CFG_NG;
    }
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    *country = record[ID_COUNTRY];
    return SYD_CFG_OK;
}

/* the SYD_CFG_ language of a default language digit: the digit's value */
static Sint32 language_of_digit(Sint32 digit)
{
    return digit - SYD_CFG_D_JAPANESE;
}

Sint32 syCfgGetLanguage(Sint32 *language)
{
    Sint32 result;
    char setting;
    Sint32 digit;

    if (language == NULL) {
        return SYD_CFG_NG;
    }
    *language = SYD_CFG_JAPANESE;
    if (sygCfgBufAddr == NULL) {
        return SYD_CFG_NG;
    }
    result = syBtCfgSet(SYD_BT_CFGINI, sygCfgBufAddr);
    if (result == SYD_BT_CFG_ERR) {
        return SYD_CFG_NG;
    }
    setting = CFG_LANGUAGE;
    if (setting == CFG_LANGUAGE_UNSET) {
        /* @bug syCfgGetDefaultLanguage's failure goes unchecked. it leaves
         * digit at SYD_CFG_JAPANESE, 0, which is no digit. language_of_digit
         * turns that into -48 */
        syCfgGetDefaultLanguage(&digit);
        if (digit == DEFAULT_LANGUAGE_NONE) {
            *language = SYD_CFG_ENGLISH;
        } else {
            *language = language_of_digit(digit);
        }
    } else {
        /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
        *language = setting;
    }
    return SYD_CFG_OK;
}

Sint32 syCfgGetDefaultLanguage(Sint32 *language)
{
    Sint8 *record;

    if (language == NULL) {
        return SYD_CFG_NG;
    }
    *language = SYD_CFG_JAPANESE;
    record = syCfgGetIDAddress();
    if (record == NULL) {
        return SYD_CFG_NG;
    }
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    *language = record[ID_LANGUAGE];
    return SYD_CFG_OK;
}

Sint32 syCfgGetBroadcastType(Sint32 *broadcast)
{
    Sint8 *record;

    if (broadcast == NULL) {
        return SYD_CFG_NG;
    }
    *broadcast = SYD_CFG_NTSC;
    record = syCfgGetIDAddress();
    if (record == NULL) {
        return SYD_CFG_NG;
    }
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    *broadcast = record[ID_BROADCAST];
    return SYD_CFG_OK;
}

Sint32 syCfgGetIndividualID(Sint8 *id)
{
    Sint8 *record;
    Sint8 *src;
    Sint32 result;

    if (id == NULL) {
        return SYD_CFG_IID_NG;
    }
    kbCfgIni(0);
    src = (Sint8 *)kbCfgGetId();
    record = src;
    src += ID_INDIVIDUAL;
    memcpy(id, src, SYD_CFG_IID_SIZE);
    if (syCfgIIDCheckSum(record)) {
        result = SYD_CFG_IID_OK;
    } else {
        result = SYD_CFG_IID_CHKERR;
    }
    return result;
}

Sint8 *syCfgGetIDAddress(void)
{
    Sint32 result;

    result = kbCfgIni(0);
    if (result != 0) {
        return NULL;
    }
    return (Sint8 *)kbCfgGetId();
}

Bool syCfgIIDCheckSum(const Sint8 *record)
{
    Uint8 check_complement;
    Uint8 check_sum;
    Uint8 sum;
    Sint32 total;
    Sint32 i;

    check_complement = record[ID_CHECK_COMPLEMENT];
    check_sum = record[ID_CHECK_SUM];
    total = 0;
    for (i = 0; i < SYD_CFG_IID_SIZE; i++) {
        total = total + (Uint8) * (record + i + ID_INDIVIDUAL);
    }
    total &= 0xff;
    sum = total;
    if (sum == check_sum && (~sum & 0xff) == check_complement) {
        return TRUE;
    }
    return FALSE;
}
