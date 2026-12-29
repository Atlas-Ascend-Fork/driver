/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef PROF_URMA_COMM_TYPES_H
#define PROF_URMA_COMM_TYPES_H

#include <stdint.h>
#include <pthread.h>

#include "urma_types.h"

/* Type-only header shared by prof_urma_comm.h (production) and prof_testcase_types.h (UT).
 * Extracted to avoid verbatim struct duplication flagged by codecheck. Function declarations
 * and DEV_NUM-dependent macros remain in prof_urma_comm.h. */

struct prof_urma_chan_info {
    uint32_t dev_id;
    uint32_t chan_id;
    urma_jfs_cfg_t jfs_cfg;
    urma_jfs_t *jfs;
    urma_jfr_cfg_t jfr_cfg;
    urma_jfr_t *jfr;
    urma_jetty_t *jetty;
    char *local_r_ptr;
    char *user_buff;
    uint32_t user_buff_len;
    urma_target_seg_t *local_r_ptr_tseg;
    urma_target_seg_t *user_buff_tseg;
    urma_token_id_t *token_id;
    urma_target_jetty_t *tjetty;
    urma_target_seg_t *r_ptr_tseg;
};

struct prof_urma_info {
    uint32_t init_flag;
    pthread_t recv_thread;
    int recv_thread_status;

    urma_jfce_t *jfce;
    urma_device_t *urma_dev;
    urma_context_t *urma_ctx;
    urma_token_id_t *token_id;
    urma_token_t token;
    uint32_t eid_index;
};

struct prof_urma_start_para {
    uint64_t data_buff_addr;
    uint32_t data_buff_len;
    uint64_t rptr_addr;
    uint32_t rptr_size;
};

#endif /* PROF_URMA_COMM_TYPES_H */
