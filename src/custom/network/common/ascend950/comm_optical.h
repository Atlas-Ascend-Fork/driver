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
 * Description: A5 hccn_tool product 's optical common header
 * Author: huawei
 * Create: 2026-04-21
 */
#ifndef COMM_OPTICAL_H
#define COMM_OPTICAL_H

#define UDIE_0 0
#define UDIE_1 1

#define XSFP_INDEX_0 0
#define XSFP_INDEX_1 1
#define XSFP_INDEX_2 2
#define XSFP_INDEX_3 3

#define UDIE_XSFP_NUM_0 0
#define UDIE_XSFP_NUM_1 1
#define UDIE_XSFP_NUM_2 2
#define UDIE_XSFP_NUM_3 3
#define UDIE_XSFP_NUM_4 4

// 光模块固件升级状态（稳定态）
typedef enum {
    XSFP_UPGRADE_STATE_IDLE = 0,
    XSFP_UPGRADE_STATE_PROCESSING,
    XSFP_UPGRADE_STATE_SUCCESS,
    XSFP_UPGRADE_STATE_FAILED,
    XSFP_UPGRADE_STATE_MAX, // Array size sentinel
} XSFP_FW_UPGRADE_STATE_E;

// 光模块固件升级状态机状态
typedef enum {
    XSFP_UPGRADE_IDLE = 0,
    XSFP_UPGRADE_FEATURES_GET,
    XSFP_UPGRADE_START_DOWNLOAD,
    XSFP_UPGRADE_WRITE_FW,
    XSFP_UPGRADE_COMPLETE_DOWNLOAD,
    XSFP_UPGRADE_RUN_FW_IMAGE,
    XSFP_UPGRADE_COMMIT_FW_IMAGE,
    XSFP_UPGRADE_SUCCESS,
    XSFP_UPGRADE_FAULT_PROC,
    XSFP_UPGRADE_SM_MAX, // Array size sentinel
} XSFP_FW_UPGRADE_SM_E;

/* 运行时间等属性支持位, 对应 xsfp_smart_info.runtime_info_support */
enum xsfp_smart_info_support {
    OPTICAL_RUN_TIME_SUPPORT = 0,
    OPTICAL_POWER_ON_TIME_SUPPORT = 1,
    OPTICAL_POWER_ON_COUNT_SUPPORT = 2,
    OPTICAL_POWER_ON_STATUS_SUPPORT = 3,
    ODSP_TEMP_SUPPORT = 4,
    ODSP_HIGH_HEAT_TIME_SUPPORT = 5,
    OPTICAL_LASER_RUN_TIME_SUPPORT = 6,
    OPTICAL_LASER_TEMP_SUPPORT = 7,
    OPTICAL_LASER_CORE_TEMP_SUPPORT = 8,
};

#endif // COMM_OPTICAL_H