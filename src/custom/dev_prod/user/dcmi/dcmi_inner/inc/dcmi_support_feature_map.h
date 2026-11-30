/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef __DCMI_SUPPORT_FEATURE_MAP_H__
#define __DCMI_SUPPORT_FEATURE_MAP_H__

#include <assert.h>

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

#ifdef DT_FLAG
#define STATIC
#else
#define STATIC static
#endif

struct dcmi_support_feature_map_t {
    unsigned int supports_device_share_cfg : 1;
    unsigned int supports_qos_master_cfg : 1;
    unsigned int supports_custom_op_secverify : 1;
    unsigned int supports_multi_ecc_time : 1;
    unsigned int supports_copy_chip_name_v2 : 1;
    unsigned int supports_ndie : 1;
    unsigned int supports_vdie : 1;
    unsigned int supports_mcu_info : 1;
    unsigned int supports_memory_info_v3 : 1;
    unsigned int supports_sec_revocation : 1;
    unsigned int supports_card_elabel : 1;
    unsigned int supports_pcie_card : 1;
    unsigned int supports_hccs_inband : 1;
    unsigned int supports_mcu_cmd : 1;
    unsigned int supports_vrd_info : 1;
    unsigned int supports_npu_work_mode : 1;
    unsigned int supports_custom_op_status : 1;
    unsigned int supports_hbm_info_v2 : 1;
    unsigned int supports_ecc_info : 1;
    unsigned int supports_custom_op_cfg : 1;
    unsigned int supports_multi_die_policy : 1;
    unsigned int supports_hccs_ping_or_avail_credit : 1;
    unsigned int supports_hccs_link_bandwidth : 1;
    unsigned int reserved0 : 9;
    unsigned int reserved1 : 32;
};

static_assert(sizeof(struct dcmi_support_feature_map_t) == 8, "size of dcmi_support_feature_map_t mismatch");

/* Return: guarantees non-null pointer.
 * If it does not find the corresponding chip type, returns the support feature map for chip 950.
 * Usage:
 *   if (dcmi_get_support_feature_map()->supports_device_share_cfg) {
 *       <Handles device share cfg.>
 *   }
 * Or:
 *   if (!dcmi_get_support_feature_map()->supports_device_share_cfg) {
 *       <log error message.>
 *       return <error code>
 *   }
 *   <Handles device share cfg.>
 */
const struct dcmi_support_feature_map_t *dcmi_get_support_feature_map(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __DCMI_SUPPORT_FEATURE_MAP_H__ */