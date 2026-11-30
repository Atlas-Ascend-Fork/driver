/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef TCC_INTF_H
#define TCC_INTF_H

#include <unistd.h>
#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#ifdef __cplusplus
extern "C" {
#endif

// Maximum length of the message content.
#define RA_MAX_INFO_SIZE 64
#define RA_MAX_PATH_LEN 512

#define YANG_REVISION_20200901 "2020-09-01"
#define YANG_REVISION_20221130 "2022-11-30"
#define YANG_MODULE_NAME "huawei-tpm-remote-attestation"

typedef enum {
    YANG_VERSION_V1 = 1,
    YANG_VERSION_V2,
    YANG_VERSION_INVALID
} TccYangVersionType;

typedef enum {
    PWD_OWNER,
    PWD_ENDORSE,
    PWD_LOCKOUT,
    PWD_TYPE_END
} PWD_TYPE;

typedef enum EnReqMsgType {
    REQ_GET_VERSION,
    REQ_GET_HOST,
    REQ_GET_AIK,
    REQ_GET_QUOTE,
    REQ_SET_TAG,
    REQ_GET_BOOT_EVENT_LOG,
    REQ_GET_DEVICEINFO,
    REQ_GET_RUNTIME_LOG,
    REQ_GET_LOG,
    REQ_GET_CERT,
    REQ_GET_NOTIFICATION,
    REQ_GET_BASELINE,
    REQ_GET_CONFIG,
    REQ_GET_DIM_LOG,
    REQ_INVALID
} E_REQ_MSG_TYPE;

typedef struct {
    char slotInfo[RA_MAX_INFO_SIZE + 1];
    char barCode[RA_MAX_INFO_SIZE + 1];
} DestNode;

#pragma pack(1)
typedef struct {
    uint8_t ip[sizeof(struct in6_addr)]; // 16 Bytes
    int af;
} NetIp;

typedef struct {
    union {
        NetIp netIp;
        struct {
            uint32_t field1;
            uint32_t field2;
            uint32_t field3;
            uint32_t field4;
            uint32_t field5;
        } locInfo;
    };
    char barCode[RA_MAX_INFO_SIZE + 1];
} BoardId;
#pragma pack()

typedef struct {
    uint32_t cpuId;
    uint32_t pid;
} CertCompId;

typedef struct {
    BoardId *boardIds;
    uint16_t msgType;
} CaResProInfo;

typedef struct {
    char neId[RA_MAX_INFO_SIZE + 1];
    uint32_t starting;
    uint32_t msgType;
    uint32_t rcvNum;
    uint32_t errNum;
    uint32_t yangVersion;
    void *rcv;
    uint32_t boardNum;
    void *buf;
    char remotePath[RA_MAX_PATH_LEN];
    char ftpPasswd[RA_MAX_PATH_LEN];
    uint32_t signedFlag;
} TccHttpPreHead;

/* Obtaining Device Information */
typedef struct {
    char bootModVersion[RA_MAX_INFO_SIZE + 1];
} MsgModDeviceInfo;

/* Board Information */
typedef struct {
    char boardName[RA_MAX_INFO_SIZE + 1];
    char barcode[RA_MAX_INFO_SIZE + 1];
    char tpmManufacturer[RA_MAX_INFO_SIZE + 1];
    char tpmManufacturer_version[RA_MAX_INFO_SIZE + 1];
    char tpmVersion[RA_MAX_INFO_SIZE + 1];
    char tpmStatus[RA_MAX_INFO_SIZE + 1];
    char pcrBanks[RA_MAX_INFO_SIZE + 1];
    char slotNum[RA_MAX_INFO_SIZE + 1];
    uint32_t port;
    uint32_t errorCode;
} MsgBoardInfo;

/* Obtaining Network Device Information */
typedef struct {
    unsigned long timeStamp;
    uint32_t errorCode;
    char errorMessage[RA_MAX_INFO_SIZE + 1];
    char devName[RA_MAX_INFO_SIZE + 1];
    char devType[RA_MAX_INFO_SIZE + 1];
    char devVersion[RA_MAX_INFO_SIZE + 1];
    char devPatchVersion[RA_MAX_INFO_SIZE + 1];
    char devESN[RA_MAX_INFO_SIZE + 1];
    uint32_t devBootModNum;
    MsgModDeviceInfo *devBoottimeModInfo;
    uint32_t boardNum;
    MsgBoardInfo *boardInfo;
} DeviceInfo;

typedef struct {
    uint32_t startNumber;
    uint32_t reqNumber;
    char *logData;
    uint32_t logDataSize;
    uint32_t logNumber;
} TccLogInfo;

typedef void *(*pfTCC_Malloc)(size_t size);
typedef void (*pfTCC_Free)(void *ptr);
typedef int (*pfTCC_Socket)(int domain, int type, int protocol);
typedef int (*pfTCC_Bind)(int sockfd, const struct sockaddr *addr, socklen_t addrlen);
typedef int (*pfTCC_Listen)(int socket, int backlog);
typedef int (*pfTCC_Accept)(int sockfd, struct sockaddr *addr, socklen_t *addrlen);
typedef int (*pfTCC_Close)(int fd);
typedef int (*pfTCC_GetSockOpt)(int sockfd, int level, int optname, void *optval, socklen_t *optlen);
typedef int (*pfTCC_SetSockOpt)(int sockfd, int level, int optname, const void *optval, socklen_t optlen);
typedef int (*pfTCC_GetSockName)(int sockfd, struct sockaddr *addr, socklen_t *addrlen);
typedef int (*pfTCC_IoCtl)(int sockfd, unsigned long request, int arg);
typedef uint32_t (*pfTCC_SendMsg)(BoardId *boardId, const uint8_t *msg, uint32_t msgLen);
typedef uint32_t (*pfTCC_SendMsgToMain)(const uint8_t *msg, uint32_t msgLen);
typedef int (*pfTCC_SendMsgEx)(const TccHttpPreHead *head, const char *sendMsg, uint32_t sendMsgLen);
typedef uint32_t (*pfTCC_SendMsgToCert)(CertCompId *certCompId, const uint8_t *msg, uint32_t msgLen, uint32_t tag,
                                        uint32_t reserved);
typedef uint32_t (*pfTCC_SendFileToServer)(const char *filePath);
typedef uint32_t (*pfTCC_GetBoardNum)(void);
typedef int (*pfTCC_GetDeviceInfo)(DeviceInfo *deviceInfo);
typedef int (*pfTCC_GetBoardInfo)(MsgBoardInfo *boardInfo, uint32_t boardNum);
typedef uint32_t (*pfTCC_GetDevId)(char *devId, uint32_t devIdLen);
typedef uint32_t (*pfTCC_GetCaName)(char *caName, uint32_t caNameLen);
typedef int (*pfTCC_ReadStorage)(PWD_TYPE pwdType, char *pwdValue, uint32_t pwdLen);
typedef int (*pfTCC_WriteStorage)(PWD_TYPE pwdType, const char *pwdValue, uint32_t pwdLen);
typedef uint32_t (*pfTCC_GetTpmPsd)(char *tpmPsd, uint32_t tpmPsdLen);
typedef int (*pfTCC_ReadStorageFromA)(PWD_TYPE pwdType, uint8_t *pwdValue, uint32_t pwdBuffLen, uint32_t *pwdLen);
typedef int (*pfTCC_ReadStorageFromB)(PWD_TYPE pwdType, uint8_t *pwdValue, uint32_t pwdBuffLen, uint32_t *pwdLen);
typedef int (*pfTCC_WriteStorageToA)(PWD_TYPE pwdType, const uint8_t *pwdValue, uint32_t pwdLen);
typedef int (*pfTCC_WriteStorageToB)(PWD_TYPE pwdType, const uint8_t *pwdValue, uint32_t pwdLen);
typedef int (*pfTCC_DecAuthKey)(const uint8_t *encAuthKey, uint32_t encAuthKeyLen, uint8_t *decAuthKey,
                                uint32_t decAuthKeyBuffLen, uint32_t *decAuthKeyLen);
typedef uint32_t (*pfTCC_GetDimLog)(TccLogInfo *logInfo, uint32_t pcrIndex);
typedef void (*pfTCC_WriteLog)(const char *fileName, int line, int level, const char *fmt, va_list args)
    __attribute__((format(printf, 4, 0)));

typedef struct {
    pfTCC_Malloc malloc;
    pfTCC_Free free;
} TCC_BaseFunc;

typedef struct { // Abandoned by TCC from HiSec-ICT NE TrustPlatform V21.1
    pfTCC_Socket socket;
    pfTCC_Bind bind;
    pfTCC_Listen listen;
    pfTCC_Accept accept;
    pfTCC_Close close;
    pfTCC_GetSockOpt getsockopt;
    pfTCC_SetSockOpt setsockopt;
    pfTCC_GetSockName getsockname;
    pfTCC_IoCtl ioctl;
} TCC_SocketFunc;

typedef struct { // Abandoned by TCC from HiSec-ICT NE TrustPlatform V21.1
    int32_t ipprotoIp;
    int32_t ipprotoTcp;
    int32_t afInet;
    int32_t sockStream;
    int32_t solSocket;
    int32_t soReuseaddr;
    int32_t soRcvtimeo;
    int32_t fioNbio;
} TCC_SocketPara;

typedef struct { // Abandoned by TCC from HiSec-ICT NE TrustPlatform V21.1
    int pemPasswdCb;
} TCC_SslFunc;

typedef struct {
    pfTCC_SendMsg sendMsg;
    pfTCC_SendMsgToMain sendMsgToMain;
    pfTCC_SendMsgEx sendMsgEx; // Abandoned by TCC from HiSec-ICT NE TrustPlatform V21.1
    pfTCC_SendMsgToCert sendMsgToCert;
    pfTCC_SendFileToServer sendFileToServer;
    pfTCC_GetBoardNum getBoardNum;     // Abandoned by TCC from HiSec-ICT NE TrustPlatform V21.1
    pfTCC_GetBoardInfo getBoardInfo;   // Abandoned by TCC from HiSec-ICT NE TrustPlatform V21.1
    pfTCC_GetDeviceInfo getDeviceInfo; // Abandoned by TCC from HiSec-ICT NE TrustPlatform V21.1
    pfTCC_GetDevId getDevId;
    pfTCC_GetCaName getCaName;
    pfTCC_ReadStorage readStorage;   // Abandoned by TCC from HiSec-ICT NE TrustPlatform V21.1
    pfTCC_WriteStorage writeStorage; // Abandoned by TCC from HiSec-ICT NE TrustPlatform V21.1
    pfTCC_ReadStorageFromA readStorageFromA;
    pfTCC_ReadStorageFromB readStorageFromB;
    pfTCC_WriteStorageToA writeStorageToA;
    pfTCC_WriteStorageToB writeStorageToB;
    pfTCC_DecAuthKey decAuthKey;
    pfTCC_GetTpmPsd getTpmPsd;
    pfTCC_GetDimLog getDimLog;
    pfTCC_WriteLog writeLog;
} TCC_PdtFunc;

typedef struct {
    TCC_BaseFunc baseFunc;
    TCC_SocketFunc socketFunc; // Abandoned by TCC from HiSec-ICT NE TrustPlatform V21.1
    TCC_SocketPara socketPara; // Abandoned by TCC from HiSec-ICT NE TrustPlatform V21.1
    TCC_SslFunc sslFunc;       // Abandoned by TCC from HiSec-ICT NE TrustPlatform V21.1
    TCC_PdtFunc pdtFunc;
} TCC_CompFunc;

void TCC_RegCompFunc(const TCC_CompFunc *compFunc);

#ifdef __cplusplus
}
#endif

#endif
