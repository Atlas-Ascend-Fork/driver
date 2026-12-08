/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef COMM_PORT_DFX_H
#define COMM_PORT_DFX_H

#include "comm_channel_ext.h"
#define INVALID_DELAYTIME ((int)(~0U >> 1))
#define INVALID_PORT (-1)

typedef struct {
    int delay_time;
} link_delay_set_t;

typedef struct {
    unsigned char status[MAX_UB_DIE_NUM][MAX_PORT_NUM]; // 0-本次未设置, 1-本次已设置
} link_delay_set_status_t;

typedef struct {
    int delay_time[MAX_UB_DIE_NUM][MAX_PORT_NUM];
} link_delay_get_t;

typedef struct {
    int slot_id;
    int udie_id;
    int port_id_min;
    int port_id_max;
    int delay_time;
} link_delay_param_t;
#endif
