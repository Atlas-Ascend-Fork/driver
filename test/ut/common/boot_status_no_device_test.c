/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <stddef.h>
#include <stdint.h>

#include "ascend_hal_error.h"
#include "dmc/dmc_log_user.h"
#include "dms_device_info.h"
#include "dsmi_common_interface.h"
#include "pbl_user_interface.h"

static int g_urd_ret;
static uint32_t g_boot_status;

static void test_log_print(int32_t module_id, int32_t log_level, const char *fmt, ...)
{
    (void)module_id;
    (void)log_level;
    (void)fmt;
}

const char *halDrvLogGetModuleStr(enum devdrv_module_type module)
{
    (void)module;
    return "stub";
}

uint32_t halGetConLogLevel(void)
{
    return 0;
}

const char *halGetLogGetLevelString(uint32_t level)
{
    (void)level;
    return "";
}

const char *halGetLogGetPrintTime(void)
{
    return "";
}

uint32_t halGetLogLevelShift(uint32_t level)
{
    return level;
}

void (*halGetLogPrint(void))(int32_t, int32_t, const char *, ...)
{
    return test_log_print;
}

void DlogFlush(void)
{}

int urd_usr_cmd(struct urd_cmd *cmd, struct urd_cmd_para *cmd_para)
{
    (void)cmd;
    if (g_urd_ret == DRV_ERROR_NONE && cmd_para != NULL && cmd_para->output != NULL &&
        cmd_para->output_len == sizeof(g_boot_status)) {
        *(unsigned int *)cmd_para->output = g_boot_status;
    }
    return g_urd_ret;
}

int32_t CheckLogLevel(int32_t module_id, int32_t log_level)
{
    (void)module_id;
    (void)log_level;
    return 0;
}

void DlogRecord(int32_t module_id, int32_t level, const char *fmt, ...)
{
    (void)module_id;
    (void)level;
    (void)fmt;
}

const char *drv_log_get_module_str(enum devdrv_module_type module)
{
    (void)module;
    return "stub";
}

int run_boot_status_no_device_test(void)
{
    const uint32_t sentinel = 0xA5A55A5AU;
    uint32_t output = sentinel;
    int ret;

    g_urd_ret = DRV_ERROR_NO_DEVICE;
    ret = DmsGetDevBootStatus(0, &output);
    if (ret != DRV_ERROR_NONE || output != DSMI_BOOT_STATUS_UNINIT) {
        return 1;
    }

    output = sentinel;
    g_urd_ret = DRV_ERROR_NONE;
    g_boot_status = DSMI_BOOT_STATUS_OS;
    ret = DmsGetDevBootStatus(0, &output);
    if (ret != DRV_ERROR_NONE || output != g_boot_status) {
        return 2;
    }

    return 0;
}
