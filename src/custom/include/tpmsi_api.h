/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
/*
 * Description: tpmsi API
 * Author: huangjuanjuan
 * Create: 2015-08-08
 */
#ifndef TPMSI_API_H
#define TPMSI_API_H

#include <stdint.h>
#include <stddef.h>
#include <limits.h>
#include "tpmsi_structures.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TPMSI_SetDaReset TPMSI_ResetDaLock
#define TPMSI_SetDaSetParam TPMSI_SetDaParam
uint32_t TPMSI_InitializeWithoutCheck(const char *confPath);
TpmsiCtx *TPMSI_NewCtx(void);
void TPMSI_FreeCxt(TpmsiCtx *ctx);
int TPMSI_GetEvidence(TpmsiCtx *ctx, unsigned char *challenge, uint32_t challengeLen, unsigned char *evidence,
                      uint32_t *evidenceLen, uint32_t collectionMask);
int TPMSI_GetAKCert(TpmsiCtx *ctx, unsigned char *akCert, uint32_t *akCertLen);
#ifdef __cplusplus
}
#endif

#endif