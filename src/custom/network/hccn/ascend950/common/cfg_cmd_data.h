/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef CFG_CMD_DATA_H
#define CFG_CMD_DATA_H

#ifdef __CPP__
extern "C" {
#endif

enum {
    TOOL_NET_CFG_NONE = 0,
    TOOL_NET_CFG_START,
    TOOL_NET_CFG_FAIL,
    TOOL_NET_CFG_SUCCESS,
    MAX_NET_CFG_STATUS_SIZE,
};

#ifdef __CPP__
}
#endif

#endif // CFG_CMD_DATA_H
