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
 * Description: tpmsi structures
 * Author: huangjuanjuan
 * Create: 2015-08-08
 */
#ifndef TPMSI_STRUCTURES_H
#define TPMSI_STRUCTURES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TpmsiCtxSt {
    int dummy;
} TpmsiCtx;

typedef enum {
    EVIDENCE_TYPE_NONE,                     // return failure
    EVIDENCE_TYPE_QUOTE,                    // just include Quote + PCR + AkCert
    EVIDENCE_TYPE_BOOT_MEASUREMENTS,        // just include BOOT log
    EVIDENCE_TYPE_RUNTIME_MEASUREMENTS = 4, // just include IMA log
} EvidenceType;

#ifdef __cplusplus
}
#endif
#endif