/* ntInf 2.00 reads the network settings from flash bank FLASH_BANK. they
 * hold two ISP profiles, in PACKETS packets from FIRST_PACKET */
#include <sg_fm.h>
#include <stdlib.h>
#include <string.h>

enum {
    FLASH_BANK = 2,
    FIRST_PACKET = 192,
    PACKETS = 12,
    WORK_SIZE = 16384,
    BORROW_WORK = 1,
    BORROW_RECORDS = 2,
    ISP_USE2 = 1,
    NTD_OK = 0,
    NTD_ERR_NOTINIT = -1,
    NTD_ERR_INVALIDPARAM = -2,
    NTD_ERR_NOINFO = -3
};
/* a profile's signature: the bytes "SEGA" */
#define NETWORK_MAGIC 0x41474553U

struct in_addr {
    Uint32 s_addr;
};

typedef struct {
    Uint32 magic;
    char loginId[28], loginPasswd[16];
    char accessPointNumber[3][40];
    struct in_addr dnsServerAddress1, dnsServerAddress2;
    char mailAddress[48], mailServer[32], popServer[32];
    char popId[16], popPasswd[16], proxyServer[32];
    Uint16 proxyPortNum, reserved;
} NetworkAccessInfo;

/* the settings, which fill the data of PACKETS packets. a getter asked for
 * isp 0 reads isp_info2 while flag's ISP_USE2 bit is set, else isp_info1 */
typedef struct {
    Uint32 flag;
    NetworkAccessInfo isp_info1, isp_info2;
    Uint32 reserved;
} NetworkInfo;

/* SHC places these two on 8-byte boundaries, where the original has them */
#pragma aligndata8(ntgInfBuild)
#pragma aligndata8(ntgInfFmWork)
const char *const ntgInfBuild = "\nntInf Ver 2.00 Build:Mar 31 1999 14:13:50\n";
void *ntgInfFmWork = NULL;
NetworkInfo *ntgInfNetworkInfo = NULL;
Uint32 ntgInfFlag = 0;

Sint32 wait_done(void)
{
    Sint32 status;
    do {
        status = fmMngExecServer();
    } while (status != FMD_STAT_COMPLETE && status != FMD_STAT_ERR);
    return status;
}

Sint32 load_net_info(NetworkInfo *info)
{
    Sint32 i, status;
    char *buffer = (char *)info;
    for (i = FIRST_PACKET; i <= FIRST_PACKET + PACKETS - 1; ++i) {
        status = fmMngRead(i, buffer + (i - FIRST_PACKET) * FMD_PKT_NRM_DSIZE);
        if (status != FMD_OK) {
            return status;
        }
        status = wait_done();
        if (status != FMD_STAT_COMPLETE) {
            return status;
        }
    }
    return NTD_OK;
}

/* write each packet of info that differs from flash. it returns the last
 * write's FMD_STAT_COMPLETE, or the first failure: fmMngWrite's error or
 * FMD_STAT_ERR. it returns NTD_ERR_INVALIDPARAM when it can't allocate the
 * copy it compares with. nothing calls it */
/* @bug a failed write returns without freeing that copy. with no packet
 * differing, the status it returns is never set */
Sint32 save_net_info(NetworkInfo *info)
{
    Sint32 i, status;
    NetworkInfo *old = malloc(sizeof(NetworkInfo));
    if (old) {
        load_net_info(old);
        for (i = 0; i < PACKETS; ++i) {
            if (memcmp((char *)old + i * FMD_PKT_NRM_DSIZE,
                       (char *)info + i * FMD_PKT_NRM_DSIZE,
                       FMD_PKT_NRM_DSIZE)) {
                status = fmMngWrite(FIRST_PACKET + i,
                                    (char *)info + i * FMD_PKT_NRM_DSIZE);
                if (status == FMD_OK) {
                    status = wait_done();
                    if (status != FMD_STAT_COMPLETE) {
                        return status;
                    }
                } else {
                    return status;
                }
            }
        }
        free(old);
        return status;
    }
    return NTD_ERR_INVALIDPARAM;
}

/* NTD_OK when profile isp holds its signature, else NTD_ERR_NOINFO. isp 0
 * checks profile 1. an isp outside 0 to 2 returns NTD_ERR_INVALIDPARAM.
 * with ntgInfNetworkInfo null, any isp returns NTD_ERR_NOTINIT */
/* @bug the getters read isp 0 as the profile ISP_USE2 selects. with that
 * bit set, a getter asked for isp 0 returns NTD_OK and copies profile 2,
 * whether or not profile 2 holds its signature */
Sint32 check_valid(Sint32 isp)
{
    if (ntgInfNetworkInfo) {
        if (isp == 0 || isp == 1) {
            if (ntgInfNetworkInfo->isp_info1.magic == NETWORK_MAGIC) {
                return NTD_OK;
            } else {
                return NTD_ERR_NOINFO;
            }
        } else if (isp == 2) {
            if (ntgInfNetworkInfo->isp_info2.magic == NETWORK_MAGIC) {
                return NTD_OK;
            } else {
                return NTD_ERR_NOINFO;
            }
        } else {
            return NTD_ERR_INVALIDPARAM;
        }
    }
    return NTD_ERR_NOTINIT;
}

Sint32 init_fm(void *work)
{
    Sint32 result;
    result = fmMngInit(FLASH_BANK, work);
    if (result == FMD_ERR_FMTERR) {
        result = fmMngFormat(FMD_TYPE_NORMAL);
    }
    return result;
}

/* load the network settings from flash into info, with work as the flash
 * manager's workspace of WORK_SIZE bytes. for a null info or work it
 * allocates one, which ntInfExit frees. a buffer the caller passes stays the
 * caller's. it formats a bank whose header has the wrong ID, bank or type,
 * which erases the bank.
 *
 * it returns NTD_OK, NTD_ERR_NOTINIT when the flash fails, and
 * NTD_ERR_INVALIDPARAM when an allocation fails. once ntgInfNetworkInfo is
 * set, a later call does nothing and returns NTD_OK. a call whose load
 * fails sets it too */
/* @bug a call that fails after it takes work, but before it sets
 * ntgInfNetworkInfo, keeps ntgInfFmWork. a second call with no ntInfExit
 * between takes new work over it. work the first call allocated is then
 * lost. work it borrowed leaves BORROW_WORK set, so ntInfExit won't free
 * work the second call allocates */
Sint32 ntInfInit(void *info, void *work)
{
    Sint32 result;
    if (!ntgInfNetworkInfo) {
        if (!work) {
            ntgInfFmWork = malloc(WORK_SIZE);
            if (!ntgInfFmWork) {
                return NTD_ERR_INVALIDPARAM;
            }
        } else {
            ntgInfFmWork = work;
            ntgInfFlag |= BORROW_WORK;
        }
        if (init_fm(ntgInfFmWork)) {
            return NTD_ERR_NOTINIT;
        }
        if (!info) {
            ntgInfNetworkInfo = malloc(sizeof(NetworkInfo));
            if (!ntgInfNetworkInfo) {
                return NTD_ERR_INVALIDPARAM;
            }
        } else {
            ntgInfNetworkInfo = info;
            ntgInfFlag |= BORROW_RECORDS;
        }
        memset(ntgInfNetworkInfo, 0, sizeof(NetworkInfo));
        result = load_net_info(ntgInfNetworkInfo);
        if (result) {
            return NTD_ERR_NOTINIT;
        }
    }
    return NTD_OK;
}

Sint32 ntInfExit(void)
{
    if (ntgInfFmWork) {
        fmMngFinish();
        if (!(ntgInfFlag & BORROW_WORK)) {
            free(ntgInfFmWork);
        }
        ntgInfFmWork = NULL;
    }
    if (ntgInfNetworkInfo) {
        if (!(ntgInfFlag & BORROW_RECORDS)) {
            free(ntgInfNetworkInfo);
        }
        ntgInfNetworkInfo = NULL;
    }
    ntgInfFlag = 0;
    return NTD_OK;
}

/* check_valid(0)'s result, between an ntInfInit and an ntInfExit of its
 * own. it leaves the settings unloaded, even ones an earlier ntInfInit
 * loaded */
Sint32 ntInfIsNetworkInfo(void)
{
    Sint32 result;
    ntInfInit(NULL, NULL);
    result = check_valid(0);
    ntInfExit();
    return result;
}

Sint32 ntInfGetNetworkInfo(NetworkInfo **info)
{
    Sint32 result = check_valid(0);
    if (!result) {
        *info = ntgInfNetworkInfo;
    }
    return result;
}

#define SELECT_ISP(isp)                                                        \
    if ((isp) == 0)                                                            \
    (isp) = (ntgInfNetworkInfo->flag & ISP_USE2) ? 2 : 1

Sint32 ntInfGetNetworkAccessInfo(Sint32 requested, NetworkAccessInfo **access)
{
    Sint32 isp = requested;
    Sint32 result = check_valid(isp);
    if (!result) {
        SELECT_ISP(isp);
        if (isp == 1) {
            *access = &ntgInfNetworkInfo->isp_info1;
        } else {
            *access = &ntgInfNetworkInfo->isp_info2;
        }
    }
    return result;
}

Sint32 ntInfGetFlag(Uint32 *flag)
{
    Sint32 result = check_valid(0);
    if (!result) {
        *flag = ntgInfNetworkInfo->flag;
    }
    return result;
}

/* each getter returns check_valid's result, and on NTD_OK copies a field of
 * profile requested into dest. dest must hold the whole field. strncpy
 * leaves a string that fills its field without a terminator */
#define GET_FIELD(function, copy, field)                                       \
    Sint32 function(Sint32 requested, char *dest)                              \
    {                                                                          \
        Sint32 isp = requested;                                                \
        Sint32 result = check_valid(isp);                                      \
        if (!result) {                                                         \
            SELECT_ISP(isp);                                                   \
            if (isp == 1)                                                      \
                copy(dest, ntgInfNetworkInfo->isp_info1.field,                 \
                     sizeof(ntgInfNetworkInfo->isp_info1.field));              \
            else                                                               \
                copy(dest, ntgInfNetworkInfo->isp_info2.field,                 \
                     sizeof(ntgInfNetworkInfo->isp_info2.field));              \
        }                                                                      \
        return result;                                                         \
    }

GET_FIELD(ntInfGetLoginId, strncpy, loginId)
GET_FIELD(ntInfGetLoginPasswd, strncpy, loginPasswd)
GET_FIELD(ntInfGetAccessPointNumber, memcpy, accessPointNumber)

Sint32 ntInfGetDnsServerAddress(Sint32 requested, struct in_addr *first,
                                struct in_addr *second)
{
    Sint32 isp = requested;
    Sint32 result = check_valid(isp);
    if (!result) {
        SELECT_ISP(isp);
        if (isp == 1) {
            memcpy(first, &ntgInfNetworkInfo->isp_info1.dnsServerAddress1,
                   sizeof(struct in_addr));
            memcpy(second, &ntgInfNetworkInfo->isp_info1.dnsServerAddress2,
                   sizeof(struct in_addr));
        } else {
            memcpy(first, &ntgInfNetworkInfo->isp_info2.dnsServerAddress1,
                   sizeof(struct in_addr));
            memcpy(second, &ntgInfNetworkInfo->isp_info2.dnsServerAddress2,
                   sizeof(struct in_addr));
        }
    }
    return result;
}

GET_FIELD(ntInfGetMailAddress, strncpy, mailAddress)
GET_FIELD(ntInfGetMailServer, strncpy, mailServer)
GET_FIELD(ntInfGetPopServer, strncpy, popServer)
GET_FIELD(ntInfGetPopId, strncpy, popId)
GET_FIELD(ntInfGetPopPasswd, strncpy, popPasswd)
GET_FIELD(ntInfGetProxyServer, strncpy, proxyServer)

Sint32 ntInfGetProxyPortNum(Sint32 requested, Uint16 *port)
{
    Sint32 isp = requested;
    Sint32 result = check_valid(isp);
    if (!result) {
        SELECT_ISP(isp);
        if (isp == 1) {
            *port = ntgInfNetworkInfo->isp_info1.proxyPortNum;
        } else {
            *port = ntgInfNetworkInfo->isp_info2.proxyPortNum;
        }
    }
    return result;
}
