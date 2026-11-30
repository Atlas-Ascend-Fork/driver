/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>

#include "dcmi_hot_reset_intf.h"
#include "dcmi_inner_info_get.h"
#include "dcmi_log.h"
#include "dcmi_mcu_intf.h"
#include "dcmi_attribute_set.h"

// NOTE: uses this as the default attribute_set.
static struct dcmi_attribute_set_t dcmi_attribute_set_310 = {
    .memory_type = DCMI_MEMORY_TYPE_DDR,
    .dcmi_version = DCMI_V1,
    .reset_all_device_id = ALL_DEVICE_RESET_FLAG_OLD,
    .send_data_max_len = DCMI_MCU_SEND_MSG_DATA_LEN_FOR_DEFAULT,
    .recv_data_max_len = DCMI_MCU_RECV_MSG_DATA_LEN_FOR_DEFAULT,
};

static struct dcmi_attribute_set_t dcmi_attribute_set_310B = {
    .memory_type = DCMI_MEMORY_TYPE_DDR,
    .dcmi_version = DCMI_V1,
    .reset_all_device_id = ALL_DEVICE_RESET_FLAG,
    .send_data_max_len = DCMI_MCU_SEND_MSG_DATA_LEN_FOR_DEFAULT,
    .recv_data_max_len = DCMI_MCU_RECV_MSG_DATA_LEN_FOR_310P_AND_910,
};

static struct dcmi_attribute_set_t dcmi_attribute_set_310P = {
    .memory_type = DCMI_MEMORY_TYPE_DDR,
    .dcmi_version = DCMI_V1,
    .reset_all_device_id = ALL_DEVICE_RESET_FLAG_OLD,
    .send_data_max_len = DCMI_MCU_SEND_MSG_DATA_LEN_FOR_310P_AND_910,
    .recv_data_max_len = DCMI_MCU_RECV_MSG_DATA_LEN_FOR_310P_AND_910,
};

static struct dcmi_attribute_set_t dcmi_attribute_set_910 = {
    .memory_type = DCMI_MEMORY_TYPE_DDR_HBM,
    .dcmi_version = DCMI_V1,
    .reset_all_device_id = ALL_DEVICE_RESET_FLAG_OLD,
    .send_data_max_len = DCMI_MCU_SEND_MSG_DATA_LEN_FOR_310P_AND_910,
    .recv_data_max_len = DCMI_MCU_RECV_MSG_DATA_LEN_FOR_310P_AND_910,
};

static struct dcmi_attribute_set_t dcmi_attribute_set_910B = {
    .memory_type = DCMI_MEMORY_TYPE_HBM,
    .dcmi_version = DCMI_V1,
    .reset_all_device_id = ALL_DEVICE_RESET_FLAG,
    .send_data_max_len = DCMI_MCU_SEND_MSG_DATA_LEN_FOR_310P_AND_910,
    .recv_data_max_len = DCMI_MCU_RECV_MSG_DATA_LEN_FOR_310P_AND_910,
};

static struct dcmi_attribute_set_t dcmi_attribute_set_910_93 = {
    .memory_type = DCMI_MEMORY_TYPE_HBM,
    .dcmi_version = DCMI_V1,
    .reset_all_device_id = ALL_DEVICE_RESET_FLAG,
    .send_data_max_len = DCMI_MCU_SEND_MSG_DATA_LEN_FOR_310P_AND_910,
    .recv_data_max_len = DCMI_MCU_RECV_MSG_DATA_LEN_FOR_310P_AND_910,
};

static struct dcmi_attribute_set_t dcmi_attribute_set_950 = {
    .memory_type = DCMI_MEMORY_TYPE_HBM,
    .dcmi_version = DCMI_V2,
    .reset_all_device_id = ALL_DEVICE_RESET_FLAG,
    .send_data_max_len = DCMI_MCU_SEND_MSG_DATA_LEN_FOR_950,
    .recv_data_max_len = DCMI_MCU_RECV_MSG_DATA_LEN_FOR_950,
};

static struct dcmi_attribute_set_t dcmi_attribute_set_default = {
    .memory_type = DCMI_MEMORY_TYPE_HBM,
    .dcmi_version = DCMI_V1,
    .reset_all_device_id = ALL_DEVICE_RESET_FLAG,
    .send_data_max_len = DCMI_MCU_SEND_MSG_DATA_LEN_FOR_DEFAULT,
    .recv_data_max_len = DCMI_MCU_SEND_MSG_DATA_LEN_FOR_DEFAULT,
};

const struct dcmi_attribute_set_t *dcmi_get_attribute_set(void)
{
    switch (dcmi_get_board_chip_type()) {
        case DCMI_CHIP_TYPE_D310:
            return &dcmi_attribute_set_310;
        case DCMI_CHIP_TYPE_D310B:
            return &dcmi_attribute_set_310B;
        case DCMI_CHIP_TYPE_D310P:
            return &dcmi_attribute_set_310P;
        case DCMI_CHIP_TYPE_D910:
            return &dcmi_attribute_set_910;
        case DCMI_CHIP_TYPE_D910B:
            return &dcmi_attribute_set_910B;
        case DCMI_CHIP_TYPE_D910_93:
            return &dcmi_attribute_set_910_93;
        case DCMI_CHIP_TYPE_D950:
            return &dcmi_attribute_set_950;
        default:
            gplog(LOG_INFO, "Unexpected chip type in get_attribute_set. chip_type=%d", dcmi_get_board_chip_type());
            return &dcmi_attribute_set_default;
    }
}
