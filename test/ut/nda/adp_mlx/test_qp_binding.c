/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
/* Exercise the production adapter. Substitute the last mlx5dv call so no
 * uverbs device is required and inspect exactly what would reach rdma-core. */
#include <stdio.h>
#include <stdlib.h>
#include "adp_mlx_internal.h"
#define CHECK(x)                                               \
    do {                                                       \
        if (!(x)) {                                            \
            fprintf(stderr, "binding check failed: %s\n", #x); \
            exit(1);                                           \
        }                                                      \
    } while (0)
static struct ibv_context ctx;
static struct ibv_pd parent;
static struct ibv_cq cq;
static struct ibv_qp qp;
static struct ibv_srq srq;
static struct ibv_srq *expected_srq;
static unsigned int calls;
static struct ibv_qp_cap expected_cap, returned_cap;
static int create_error;
static struct mlx_resource *expected_owner;
static struct ibv_pd base;
static struct ibv_td td;

static void check_caps(const struct ibv_qp_cap *actual, const struct ibv_qp_cap *expected)
{
    CHECK(actual->max_send_wr == expected->max_send_wr && actual->max_recv_wr == expected->max_recv_wr);
    CHECK(actual->max_send_sge == expected->max_send_sge && actual->max_recv_sge == expected->max_recv_sge);
    CHECK(actual->max_inline_data == expected->max_inline_data);
}

static struct ibv_pd *capture_parent(struct ibv_context *context, struct ibv_parent_domain_init_attr *attr)
{
    CHECK(context == expected_owner->context && attr->pd == &base && attr->td == &td);
    CHECK(attr->comp_mask == (IBV_PARENT_DOMAIN_INIT_ATTR_ALLOCATORS | IBV_PARENT_DOMAIN_INIT_ATTR_PD_CONTEXT));
    CHECK(attr->alloc == mlx_alloc && attr->free == mlx_free && attr->pd_context == expected_owner);
    return &parent;
}

struct ibv_qp *mlx5dv_create_qp(struct ibv_context *context, struct ibv_qp_init_attr_ex *attr,
                                struct mlx5dv_qp_init_attr *dv)
{
    CHECK(context == &ctx && attr->pd == &parent && attr->comp_mask == IBV_QP_INIT_ATTR_PD);
    CHECK(attr->srq == expected_srq && attr->send_cq == &cq && attr->recv_cq == &cq);
    CHECK(attr->qp_type == IBV_QPT_RC);
    CHECK(dv->create_flags & MLX5DV_QP_CREATE_DISABLE_SCATTER_TO_CQE);
    check_caps(&attr->cap, &expected_cap);
    ++calls;
    attr->cap = returned_cap; /* Even an error may leave partially updated output. */
    if (create_error) {
        errno = create_error;
        return NULL;
    }
    return &qp;
}
int main(void)
{
    struct mlx_resource r = {.context = &ctx, .parent = &parent};
    struct ibv_qp_init_attr attr = {.qp_type = IBV_QPT_RC, .send_cq = &cq, .recv_cq = &cq};
    /* Capacity boundaries and queue geometry belong to the resource tests.
     * This adapter forwards the whole cap structure and publishes it on success. */
    const struct {
        uint32_t send_sge, recv_sge, inline_bytes;
        bool shared;
    } cases[] = {{1, 0, 0, false}, {4, 0, 64, true}, {4, 3, 128, false}};
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        expected_srq = attr.srq = cases[i].shared ? &srq : NULL;
        expected_cap = (struct ibv_qp_cap){.max_send_wr = 10,
                                           .max_recv_wr = cases[i].recv_sge ? 65 : 0,
                                           .max_send_sge = cases[i].send_sge,
                                           .max_recv_sge = cases[i].recv_sge,
                                           .max_inline_data = cases[i].inline_bytes};
        attr.cap = expected_cap;
        returned_cap = expected_cap;
        returned_cap.max_send_wr = 32;
        returned_cap.max_recv_wr = cases[i].recv_sge ? 128 : 0;
        returned_cap.max_send_sge = cases[i].send_sge == 4 ? 8 : cases[i].send_sge;
        returned_cap.max_recv_sge = cases[i].recv_sge ? cases[i].recv_sge + 1 : 0;
        returned_cap.max_inline_data = cases[i].inline_bytes ? cases[i].inline_bytes + 12 : 0;
        unsigned int before = calls;
        CHECK(mlx_real_backend.create_qp(&r, &attr) == &qp && calls == before + 1);
        check_caps(&attr.cap, &returned_cap);
    }
    expected_cap.max_send_sge = expected_cap.max_recv_sge = expected_cap.max_inline_data = UINT32_MAX;
    attr.cap = expected_cap;
    create_error = EINVAL;
    unsigned int before = calls;
    CHECK(!mlx_real_backend.create_qp(&r, &attr) && errno == EINVAL && calls == before + 1);
    check_caps(&attr.cap, &expected_cap);
    create_error = 0;
    before = calls;
    CHECK(setenv("MLX5_QP_SIGNATURE", "0", 1) == 0);
    CHECK(!mlx_real_backend.create_qp(&r, &attr) && errno == EOPNOTSUPP && calls == before);
    CHECK(unsetenv("MLX5_QP_SIGNATURE") == 0);
    struct verbs_context vc = {.sz = sizeof(vc), .alloc_parent_domain = capture_parent};
    vc.context.abi_compat = __VERBS_ABI_IS_EXTENDED;
    r.context = &vc.context;
    r.parent = NULL;
    r.td = &td;
    expected_owner = &r;
    CHECK(mlx_real_backend.alloc_parent(&r, &base) == &parent && r.parent == &parent);
    CHECK(mlx_real_backend.supported && mlx_real_backend.create_srq == mlx_create_srq_nda);
    CHECK(mlx_real_backend.export_srq && mlx_real_backend.destroy_srq == mlx_destroy_srq_nda);
    puts("PASS: real backend registers parent/SRQ callbacks and forwards CQ/PD/SRQ and SGE/inline capacities "
         "with actual cap/error propagation; signatures rejected");
    return 0;
}
