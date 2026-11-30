/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef __NPU_CHIP_OPS_H__
#define __NPU_CHIP_OPS_H__

#include "npu_smi.h"
#include "npu_common.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

typedef void (*print_memory_usages_fn)(struct npu_chip_usages_info *usages_info);
typedef void (*print_die_info_fn)(struct npu_chip_info *chip_info);
typedef int (*show_vnpu_info_fn)(struct npu_smi_operate_info *operate_info);
typedef void (*print_ddr_info_fn)(unsigned int ddr_info, struct npu_memory_info *memory_info);
typedef int (*create_vdevice_fn)(struct npu_smi_operate_info *operate_info);
typedef int (*destroy_vdevice_fn)(struct npu_smi_operate_info *operate_info);
typedef int (*reset_server_amp_fn)(struct npu_smi_operate_info *operate_info);
typedef void (*print_mapping_fn)(struct npu_mapping_info *npu_mapping_info);
typedef void (*print_topo_fn)(void);
typedef void (*print_spod_fn)(struct dcmi_spod_info *spod_info, int dpu_count);

typedef struct {
    print_memory_usages_fn print_memory_usages;
    print_die_info_fn print_die;
    print_ddr_info_fn print_ddr;
    show_vnpu_info_fn show_vnpu;
    create_vdevice_fn create_vdevice;
    destroy_vdevice_fn destroy_vdevice;
    reset_server_amp_fn reset_server_amp;
    print_mapping_fn print_mapping;
    print_topo_fn print_topo;
    print_spod_fn print_spod;
} npu_chip_ops;

const npu_chip_ops *npu_get_chip_ops(void);
const npu_chip_ops *npu_get_chip_ops_by_type(enum npu_chip_type chip_type);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __NPU_CHIP_OPS_H__ */
