/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef NDA_TEST_ADP_MLX_H
#define NDA_TEST_ADP_MLX_H

#include <errno.h>
#include <stdint.h>
#include "ibv_extend.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Test-only readers for Provider-private metadata; not an installed NDA API.
 * Keep the expected tags independent of the producer's internal definitions
 * so a changed format is detected rather than silently accepted by tests. */
#define NDA_TEST_MLX_META_ABI 1U
#define NDA_TEST_MLX_META_MAGIC UINT64_C(0x4d4c58354e444131)

/* Reserved words: [0] magic, [1] ABI, [2] flags (must be zero in ABI 1).
 * QP: [3] usable send WRs, [4] usable recv WRs, [5] BF toggle stride.
 * CQ: [3] CQN, [4] usable CQEs. Physical ring capacity is in qbuf.
 * These are host-endian control-plane fields. Serialize device context
 * explicitly; never copy the host ibv_qp/ibv_cq pointers to an NPU kernel.
 */
struct adp_mlx_qp_layout {
    uint32_t max_send_wr;
    uint32_t max_recv_wr;
    uint32_t bf_stride;
};

static inline int adp_mlx_get_qp_layout(const struct ibv_qp_extend *qp, struct adp_mlx_qp_layout *layout)
{
    if (!qp || !layout)
        return EINVAL;
    if (qp->resv[0] != NDA_TEST_MLX_META_MAGIC || qp->resv[1] != NDA_TEST_MLX_META_ABI || qp->resv[2])
        return EOPNOTSUPP;
    layout->max_send_wr = (uint32_t)qp->resv[3];
    layout->max_recv_wr = (uint32_t)qp->resv[4];
    layout->bf_stride = (uint32_t)qp->resv[5];
    return 0;
}

static inline int adp_mlx_get_cqn(const struct ibv_cq_extend *cq, uint32_t *cqn)
{
    if (!cq || !cqn)
        return EINVAL;
    if (cq->resv[0] != NDA_TEST_MLX_META_MAGIC || cq->resv[1] != NDA_TEST_MLX_META_ABI || cq->resv[2])
        return EOPNOTSUPP;
    *cqn = (uint32_t)cq->resv[3];
    return 0;
}

/* Basic SRQ has one unused slot. The device owns one free list and
 * producer counter shared across all its attached QPs. */
struct adp_mlx_srq_layout {
    uint32_t srqn;
    uint32_t head;
    uint32_t tail;
    uint32_t max_wr;
};

static inline int adp_mlx_get_srq_layout(const struct ibv_srq_extend *srq, struct adp_mlx_srq_layout *layout)
{
    if (!srq || !layout)
        return EINVAL;
    if (srq->resv[0] != NDA_TEST_MLX_META_MAGIC || srq->resv[1] != NDA_TEST_MLX_META_ABI || srq->resv[2])
        return EOPNOTSUPP;
    layout->srqn = (uint32_t)srq->resv[3];
    layout->head = (uint32_t)srq->resv[4];
    layout->tail = (uint32_t)srq->resv[5];
    layout->max_wr = (uint32_t)srq->resv[6];
    return 0;
}

#ifdef __cplusplus
}
#endif
#endif
