/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef HCCN_ERR_H
#define HCCN_ERR_H

#include <stdbool.h>
#include <stdio.h>
#include "ds_data.h"
#include "comm_err.h"

/* TOOL_* 错误码已移至 comm_err.h；本文件仅保留 disable_err_log（host/rdfx 使用） */

static inline bool disable_err_log(int ret)
{
    static const int log_disable_errors[] = {DEV_EXE_GATEWAY_NOT_PRESET_ERR, DEV_EXE_IP_ADDRESS_NOT_PRESET_ERR};
    for (size_t i = 0; i < ARRAY_SIZE_COMPUTE(log_disable_errors); i++) {
        if (ret == log_disable_errors[i]) {
            return true;
        }
    }
    return false;
}

#endif // HCCN_ERR_H
