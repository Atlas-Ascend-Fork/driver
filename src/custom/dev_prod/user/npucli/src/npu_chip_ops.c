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
#include "npu_info_print.h"
#include "npu_card_info.h"
#include "npu_chip_info.h"
#include "npu_chip_info_ext.h"
#include "npu_error_code.h"
#include "npu_chip_set.h"
#include "npu_info.h"
#include "npu_chip_ops.h"

STATIC npu_chip_ops g_chip_ops_table[NPU_CHIP_MAX] = {
    [NPU_CHIP_310] =
        {
#ifndef ORIENT_CH
            .print_memory_usages = print_memory_usages_info_for_310_310b,
            .print_die = print_die_id_info_for_310x,
            .print_ddr = print_ddr_info_for_310_310b,
#endif
            .show_vnpu = NULL,
            .create_vdevice = NULL,
            .destroy_vdevice = NULL,
            .reset_server_amp = NULL,
            .print_mapping = print_mapping_info,
            .print_topo = print_npu_topo_type_for_310x,
            .print_spod = NULL,
        },
    [NPU_CHIP_310B] =
        {
#ifndef ORIENT_CH
            .print_memory_usages = print_memory_usages_info_for_310_310b,
            .print_die = print_die_id_info_for_310x,
            .print_ddr = print_ddr_info_for_310_310b,
#endif
            .show_vnpu = NULL,
            .create_vdevice = NULL,
            .destroy_vdevice = NULL,
            .reset_server_amp = NULL,
            .print_mapping = print_mapping_info,
            .print_topo = print_npu_topo_type_for_310x,
            .print_spod = NULL,
        },
    [NPU_CHIP_910] =
        {
#ifndef ORIENT_CH
            .print_memory_usages = print_memory_usages_info_for_310p_910,
            .print_die = print_vdie_ndie_id_info,
            .print_ddr = print_ddr_info_for_310p_910,
#endif
            .show_vnpu = show_ascend_vnpu_info_for_310P_910,
            .create_vdevice = set_chip_create_vdevice_for_310P_910,
            .destroy_vdevice = set_chip_destroy_vdevice_for_310P_910,
            .reset_server_amp = reset_server_for_910,
            .print_mapping = print_mapping_info,
            .print_topo = print_npu_topo_type_for_910x,
            .print_spod = NULL,
        },
    [NPU_CHIP_310P] =
        {
#ifndef ORIENT_CH
            .print_memory_usages = print_memory_usages_info_for_310p_910,
            .print_die = print_die_id_info_for_310x,
            .print_ddr = print_ddr_info_for_310p_910,
#endif
            .show_vnpu = show_ascend_vnpu_info_for_310P_910,
            .create_vdevice = set_chip_create_vdevice_for_310P_910,
            .destroy_vdevice = NULL,
            .reset_server_amp = NULL,
            .print_mapping = print_mapping_info,
            .print_topo = print_npu_topo_type_for_310x,
            .print_spod = NULL,
        },
    [NPU_CHIP_910B] =
        {
#ifndef ORIENT_CH
            .print_memory_usages = print_memory_usages_info_for_no_ddr,
            .print_die = print_vdie_ndie_id_info,
            .print_ddr = print_ddr_info_for_no_ddr,
#endif
            .show_vnpu = show_ascend_vnpu_info_for_910B,
            .create_vdevice = set_chip_create_vdevice_for_910B,
            .destroy_vdevice = set_chip_destroy_vdevice_for_910B,
            .reset_server_amp = reset_server_for_910b,
            .print_mapping = print_mapping_info,
            .print_topo = print_npu_topo_type_for_910x,
            .print_spod = NULL,
        },
    [NPU_CHIP_910_93] =
        {
#ifndef ORIENT_CH
            .print_memory_usages = print_memory_usages_info_for_no_ddr,
            .print_die = print_vdie_ndie_id_info,
            .print_ddr = print_ddr_info_for_no_ddr,
#endif
            .show_vnpu = NULL,
            .create_vdevice = NULL,
            .destroy_vdevice = NULL,
            .reset_server_amp = reset_server_for_910_93,
            .print_mapping = print_mapping_info_910_93,
            .print_topo = print_npu_topo_type_for_910x,
            .print_spod = print_npu_spod_info_910_93,
        },
    [NPU_CHIP_950] = {
#ifndef ORIENT_CH
        .print_memory_usages = print_memory_usages_info_for_no_ddr,
        .print_die = print_ddie_id_info,
        .print_ddr = print_ddr_info_for_no_ddr,
#endif
        .show_vnpu = NULL,
        .create_vdevice = NULL,
        .destroy_vdevice = NULL,
#ifndef ENABLE_EQUIPMENT
        .reset_server_amp = reset_server_for_new,
#else
        .reset_server_amp = reset_server_for_910_93,
#endif
        .print_mapping = print_mapping_info_950,
        .print_topo = print_npu_topo_type_for_nohccs,
        .print_spod = print_npu_spod_info_950,
    }};

const npu_chip_ops *npu_get_chip_ops_by_type(enum npu_chip_type chip_type)
{
    if (chip_type >= NPU_CHIP_MAX) {
        gplog(LOG_ERR, "invalid npu chip type %d", chip_type);
        return &g_chip_ops_table[NPU_CHIP_950];
    }
    return &g_chip_ops_table[chip_type];
}

const npu_chip_ops *npu_get_chip_ops(void)
{
    enum npu_chip_type chip_type = npu_get_chip_type();

    return npu_get_chip_ops_by_type(chip_type);
}