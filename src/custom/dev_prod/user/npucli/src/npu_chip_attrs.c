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
#include "dcmi_interface_api.h"
#include "dcmi_log.h"
#include "dcmi_common.h"
#include "npu_common.h"
#include "npu_chip_attrs.h"

STATIC npu_chip_attrs g_chip_attrs_table[NPU_CHIP_MAX] = {[NPU_CHIP_310] =
                                                              {
                                                                  .npu_smi_version = NPU_SMI_VERSION_1,
                                                                  .memory_type = NPU_MEMORY_DDR,
                                                              },
                                                          [NPU_CHIP_310B] =
                                                              {
                                                                  .npu_smi_version = NPU_SMI_VERSION_1,
                                                                  .memory_type = NPU_MEMORY_DDR,
                                                              },
                                                          [NPU_CHIP_910] =
                                                              {
                                                                  .npu_smi_version = NPU_SMI_VERSION_1,
                                                                  .memory_type = NPU_MEMORY_DDR_HBM,
                                                              },
                                                          [NPU_CHIP_310P] =
                                                              {
                                                                  .npu_smi_version = NPU_SMI_VERSION_1,
                                                                  .memory_type = NPU_MEMORY_DDR,
                                                              },
                                                          [NPU_CHIP_910B] =
                                                              {
                                                                  .npu_smi_version = NPU_SMI_VERSION_1,
                                                                  .memory_type = NPU_MEMORY_HBM,
                                                              },
                                                          [NPU_CHIP_910_93] =
                                                              {
                                                                  .npu_smi_version = NPU_SMI_VERSION_1,
                                                                  .memory_type = NPU_MEMORY_HBM,
                                                              },
                                                          [NPU_CHIP_950] = {
                                                              .npu_smi_version = NPU_SMI_VERSION_2,
                                                              .memory_type = NPU_MEMORY_HBM,
                                                          }};

const npu_chip_attrs *npu_get_chip_attrs_by_type(enum npu_chip_type chip_type)
{
    if (chip_type >= NPU_CHIP_MAX) {
        gplog(LOG_ERR, "invalid npu chip type %d", chip_type);
        return &g_chip_attrs_table[NPU_CHIP_950];
    }
    return &g_chip_attrs_table[chip_type];
}

const npu_chip_attrs *npu_get_chip_attrs(void)
{
    enum npu_chip_type chip_type = npu_get_chip_type();

    return npu_get_chip_attrs_by_type(chip_type);
}