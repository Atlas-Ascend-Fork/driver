/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
/* CPU-inaccessible queue addresses. The simulated ACL copy updates only a
 * Host shadow. Standard kernel commands are mocked; no hardware claim. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mlx5.h>
#include "adp_mlx_internal.h"

#define CHECK(x)                                                                    \
    do {                                                                            \
        if (!(x)) {                                                                 \
            fprintf(stderr, "%s:%d: %s errno=%d\n", __FILE__, __LINE__, #x, errno); \
            exit(1);                                                                \
        }                                                                           \
    } while (0)
#include "test_device_memory.h"

static unsigned int commands;
static unsigned int expected_entries;
static uint32_t expected_cq_flags, expected_cq_mask;
static int command_error;
static struct mlx5_device device;
static struct mlx5_context context;
static struct mlx5_pd base;
static struct mlx5_parent_domain parent;
static struct mlx5_bf nc_uar = {.page_id = 123};
static struct mlx_resource resource;

int ibv_cmd_create_cq_ex(struct ibv_context *ctx, const struct ibv_cq_init_attr_ex *attr, struct verbs_cq *vcq,
                         struct ibv_create_cq_ex *command, size_t command_size,
                         struct ib_uverbs_ex_create_cq_resp *response, size_t response_size, uint32_t flags)
{
    struct mlx5_create_cq_ex *cmd = container_of(command, struct mlx5_create_cq_ex, ibv_cmd);
    struct mlx5_create_cq_ex_resp *resp = container_of(response, struct mlx5_create_cq_ex_resp, ibv_resp);
    struct mlx5_cq *cq = container_of(vcq, struct mlx5_cq, verbs_cq);
    CHECK(ctx == resource.context && attr->parent_domain == resource.parent);
    CHECK(command_size == sizeof(*cmd) && response_size == sizeof(*resp));
    CHECK(flags == CREATE_CQ_CMD_FLAGS_TS_IGNORED_EX && (unsigned int)attr->cqe == expected_entries - 1);
    CHECK(attr->comp_mask == (expected_cq_mask | IBV_CQ_INIT_ATTR_MASK_PD));
    CHECK(attr->flags == expected_cq_flags);
    CHECK(attr->cq_context == &resource && !attr->channel && attr->comp_vector == 1);
    CHECK(cmd->drv_payload.buf_addr == (uintptr_t)cq->buf_a.buf);
    CHECK(cmd->drv_payload.db_addr == (uintptr_t)cq->dbrec && cmd->drv_payload.cqe_size == 64);
    CHECK(!(cmd->drv_payload.buf_addr & 4095) && !(cmd->drv_payload.db_addr & 4095));
    bool legacy_uar = context.nc_uar != NULL;
    CHECK(cmd->drv_payload.flags == (legacy_uar ? MLX5_IB_CREATE_CQ_FLAGS_UAR_PAGE_INDEX : 0));
    CHECK(cmd->drv_payload.uar_page_index == (legacy_uar ? nc_uar.page_id : 0));
    CHECK(vcq->cq.context == ctx && vcq->cq.cq_context == &resource);
    CHECK(!vcq->cq.comp_events_completed && !vcq->cq.async_events_completed);
    CHECK(pthread_mutex_trylock(&vcq->cq.mutex) == 0);
    CHECK(pthread_mutex_unlock(&vcq->cq.mutex) == 0);
    CHECK(pthread_spin_trylock(&cq->lock.lock) == 0);
    CHECK(pthread_spin_unlock(&cq->lock.lock) == 0);
    CHECK(cq->flags & MLX5_CQ_FLAGS_DV_OWNED);
    CHECK(cq->active_buf == &cq->buf_a && !cq->resize_buf && cq->custom_db);
    /* mlx5_ib pins the hardware ring length, not buf_a.length. Checking
     * both catches an allocation padded to 4 KiB with a sub-page ring. */
    size_t registered_bytes = ((size_t)attr->cqe + 1) * cmd->drv_payload.cqe_size;
    CHECK(registered_bytes >= 4096 && !(registered_bytes % 4096));
    CHECK(cq->buf_a.length == registered_bytes && cq->buf_a.type == MLX5_ALLOC_TYPE_CUSTOM);
    CHECK(cq->buf_a.mparent_domain == &parent && cq->parent_domain == resource.parent);
    CHECK(cq->buf_a.resource_type == MLX5DV_RES_TYPE_CQ && cq->buf_a.req_alignment == 4096);
    CHECK(atomic_load(&parent.mpd.refcount) == 1); /* No CQ ref before success. */
    unsigned char *ring = shadow(cmd->drv_payload.buf_addr, registered_bytes);
    for (size_t i = 0; i < registered_bytes; ++i)
        CHECK(ring[i] == (i % 64 == 63 ? 0xf0 : 0));
    unsigned char *db = shadow(cmd->drv_payload.db_addr, 4096);
    for (size_t i = 0; i < 4096; ++i)
        CHECK(!db[i]);
    ++commands;
    if (command_error)
        return command_error;
    vcq->cq.handle = 0x71; /* Kernel object ID is deliberately not the CQN. */
    vcq->cq.cqe = attr->cqe;
    resp->drv_payload.cqn = 0x92;
    return 0;
}

static void check_and_free_cq(struct ibv_cq *cq)
{
    struct mlx5_cq *mcq = to_mcq(cq);
    CHECK(cq->handle == 0x71 && (unsigned int)cq->cqe == expected_entries - 1);
    CHECK(mcq->cqn == 0x92 && mcq->cqe_sz == 64 && mcq->active_buf == &mcq->buf_a);
    CHECK(mcq->parent_domain == resource.parent && mcq->custom_db);
    CHECK(mcq->buf_a.type == MLX5_ALLOC_TYPE_CUSTOM && mcq->buf_a.mparent_domain == &parent);
    CHECK(mcq->buf_a.resource_type == MLX5DV_RES_TYPE_CQ);
    CHECK(mlx_contains(&resource, mcq->buf_a.buf, (size_t)expected_entries * 64, MLX5DV_RES_TYPE_CQ));
    CHECK(mlx_contains(&resource, mcq->dbrec, 4096, MLX5DV_RES_TYPE_DBR));
    CHECK(atomic_load(&parent.mpd.refcount) == 2);
    mlx_free(resource.parent, &resource, mcq->dbrec, MLX5DV_RES_TYPE_DBR);
    mlx_free(resource.parent, &resource, mcq->buf_a.buf, MLX5DV_RES_TYPE_CQ);
    pthread_cond_destroy(&cq->cond);
    pthread_mutex_destroy(&cq->mutex);
    mlx5_spinlock_destroy(&mcq->lock);
    atomic_fetch_sub(&parent.mpd.refcount, 1);
    free(mcq);
}

static void reset(bool with_uar)
{
    CHECK(!memory && !resource.allocations);
    allocs = copies = fail_alloc = fail_copy = commands = 0;
    command_error = 0;
    expected_entries = 128;
    expected_cq_flags = expected_cq_mask = 0;
    device.page_size = 4096;
    context.ibv_ctx.context.device = &device.verbs_dev.device;
    context.nc_uar = with_uar ? &nc_uar : NULL;
    context.cq_uar_reg = (void *)(uintptr_t)0x12345000;
    parent.mpd.mprotection_domain = &base;
    parent.mpd.ibv_pd.context = &context.ibv_ctx.context;
    atomic_store(&parent.mpd.refcount, 1);
    parent.alloc = mlx_alloc;
    parent.free = mlx_free;
    parent.pd_context = &resource;
    resource = (struct mlx_resource){.kind = MLX_CQ,
                                     .context = &context.ibv_ctx.context,
                                     .parent = &parent.mpd.ibv_pd,
                                     .ops = {.alloc = allocate, .free = release, .memcpy_s = copy}};
}

static struct ibv_cq_init_attr_ex attributes(void)
{
    return (struct ibv_cq_init_attr_ex){
        .cqe = 65, .cq_context = &resource, .comp_vector = 1, .wc_flags = IBV_WC_STANDARD_FLAGS};
}

static void test_page_geometry(void)
{
    static const struct {
        uint32_t requested;
        unsigned int entries;
    } cases[] = {
        {1, 64}, {16, 64}, {63, 64}, {64, 128}, {65, 128}, {127, 128}, {128, 256}, {1024, 2048},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        reset(false);
        expected_entries = cases[i].entries;
        struct ibv_cq_init_attr_ex attr = attributes();
        attr.cqe = cases[i].requested;
        struct ibv_cq *cq = mlx_create_cq_nda(&resource, &attr);
        CHECK(cq && commands == 1 && allocs == 2);
        CHECK(copies == expected_entries / 64 + 1);
        CHECK(attr.cqe == cases[i].requested && cq->cqe == (int)expected_entries - 1);
        CHECK(atomic_load(&parent.mpd.refcount) == 2);
        check_and_free_cq(cq);
        CHECK(!memory && !resource.allocations);
    }
}

static void test_creation_flags(void)
{
    const uint32_t flags[] = {0, IBV_CREATE_CQ_ATTR_IGNORE_OVERRUN};
    const uint32_t masks[] = {0, IBV_CQ_INIT_ATTR_MASK_FLAGS};
    for (size_t i = 0; i < sizeof(flags) / sizeof(flags[0]); ++i) {
        for (size_t j = 0; j < sizeof(masks) / sizeof(masks[0]); ++j) {
            reset(false);
            struct ibv_cq_init_attr_ex attr = attributes();
            attr.flags = expected_cq_flags = flags[i];
            attr.comp_mask = expected_cq_mask = masks[j];
            struct ibv_cq *cq = mlx_create_cq_nda(&resource, &attr);
            CHECK(cq && commands == 1);
            /* Preserve the caller's mask: libibverbs ignores flags without it. */
            CHECK(attr.flags == flags[i] && attr.comp_mask == masks[j]);
            check_and_free_cq(cq);
            CHECK(!memory && !resource.allocations);
        }
    }
    reset(false);
    struct ibv_cq_init_attr_ex attr = attributes();
    attr.flags = expected_cq_flags = IBV_CREATE_CQ_ATTR_IGNORE_OVERRUN;
    /* Unknown mask bits must reach libibverbs, which rejects them. */
    attr.comp_mask = expected_cq_mask = UINT32_MAX;
    command_error = EOPNOTSUPP;
    CHECK(!mlx_create_cq_nda(&resource, &attr) && errno == EOPNOTSUPP && commands == 1);
    CHECK(attr.comp_mask == UINT32_MAX);
    CHECK(!memory && !resource.allocations && atomic_load(&parent.mpd.refcount) == 1);
}

int main(void)
{
    test_page_geometry();
    test_creation_flags();
    /* No UAR, index zero, an ordinary index and the 16-bit boundary. */
    const uint32_t uar_indices[] = {0, 0, 123, UINT16_MAX};
    for (size_t i = 0; i < sizeof(uar_indices) / sizeof(uar_indices[0]); ++i) {
        nc_uar.page_id = uar_indices[i];
        reset(i != 0);
        struct ibv_cq_init_attr_ex attr = attributes();
        struct ibv_cq *cq = mlx_create_cq_nda(&resource, &attr);
        CHECK(cq && commands == 1 && allocs == 2 && copies == 3 && attr.cqe == 65);
        CHECK(atomic_load(&parent.mpd.refcount) == 2);
        check_and_free_cq(cq);
        CHECK(!memory && !resource.allocations && atomic_load(&parent.mpd.refcount) == 1);
    }
    /* Reject unrepresentable indices before allocating or issuing a command. */
    const uint32_t unsupported_indices[] = {UINT16_MAX + 1u, UINT32_MAX};
    for (size_t i = 0; i < sizeof(unsupported_indices) / sizeof(unsupported_indices[0]); ++i) {
        reset(true);
        nc_uar.page_id = unsupported_indices[i];
        struct ibv_cq_init_attr_ex attr = attributes();
        CHECK(!mlx_create_cq_nda(&resource, &attr) && errno == EOPNOTSUPP);
        CHECK(!allocs && !copies && !commands && !memory && !resource.allocations);
        CHECK(atomic_load(&parent.mpd.refcount) == 1 && attr.cqe == 65);
    }
    const uint32_t failure_requests[] = {16, 65};
    for (size_t i = 0; i < sizeof(failure_requests) / sizeof(failure_requests[0]); ++i) {
        unsigned int copy_failures = i == 0 ? 2 : 3;
        for (unsigned int failure = 1; failure <= copy_failures + 3; ++failure) {
            reset(false);
            expected_entries = i == 0 ? 64 : 128;
            if (failure <= 2)
                fail_alloc = failure;
            else if (failure <= copy_failures + 2)
                fail_copy = failure - 2;
            else
                command_error = EFAULT;
            struct ibv_cq_init_attr_ex attr = attributes();
            attr.cqe = failure_requests[i];
            CHECK(!mlx_create_cq_nda(&resource, &attr));
            CHECK(errno == (failure <= 2 ? ENOMEM : failure <= copy_failures + 2 ? EIO : EFAULT));
            CHECK(attr.cqe == failure_requests[i]);
            CHECK(!memory && !resource.allocations && atomic_load(&parent.mpd.refcount) == 1);
            CHECK(commands == (failure == copy_failures + 3));
        }
    }
    reset(false);
    struct ibv_cq_init_attr_ex attr = attributes();
    /* Public attribute rejection is covered through the registered callbacks;
     * the internal constructor still checks the runtime device-page granule. */
    device.page_size = 32;
    CHECK(!mlx_create_cq_nda(&resource, &attr) && errno == EINVAL && !allocs);
    device.page_size = 4096;
    puts("PASS: CQ sizes with page-sized registration, device-only CQ/DBR, UAR bounds, "
         "parent refs, creation flags and failure rollbacks");
    return 0;
}
