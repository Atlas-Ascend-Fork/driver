/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef DMS_PRODUCT_COMMON_H
#define DMS_PRODUCT_COMMON_H

#define DMS_SUBCMD_GET_MAINBOARD_ID 5
#define DMS_SUBCMD_GET_UTIL_AVERAGE 14
#define DMS_SUBCMD_GET_NPU_BOOT_STATUS 15
#define DEV_MON_TIANGONG_BOARD_ID_1 0x1C
#define DEV_MON_TIANGONG_BOARD_ID_2 0x1D
#define DEV_MON_MAINBOARD_ID_INVALID 255
#define MAX_PERIOD 4

#if defined(CFG_SOC_PLATFORM_CLOUD_V2) || defined(CFG_SOC_PLATFORM_CLOUD_V4)
struct dms_util_average_in {
    unsigned int dev_id;
    int period;
};

struct dsmi_util_info {
    unsigned int dev_id;
    unsigned int aic_util;
    unsigned int aiv_util;
    unsigned int aicore_util;
    unsigned int npu_util;
};

int DmsGetUtilAverage(unsigned int dev_id, int period, struct dsmi_util_info *util_info);
#endif
int DmsGetMainboardId(unsigned int dev_id, unsigned int *mainboard_id);
int DmsGetNpuBootStatus(unsigned int dev_id, unsigned int *status);
#endif