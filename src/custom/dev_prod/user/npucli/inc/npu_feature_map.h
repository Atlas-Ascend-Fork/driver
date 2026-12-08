/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef __NPU_FEATURE_MAP_H__
#define __NPU_FEATURE_MAP_H__

#include <assert.h>
#include <stdbool.h>
#include "npu_common.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

struct npu_feature_map_t {
    unsigned int support_mcu_temp : 1;
    unsigned int need_print_sn : 1;
    unsigned int support_dvpp_resource : 1;
    unsigned int support_clear_chip_ecc_stats : 1;
    unsigned int support_pcie_dot_format : 1;
    unsigned int support_clear_card_ecc_stats : 1;
    unsigned int support_ecc_isolate : 1;
    unsigned int support_chip_memory_info : 1;
    unsigned int support_spod_info : 1;
    unsigned int support_sio_info : 1;
    unsigned int need_get_device_type : 1;
    unsigned int support_show_op_timeout : 1;
    unsigned int static_amp_mode : 1;
    unsigned int support_chip_usages : 1;
    unsigned int has_extend_board_info : 1;
    unsigned int support_mainboard_id : 1;
    unsigned int support_op_secverify_enable : 1;
    unsigned int support_custom_op_secverify_mode : 1;
    unsigned int support_custom_op_secverify_cert : 1;
    unsigned int support_csr : 1;
    unsigned int support_cert : 1;
    unsigned int support_saturation_mode : 1;
    unsigned int support_mem_info_v3 : 1;
    unsigned int is_topo_type_new : 1;
    unsigned int support_x86_vm : 1;
    unsigned int support_arm_vm : 1;
    unsigned int support_x86 : 1;
    unsigned int support_reset_vnpu : 1;
    unsigned int support_tls_rootkey : 1;
    unsigned int support_upgrade_run : 1;
    unsigned int support_ddie : 1;
    unsigned int support_ndie : 1;
    unsigned int support_vdie : 1;
    unsigned int support_ao : 1;
    unsigned int support_get_info_simult : 1;
    unsigned int support_modify_memory_info : 1;
    unsigned int reserved1 : 28;
    unsigned int reserved2 : 32;
    unsigned int reserved3 : 32;
};

static_assert(sizeof(struct npu_feature_map_t) == 16, "size of npu_feature_map_t mismatch");

const struct npu_feature_map_t *npu_get_feature_map(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __NPU_FEATURE_MAP_H__ */
