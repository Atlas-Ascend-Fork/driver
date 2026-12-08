/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef __DCMI_ATTRIBUTE_SET_H__
#define __DCMI_ATTRIBUTE_SET_H__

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

enum dcmi_memory_type_t {
    DCMI_MEMORY_TYPE_DDR = 0,
    DCMI_MEMORY_TYPE_HBM,
    DCMI_MEMORY_TYPE_DDR_HBM
};

enum dcmi_version_t {
    DCMI_V1 = 1,
    DCMI_V2
};

struct dcmi_attribute_set_t {
    enum dcmi_memory_type_t memory_type;
    enum dcmi_version_t dcmi_version;
    int reset_all_device_id;
    int send_data_max_len;
    int recv_data_max_len;
};

/* Return: guarantees non-null pointer.
 * By default, returns the attribute set for default chip types.
 * Usage:
 *   send_data_max_len = dcmi_get_attribute_set()->send_data_max_len;
 */
const struct dcmi_attribute_set_t *dcmi_get_attribute_set(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __DCMI_ATTRIBUTE_SET_H__ */