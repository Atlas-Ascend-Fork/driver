/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef _DSMI_DEVICE_INFO_H_
#define _DSMI_DEVICE_INFO_H_
#include <stdint.h>
#include "dsmi_dmp_command.h"
#include "dsmi_inner_interface.h"

#define DMS_SUBCMD_GET_WORK_MODE 1
#define DMS_SUBCMD_GET_CARD_MULTI_DIE_POLICY 11
#define DMS_SUBCMD_SET_CARD_MULTI_DIE_POLICY 12
#define DMS_SUBCMD_GET_VRD_INFO 2
#define DMS_SUBCMD_GET_MAINBOARD_ID 5
#define DMS_SUBCMD_GET_NPU_PROCESS_NAMES 16

#define VRD_STATUS_MAX_NUM 8
typedef struct vrd_status_info {
    uint8_t valid;
    uint8_t vrdType;          /* vrd电源类型 */
    uint16_t slaveAddr;       /* vrd电源地址 */
    uint16_t version;         /* 当前固件版本 */
    uint8_t upgradeRemainCnt; /* 剩余升级次数 */
    uint8_t reserve[29];      /* 预留使用 */
} VrdStatusInfo;

typedef struct device_vrd_status_info {
    uint32_t num; /* vrd电源数量 */
    VrdStatusInfo vrdInfo[VRD_STATUS_MAX_NUM];
} DeviceVrdStatusInfo;

/* 部分函数会在dsmi_inner_interface.h中重复声明一次，抑制此类告警 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wredundant-decls"
int dsmi_get_work_mode(unsigned int *work_mode);
int dms_get_work_mode(unsigned int *work_mode);
int dms_get_multi_die_policy(unsigned int *out);
int dms_set_multi_die_policy(unsigned int policy);
int dsmi_get_multi_die_policy(unsigned int *out);
int dsmi_set_multi_die_policy(unsigned int policy);
int dsmi_get_mainboard_id(unsigned int device_id, unsigned int *mainboard_id);
int dms_get_mainboard_id(unsigned int device_id, unsigned int *mainboard_id);
int dsmi_product_get_device_info(unsigned int device_id, DSMI_MAIN_CMD main_cmd, unsigned int sub_cmd, void *buf,
                                 unsigned int *size);
int dms_get_npu_process_names(struct npu_process_name_info *info);
int dsmi_get_npu_process_names(struct npu_process_name_info *info);
#pragma GCC diagnostic pop
#endif
