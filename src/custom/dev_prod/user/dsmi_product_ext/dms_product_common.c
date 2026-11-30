/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <sys/ioctl.h>
#include "dev_mon_log.h"
#include "dms_user_common.h"
#include "ascend_hal.h"
#include "dms_user_interface.h"
#include "dms_product_common.h"

int DmsGetMainboardId(unsigned int dev_id, unsigned int *mainboard_id)
{
    struct dms_ioctl_arg ioarg = {0};
    long int mainboard_id_tmp;
    int ret;

    ioarg.main_cmd = DMS_MAIN_CMD_PRODUCT;
    ioarg.sub_cmd = DMS_SUBCMD_GET_MAINBOARD_ID;
    ioarg.filter_len = 0;
    ioarg.input = (void *)&dev_id;
    ioarg.input_len = sizeof(unsigned int);
    ioarg.output = (void *)mainboard_id;
    ioarg.output_len = sizeof(unsigned int);

    ret = DmsIoctl(DMS_IOCTL_CMD, &ioarg);
    if (ret != 0 || *mainboard_id == DEV_MON_MAINBOARD_ID_INVALID) {
        ret = halGetDeviceInfo(dev_id, MODULE_TYPE_SYSTEM, INFO_TYPE_MAINBOARD_ID, &mainboard_id_tmp);
        if (ret != 0) {
            DEV_MON_ERR("Dms get main board id failed.  (ret=%d, mainboard_id=%u)\n", ret, *mainboard_id);
            return ret;
        }

        *mainboard_id = (unsigned int)mainboard_id_tmp;
    }

    return ret;
}

#if defined(CFG_SOC_PLATFORM_CLOUD_V2) || defined(CFG_SOC_PLATFORM_CLOUD_V4)
int DmsGetUtilAverage(unsigned int dev_id, int period, struct dsmi_util_info *util_info)
{
#ifndef CONFIG_LLT
    int ret;
    struct dms_ioctl_arg ioarg = {0};
    struct dms_util_average_in in = {0};
    struct dsmi_util_info out_util = {0};

    if (util_info == NULL) {
        DEV_MON_ERR("util_info pointer is null.");
        return DRV_ERROR_PARA_ERROR;
    }

    if (period < 1 || period > MAX_PERIOD) {
        DEV_MON_ERR("Invalid period: %d, must be 1-4.", period);
        return DRV_ERROR_PARA_ERROR;
    }

    in.dev_id = dev_id;
    in.period = period;

    ioarg.main_cmd = DMS_MAIN_CMD_PRODUCT;
    ioarg.sub_cmd = DMS_SUBCMD_GET_UTIL_AVERAGE;
    ioarg.filter_len = 0;
    ioarg.input = (void *)&in;
    ioarg.input_len = sizeof(struct dms_util_average_in);
    ioarg.output = (void *)&out_util;
    ioarg.output_len = sizeof(struct dsmi_util_info);

    ret = DmsIoctl(DMS_IOCTL_CMD, &ioarg);
    if (ret != 0) {
        DEV_MON_ERR("IOCTL failed. (ret=%d)", ret);
        return errno_to_user_errno(ret);
    }

    *util_info = out_util;
#endif
    return DRV_ERROR_NONE;
}
#endif

#if defined(CFG_SOC_PLATFORM_CLOUD_V4)
int DmsGetNpuBootStatus(unsigned int dev_id, unsigned int *status)
{
    int ret;
    struct dms_ioctl_arg ioarg = {0};
    ioarg.main_cmd = DMS_MAIN_CMD_PRODUCT;
    ioarg.sub_cmd = DMS_SUBCMD_GET_NPU_BOOT_STATUS;
    ioarg.filter_len = 0;
    ioarg.input = (void *)&dev_id;
    ioarg.input_len = sizeof(unsigned int);
    ioarg.output = (void *)status;
    ioarg.output_len = sizeof(unsigned int);

    ret = DmsIoctl(DMS_IOCTL_CMD, &ioarg);
    if (ret != 0) {
        DEV_MON_ERR("IOCTL failed. (ret=%d)", ret);
        return errno_to_user_errno(ret);
    }
    return DRV_ERROR_NONE;
}
#endif