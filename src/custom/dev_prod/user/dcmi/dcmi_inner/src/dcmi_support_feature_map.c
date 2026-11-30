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
#include <stdbool.h>

#include "dcmi_common.h"
#include "dcmi_inner_info_get.h"
#include "dcmi_log.h"
#include "dcmi_support_feature_map.h"

static struct dcmi_support_feature_map_t dcmi_support_feature_map_310 = {
    .supports_device_share_cfg = false,
    .supports_qos_master_cfg = false,
    .supports_custom_op_secverify = false,
    .supports_multi_ecc_time = false,
    .supports_copy_chip_name_v2 = false,
    .supports_ndie = true,
    .supports_vdie = true,
    .supports_mcu_info = true,
    .supports_memory_info_v3 = true,
    .supports_sec_revocation = false,
    .supports_card_elabel = true,
    .supports_pcie_card = true,
    .supports_hccs_inband = false,
    .supports_mcu_cmd = false,
    .supports_vrd_info = false,
    .supports_npu_work_mode = true,
    .supports_custom_op_status = false,
    .supports_hbm_info_v2 = false,
    .supports_ecc_info = false,
    .supports_custom_op_cfg = false,
    .supports_multi_die_policy = false,
    .supports_hccs_ping_or_avail_credit = false,
    .supports_hccs_link_bandwidth = false,
};

static struct dcmi_support_feature_map_t dcmi_support_feature_map_310B = {
    .supports_device_share_cfg = false,
    .supports_qos_master_cfg = false,
    .supports_custom_op_secverify = false,
    .supports_multi_ecc_time = false,
    .supports_copy_chip_name_v2 = false,
    .supports_ndie = true,
    .supports_vdie = true,
    .supports_mcu_info = true,
    .supports_memory_info_v3 = true,
    .supports_sec_revocation = false,
    .supports_card_elabel = true,
    .supports_pcie_card = true,
    .supports_hccs_inband = false,
    .supports_mcu_cmd = false,
    .supports_vrd_info = false,
    .supports_npu_work_mode = true,
    .supports_custom_op_status = false,
    .supports_hbm_info_v2 = false,
    .supports_ecc_info = false,
    .supports_custom_op_cfg = false,
    .supports_multi_die_policy = false,
    .supports_hccs_ping_or_avail_credit = false,
    .supports_hccs_link_bandwidth = false,
};

static struct dcmi_support_feature_map_t dcmi_support_feature_map_310P = {
    .supports_device_share_cfg = true,
    .supports_qos_master_cfg = false,
    .supports_custom_op_secverify = false,
    .supports_multi_ecc_time = true,
    .supports_copy_chip_name_v2 = false,
    .supports_ndie = true,
    .supports_vdie = true,
    .supports_mcu_info = true,
    .supports_memory_info_v3 = true,
    .supports_sec_revocation = false,
    .supports_card_elabel = true,
    .supports_pcie_card = true,
    .supports_hccs_inband = false,
    .supports_mcu_cmd = true,
    .supports_vrd_info = true,
    .supports_npu_work_mode = true,
    .supports_custom_op_status = false,
    .supports_hbm_info_v2 = false,
    .supports_ecc_info = true,
    .supports_custom_op_cfg = false,
    .supports_multi_die_policy = false,
    .supports_hccs_ping_or_avail_credit = false,
    .supports_hccs_link_bandwidth = false,
};

static struct dcmi_support_feature_map_t dcmi_support_feature_map_910 = {
    .supports_device_share_cfg = false,
    .supports_qos_master_cfg = false,
    .supports_custom_op_secverify = false,
    .supports_multi_ecc_time = true,
    .supports_copy_chip_name_v2 = false,
    .supports_ndie = true,
    .supports_vdie = true,
    .supports_mcu_info = true,
    .supports_memory_info_v3 = true,
    .supports_sec_revocation = true,
    .supports_card_elabel = true,
    .supports_pcie_card = true,
    .supports_hccs_inband = false,
    .supports_mcu_cmd = true,
    .supports_vrd_info = false,
    .supports_npu_work_mode = true,
    .supports_custom_op_status = false,
    .supports_hbm_info_v2 = false,
    .supports_ecc_info = true,
    .supports_custom_op_cfg = false,
    .supports_multi_die_policy = false,
    .supports_hccs_ping_or_avail_credit = false,
    .supports_hccs_link_bandwidth = false,
};

static struct dcmi_support_feature_map_t dcmi_support_feature_map_910B = {
    .supports_device_share_cfg = true,
    .supports_qos_master_cfg = false,
    .supports_custom_op_secverify = true,
    .supports_multi_ecc_time = true,
    .supports_copy_chip_name_v2 = false,
    .supports_ndie = false,
    .supports_vdie = true,
    .supports_mcu_info = false,
    .supports_memory_info_v3 = false,
    .supports_sec_revocation = true,
    .supports_card_elabel = false,
    .supports_pcie_card = false,
    .supports_hccs_inband = false,
    .supports_mcu_cmd = true,
    .supports_vrd_info = true,
    .supports_npu_work_mode = false,
    .supports_custom_op_status = false,
    .supports_hbm_info_v2 = false,
    .supports_ecc_info = true,
    .supports_custom_op_cfg = false,
    .supports_multi_die_policy = false,
    .supports_hccs_ping_or_avail_credit = false,
    .supports_hccs_link_bandwidth = true,
};

static struct dcmi_support_feature_map_t dcmi_support_feature_map_910_93 = {
    .supports_device_share_cfg = true,
    .supports_qos_master_cfg = true,
    .supports_custom_op_secverify = true,
    .supports_multi_ecc_time = false,
    .supports_copy_chip_name_v2 = true,
    .supports_ndie = false,
    .supports_vdie = true,
    .supports_mcu_info = false,
    .supports_memory_info_v3 = false,
    .supports_sec_revocation = true,
    .supports_card_elabel = false,
    .supports_pcie_card = false,
    .supports_hccs_inband = true,
    .supports_mcu_cmd = true,
    .supports_vrd_info = true,
    .supports_npu_work_mode = false,
    .supports_custom_op_status = true,
    .supports_hbm_info_v2 = false,
    .supports_ecc_info = true,
    .supports_custom_op_cfg = true,
    .supports_multi_die_policy = true,
    .supports_hccs_ping_or_avail_credit = true,
    .supports_hccs_link_bandwidth = true,
};

static struct dcmi_support_feature_map_t dcmi_support_feature_map_950 = {
    .supports_device_share_cfg = true,
    .supports_qos_master_cfg = true,
    .supports_custom_op_secverify = true,
    .supports_multi_ecc_time = true,
    .supports_copy_chip_name_v2 = true,
    .supports_ndie = false,
    .supports_vdie = false,
    .supports_mcu_info = false,
    .supports_memory_info_v3 = false,
    .supports_sec_revocation = false,
    .supports_card_elabel = false,
    .supports_pcie_card = false,
    .supports_hccs_inband = true,
    .supports_mcu_cmd = true,
    .supports_vrd_info = true,
    .supports_npu_work_mode = false,
    .supports_custom_op_status = false,
    .supports_hbm_info_v2 = true,
    .supports_ecc_info = true,
    .supports_custom_op_cfg = false,
    .supports_multi_die_policy = false,
    .supports_hccs_ping_or_avail_credit = false,
    .supports_hccs_link_bandwidth = false,
};

const struct dcmi_support_feature_map_t *dcmi_get_support_feature_map(void)
{
    switch (dcmi_get_board_chip_type()) {
        case DCMI_CHIP_TYPE_D310:
            return &dcmi_support_feature_map_310;
        case DCMI_CHIP_TYPE_D310B:
            return &dcmi_support_feature_map_310B;
        case DCMI_CHIP_TYPE_D310P:
            return &dcmi_support_feature_map_310P;
        case DCMI_CHIP_TYPE_D910:
            return &dcmi_support_feature_map_910;
        case DCMI_CHIP_TYPE_D910B:
            return &dcmi_support_feature_map_910B;
        case DCMI_CHIP_TYPE_D910_93:
            return &dcmi_support_feature_map_910_93;
        case DCMI_CHIP_TYPE_D950:
            return &dcmi_support_feature_map_950;
        default:
            gplog(LOG_ERR, "Unexpected chip type in get_support_feature_map.");
            return &dcmi_support_feature_map_950;
    }
}
