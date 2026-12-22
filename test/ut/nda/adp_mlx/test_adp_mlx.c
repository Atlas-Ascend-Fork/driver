/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
/* Device pointers are PROT_NONE. Any accidental CPU access crashes the test. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <pthread.h>
#include "adp_mlx_internal.h"
#include "test_backend.h"
#include "adp_mlx_test.h"

#define CHECK(x)                                                                      \
    do {                                                                              \
        if (!(x)) {                                                                   \
            fprintf(stderr, "%s:%d: %s (errno=%d)\n", __FILE__, __LINE__, #x, errno); \
            exit(1);                                                                  \
        }                                                                             \
    } while (0)
#include "test_device_memory.h"
static const struct verbs_device_extend_ops *registered;
void verbs_register_driver_extend(const struct verbs_device_extend_ops *ops)
{
    CHECK(ops && ops->free_context);
    registered = ops;
}

enum fail_point {
    NONE,
    PD,
    TD,
    PARENT,
    CREATE_CQ,
    CREATE_QP,
    EXPORT_CQ,
    EXPORT_QP,
    CREATE_SRQ,
    EXPORT_SRQ,
    DESTROY_SRQ,
    MAP,
    UNMAP,
    DESTROY_CQ,
    DESTROY_QP,
    DEALLOC_PD,
    DEALLOC_TD
};
static enum fail_point fail;
static unsigned int live_mem, live_pd, live_td, live_srq, live_cq, live_qp, live_map, tests;
static bool bad_layout, bad_map, reenter_unmap, map_failed;
static unsigned int transient_destroy_failures;
static uint32_t requested_send_sge, returned_send_sge, requested_recv_sge;
static int qp_create_error, cq_create_error;
static uint64_t requested_wc_flags;
static uint32_t requested_cq_flags, requested_cq_mask;
static uint32_t requested_send_wr, requested_recv_wr;
static uint32_t requested_inline, qp_sq_blocks = 1;
static int64_t returned_inline = -1;
static unsigned int bad_qp_page;
static unsigned int bad_rq_layout;
static int device_query_error;
static const uint32_t device_flags = UINT32_C(0x81234567);
static struct ibv_cq_extend *reentrant_cq;
static pthread_mutex_t block_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t block_cond = PTHREAD_COND_INITIALIZER;
static bool block_unmap, entered_unmap, allow_unmap;
static struct ibv_context context;
static struct ibv_pd application_pd = {.context = &context};
static unsigned int udp_calls;
static struct ibv_qp *udp_qp;
static uint16_t udp_port;
static int udp_result, udp_error;

int mlx5dv_modify_qp_udp_sport(struct ibv_qp *qp, uint16_t port)
{
    ++udp_calls;
    udp_qp = qp;
    udp_port = port;
    errno = udp_error;
    return udp_result;
}

static bool check_creating_close;
static void *allocate_tracked(size_t size)
{
    if (check_creating_close) {
        CHECK(mlx_close_resources(&context) == EBUSY);
        check_creating_close = false;
    }
    void *ptr = allocate(size);
    if (ptr)
        ++live_mem;
    return ptr;
}
static void release_tracked(void *ptr)
{
    release(ptr);
    --live_mem;
}
static uintptr_t bf_reg = 0x100800;
static struct {
    void *addr;
    struct doorbell_map_desc desc;
} mappings[8];

static size_t mapping_slot(void *addr)
{
    for (size_t i = 0; i < sizeof(mappings) / sizeof(mappings[0]); ++i) {
        if (mappings[i].addr == addr)
            return i;
    }
    CHECK(0 && "unknown doorbell mapping or no free slot");
    return 0;
}

static void *map_db(struct doorbell_map_desc *desc)
{
    if (map_failed)
        return MAP_FAILED;
    if (fail == MAP)
        return NULL;
    CHECK(desc->type == DB_MAP_MODE_HOST_VA && !(desc->hva & 4095) && !(desc->size & 4095));
    pthread_mutex_lock(&block_lock);
    size_t slot = mapping_slot(NULL);
    void *addr = (void *)(uintptr_t)(0x800000 + slot * 0x10000 + (bad_map ? 1 : 0));
    mappings[slot].addr = addr;
    mappings[slot].desc = *desc;
    ++live_map;
    pthread_mutex_unlock(&block_lock);
    desc->hva = 0; /* Provider must preserve original descriptor. */
    return addr;
}
static int unmap_db(void *ptr, struct doorbell_map_desc *desc)
{
    pthread_mutex_lock(&block_lock);
    if (block_unmap) {
        entered_unmap = true;
        pthread_cond_broadcast(&block_cond);
        while (!allow_unmap)
            pthread_cond_wait(&block_cond, &block_lock);
    }
    CHECK(ptr);
    size_t slot = mapping_slot(ptr);
    const struct doorbell_map_desc *saved = &mappings[slot].desc;
    CHECK(desc->hva == saved->hva && desc->size == saved->size && desc->type == saved->type &&
          desc->resv == saved->resv);
    pthread_mutex_unlock(&block_lock);
    if (reenter_unmap) {
        struct ibv_device_attr_extend attr;
        CHECK(mlx_query_device(&context, &attr) == 0); /* No registry lock held. */
    }
    if (reentrant_cq) {
        CHECK(mlx_destroy_cq(reentrant_cq) == EBUSY);     /* Reserved by outer destroy. */
        CHECK(adp_mlx_reap_resources(&context) == EBUSY); /* Outer reap owns the snapshot. */
    }
    if (fail == UNMAP)
        return 1;
    pthread_mutex_lock(&block_lock);
    CHECK(live_map > 0 && mappings[slot].addr == ptr);
    mappings[slot].addr = NULL;
    --live_map;
    pthread_mutex_unlock(&block_lock);
    return 0;
}
static struct ibv_extend_ops callbacks = {
    .alloc = allocate_tracked, .free = release_tracked, .memcpy_s = copy, .db_mmap = map_db, .db_unmap = unmap_db};
static bool supported(struct ibv_context *ctx)
{
    return ctx == &context;
}
static int query_device(struct ibv_context *ctx, struct ibv_device_attr_extend *attr)
{
    CHECK(ctx == &context);
    attr->ext_cap = IBV_EXTEND_DEV_NDA;
    attr->resv[0] = device_flags;
    return device_query_error; /* May leave partial output; the entry must clear it. */
}
struct fake_pd {
    struct ibv_pd ib;
    struct mlx_resource *r;
};
static struct ibv_pd *alloc_pd(struct ibv_context *ctx)
{
    if (fail == PD) {
        errno = ENOMEM;
        return NULL;
    }
    struct fake_pd *pd = calloc(1, sizeof(*pd));
    CHECK(pd);
    pd->ib.context = ctx;
    ++live_pd;
    return &pd->ib;
}
static struct ibv_td *alloc_td(struct ibv_context *ctx)
{
    if (fail == TD) {
        errno = ENOMEM;
        return NULL;
    }
    struct ibv_td *td = calloc(1, sizeof(*td));
    CHECK(td);
    td->context = ctx;
    ++live_td;
    return td;
}
static struct ibv_pd *alloc_parent(struct mlx_resource *r, struct ibv_pd *base)
{
    CHECK(base->context == r->context);
    if (fail == PARENT) {
        errno = ENOMEM;
        return NULL;
    }
    struct fake_pd *pd = calloc(1, sizeof(*pd));
    CHECK(pd);
    pd->ib.context = r->context;
    pd->r = r;
    r->parent = &pd->ib;
    ++live_pd;
    return &pd->ib;
}
static int dealloc_pd(struct ibv_pd *pd)
{
    if (fail == DEALLOC_PD)
        return EBUSY;
    CHECK(live_pd);
    free(pd);
    --live_pd;
    return 0;
}
static int dealloc_td(struct ibv_td *td)
{
    if (fail == DEALLOC_TD)
        return EBUSY;
    CHECK(live_td);
    free(td);
    --live_td;
    return 0;
}
static uint32_t round2(uint64_t n)
{
    CHECK(n <= (UINT64_C(1) << 31)); /* Reject unrepresentable rounding before doubling. */
    uint32_t v = 1;
    while (v < n)
        v *= 2;
    return v;
}
struct fake_cq {
    struct ibv_cq ib;
    struct mlx_resource *r;
    struct mlx5dv_cq dv;
};
struct fake_qp {
    struct ibv_qp ib;
    struct mlx_resource *r;
    struct mlx5dv_qp dv;
};
static struct ibv_cq *create_cq(struct mlx_resource *r, struct ibv_cq_init_attr_ex *attr)
{
    requested_wc_flags = attr->wc_flags;
    requested_cq_flags = attr->flags;
    requested_cq_mask = attr->comp_mask;
    struct fake_cq *cq = calloc(1, sizeof(*cq));
    CHECK(cq);
    uint32_t count = round2((uint64_t)(uint32_t)attr->cqe + 1);
    if (count < 64)
        count = 64;
    size_t bytes = ((size_t)count * 64 + 4095) & ~(size_t)4095;
    cq->dv.buf = mlx_alloc(r->parent, r, bytes, 4096, MLX5DV_RES_TYPE_CQ);
    if (!cq->dv.buf)
        goto error;
    cq->dv.dbrec = mlx_alloc(r->parent, r, ADP_MLX_NPU_PAGE_SIZE, ADP_MLX_NPU_PAGE_SIZE, MLX5DV_RES_TYPE_DBR);
    if (!cq->dv.dbrec)
        goto error;
    if (fail == CREATE_CQ || cq_create_error) {
        errno = cq_create_error ? cq_create_error : EIO;
        goto error;
    }
    cq->r = r;
    cq->ib.context = r->context;
    cq->ib.cq_context = attr->cq_context;
    cq->ib.cqe = (int)count - 1;
    cq->dv.cqe_cnt = count;
    cq->dv.cqe_size = 64;
    cq->dv.cqn = 123;
    ++live_cq;
    return &cq->ib;
error:
    mlx_release_memory(r);
    free(cq);
    return NULL;
}
static struct ibv_qp *create_qp(struct mlx_resource *r, struct ibv_qp_init_attr *attr)
{
    requested_send_sge = attr->cap.max_send_sge;
    requested_send_wr = attr->cap.max_send_wr;
    requested_recv_wr = attr->cap.max_recv_wr;
    requested_recv_sge = attr->cap.max_recv_sge;
    requested_inline = attr->cap.max_inline_data;
    if (qp_create_error) {
        errno = qp_create_error;
        return NULL;
    }
    struct fake_qp *qp = calloc(1, sizeof(*qp));
    CHECK(qp);
    uint32_t sq = round2((uint64_t)attr->cap.max_send_wr * qp_sq_blocks);
    uint32_t rq = attr->cap.max_recv_wr ? round2(attr->cap.max_recv_wr) : 0;
    /* Synthetic backend geometry, not a replica of libmlx5's sizing rules.
     * Inline tests use multiple WQEBBs per WR; exported stride stays 64. */
    uint32_t rq_stride = rq && attr->cap.max_recv_sge ? round2((uint64_t)attr->cap.max_recv_sge * 16) : 16;
    size_t bytes = (size_t)sq * 64 + (size_t)rq * rq_stride;
    CHECK(!(bytes % 4096));
    qp->dv.sq.buf = mlx_alloc(r->parent, r, bytes, 64, MLX5DV_RES_TYPE_QP);
    if (!qp->dv.sq.buf)
        goto error;
    qp->dv.dbrec = mlx_alloc(r->parent, r, 8, 8, MLX5DV_RES_TYPE_DBR);
    if (!qp->dv.dbrec)
        goto error;
    if (fail == CREATE_QP) {
        errno = EIO;
        goto error;
    }
    qp->dv.sq.wqe_cnt = sq;
    qp->dv.sq.stride = 64;
    qp->dv.rq.buf = (void *)((uintptr_t)qp->dv.sq.buf + (size_t)sq * 64);
    qp->dv.rq.wqe_cnt = rq;
    qp->dv.rq.stride = rq_stride;
    qp->dv.bf.reg = (void *)bf_reg;
    qp->dv.bf.size = 256;
    CHECK(!((uintptr_t)qp->dv.sq.buf & 4095) && !((uintptr_t)qp->dv.dbrec & 4095));
    CHECK(mlx_contains(r, qp->dv.dbrec, 4096, MLX5DV_RES_TYPE_DBR));
    unsigned char *db_page = shadow((uintptr_t)qp->dv.dbrec, 4096);
    for (size_t i = 0; i < 4096; ++i)
        CHECK(!db_page[i]);
    qp->r = r;
    qp->ib.context = r->context;
    qp->ib.pd = r->parent;
    qp->ib.qp_num = 77;
    qp->ib.send_cq = attr->send_cq;
    qp->ib.recv_cq = attr->recv_cq;
    qp->ib.qp_context = attr->qp_context;
    qp->ib.srq = attr->srq;
    qp->ib.qp_type = attr->qp_type;
    attr->cap.max_send_wr = sq / qp_sq_blocks;
    attr->cap.max_recv_wr = rq;
    if (rq)
        attr->cap.max_recv_sge = rq_stride / 16;
    if (bad_rq_layout == 1)
        attr->cap.max_recv_sge = requested_recv_sge - 1;
    if (bad_rq_layout == 2)
        attr->cap.max_recv_sge = rq_stride / 16 + 1;
    if (bad_rq_layout == 3)
        attr->cap.max_recv_wr = 1;
    if (bad_rq_layout == 4)
        attr->cap.max_recv_wr = qp->dv.rq.wqe_cnt = 0;
    if (bad_rq_layout == 7)
        attr->cap.max_recv_wr = rq / 2;
    if (returned_send_sge)
        attr->cap.max_send_sge = returned_send_sge;
    if (returned_inline >= 0)
        attr->cap.max_inline_data = (uint32_t)returned_inline;
    ++live_qp;
    return &qp->ib;
error:
    mlx_release_memory(r);
    free(qp);
    return NULL;
}
static int export_cq(struct ibv_cq *ib, struct mlx5dv_cq *dv)
{
    if (fail == EXPORT_CQ)
        return EIO;
    *dv = ((struct fake_cq *)ib)->dv;
    if (bad_layout)
        dv->cqe_size = 128;
    return 0;
}
static int export_qp(struct ibv_qp *ib, struct mlx5dv_qp *dv)
{
    if (fail == EXPORT_QP)
        return EIO;
    *dv = ((struct fake_qp *)ib)->dv;
    if (bad_qp_page == 1)
        dv->sq.wqe_cnt = 65; /* Above requested 64, but not page sized. */
    if (bad_qp_page == 2)
        dv->rq.wqe_cnt = 257;
    if (bad_qp_page == 3)
        dv->sq.buf = (char *)dv->sq.buf + 64;
    if (bad_qp_page == 4)
        dv->rq.buf = (char *)dv->rq.buf + 16;
    if (bad_qp_page == 5)
        dv->dbrec += 2;
    if (bad_rq_layout == 5)
        dv->rq.stride = 48; /* Not a power of two. */
    if (bad_rq_layout == 6)
        dv->rq.stride = 8; /* Smaller than one data segment. */
    if (bad_rq_layout == 7)
        dv->rq.wqe_cnt /= 2; /* 2 KiB, although allocation spans 4 KiB. */
    if (bad_rq_layout == 8)
        dv->rq.stride *= 2; /* Page sized, but beyond allocated range. */
    if (bad_layout)
        dv->sq.buf = (void *)1;
    return 0;
}
static int destroy_cq(struct ibv_cq *ib)
{
    if (fail == DESTROY_CQ)
        return EBUSY;
    struct fake_cq *cq = (struct fake_cq *)ib;
    CHECK(live_cq);
    --live_cq;
    mlx_release_memory(cq->r);
    free(cq);
    return 0;
}
static int destroy_qp(struct ibv_qp *ib)
{
    if (transient_destroy_failures) {
        --transient_destroy_failures;
        return EAGAIN;
    }
    if (fail == DESTROY_QP)
        return EBUSY;
    struct fake_qp *qp = (struct fake_qp *)ib;
    CHECK(live_qp && !qp->r->db_mapping);
    --live_qp;
    mlx_release_memory(qp->r);
    free(qp);
    return 0;
}
struct fake_srq {
    struct ibv_srq ib;
    struct mlx_resource *owner;
    struct mlx5dv_srq dv;
};

static struct ibv_srq *create_srq(struct ibv_pd *pd, struct ibv_srq_init_attr *attr)
{
    struct fake_srq *srq = calloc(1, sizeof(*srq));
    CHECK(srq);
    struct mlx_resource *owner = ((struct fake_pd *)pd)->r;
    uint32_t slots = round2((uint64_t)attr->attr.max_wr + 1);
    uint32_t stride = round2(UINT64_C(16) + (uint64_t)attr->attr.max_sge * 16);
    if (stride < ADP_MLX_SRQ_STRIDE)
        stride = ADP_MLX_SRQ_STRIDE;
    if (slots < ADP_MLX_NPU_PAGE_SIZE / stride)
        slots = ADP_MLX_NPU_PAGE_SIZE / stride;
    owner->srq_entries = slots;
    owner->srq_stride = stride;
    srq->dv.buf = mlx_alloc(pd, owner, (size_t)slots * stride, stride > 4096 ? stride : 4096, MLX5DV_RES_TYPE_SRQ);
    if (!srq->dv.buf)
        goto fail;
    srq->dv.dbrec = mlx_alloc(pd, owner, ADP_MLX_NPU_PAGE_SIZE, ADP_MLX_NPU_PAGE_SIZE, MLX5DV_RES_TYPE_DBR);
    if (!srq->dv.dbrec)
        goto fail;
    if (fail == CREATE_SRQ) {
        errno = EIO;
        goto fail;
    }
    srq->ib.pd = pd;
    srq->ib.context = pd->context;
    srq->ib.srq_context = attr->srq_context;
    srq->owner = owner;
    srq->dv.stride = stride;
    srq->dv.tail = slots - 1;
    srq->dv.srqn = 571;
    srq->dv.comp_mask = MLX5DV_SRQ_MASK_SRQN;
    attr->attr.max_wr = srq->dv.tail;
    attr->attr.max_sge = (stride - 16) / 16;
    ++live_srq;
    return &srq->ib;
fail:
    mlx_release_memory(owner);
    free(srq);
    return NULL;
}

static int export_srq(struct ibv_srq *srq, struct mlx5dv_srq *dv)
{
    if (fail == EXPORT_SRQ)
        return EIO;
    CHECK(dv->comp_mask == MLX5DV_SRQ_MASK_SRQN);
    *dv = ((struct fake_srq *)srq)->dv;
    if (bad_layout)
        dv->tail++;
    return 0;
}

static int destroy_srq(struct ibv_srq *ib)
{
    if (fail == DESTROY_SRQ)
        return EBUSY;
    struct fake_srq *srq = (struct fake_srq *)ib;
    CHECK(live_srq && !srq->owner->refs);
    --live_srq;
    mlx_release_memory(srq->owner);
    free(srq);
    return 0;
}

static const struct mlx_backend mock = {.supported = supported,
                                        .query_device = query_device,
                                        .alloc_pd = alloc_pd,
                                        .alloc_td = alloc_td,
                                        .alloc_parent = alloc_parent,
                                        .dealloc_pd = dealloc_pd,
                                        .dealloc_td = dealloc_td,
                                        .create_srq = create_srq,
                                        .export_srq = export_srq,
                                        .destroy_srq = destroy_srq,
                                        .create_cq = create_cq,
                                        .create_qp = create_qp,
                                        .export_cq = export_cq,
                                        .export_qp = export_qp,
                                        .destroy_cq = destroy_cq,
                                        .destroy_qp = destroy_qp};
static struct ibv_cq_init_attr_extend cq_attr(void)
{
    struct ibv_cq_init_attr_extend a = {0};
    a.attr.cqe = 15;
    a.ops = &callbacks;
    a.attr.cq_context = (void *)0x5678;
    return a;
}
static struct ibv_cq_extend *create_test_cq(void)
{
    struct ibv_cq_init_attr_extend attr = cq_attr();
    struct ibv_cq_extend *cq = mlx_create_cq(&context, &attr);
    CHECK(cq);
    return cq;
}

static struct ibv_qp_init_attr_extend qp_attr(struct ibv_cq_extend *cq)
{
    struct ibv_qp_init_attr_extend a = {0};
    a.pd = &application_pd;
    a.ops = &callbacks;
    a.attr.qp_type = IBV_QPT_RC;
    a.attr.send_cq = a.attr.recv_cq = cq->cq;
    a.attr.cap = (struct ibv_qp_cap){.max_send_wr = 16, .max_recv_wr = 8, .max_send_sge = 1, .max_recv_sge = 1};
    a.attr.qp_context = (void *)0x1234;
    return a;
}
static void clean(void)
{
    CHECK(!live_mem && !live_pd && !live_td && !live_qp && !live_cq && !live_srq && !live_map && !memory);
    fail = NONE;
    fail_alloc = fail_copy = 0;
    allocs = copies = 0;
    bad_layout = bad_map = reenter_unmap = map_failed = false;
    requested_send_sge = returned_send_sge = 0;
    requested_recv_sge = bad_rq_layout = 0;
    qp_create_error = cq_create_error = device_query_error = 0;
    requested_cq_flags = requested_cq_mask = 0;
    requested_send_wr = requested_recv_wr = bad_qp_page = 0;
    requested_inline = 0;
    qp_sq_blocks = 1;
    returned_inline = -1;
    ++tests;
}
static void test_normal(void)
{
    struct ibv_cq_init_attr_extend ca = cq_attr();
    struct ibv_cq_extend *cq = mlx_create_cq(&context, &ca);
    CHECK(cq);
    CHECK(cq->cq->cq_context == ca.attr.cq_context && cq->cq_info.qbuf.entry_cnt == 64);
    CHECK(cq->cq->cqe == 63 && cq->resv[4] == 63 && ca.attr.cqe == 15);
    unsigned char *data = shadow(cq->cq_info.qbuf.base, 4096);
    for (size_t i = 0; i < 4096; ++i)
        CHECK(data[i] == (i % 64 == 63 ? 0xf0 : 0));
    uint32_t cqn = 0;
    CHECK(adp_mlx_get_cqn(cq, &cqn) == 0 && cqn == 123);
    struct ibv_qp_init_attr_extend qa = qp_attr(cq);
    struct ibv_qp_extend *qp = mlx_create_qp(&context, &qa);
    CHECK(qp);
    CHECK(qp->qp->qp_context == qa.attr.qp_context && qp->sq_info.dbr_pi_va.iov_len == 4);
    CHECK(qp->sq_info.db_hw_va.iov_base == (void *)0x800800 && qp->sq_info.db_hw_va.iov_len == 264);
    struct adp_mlx_qp_layout layout;
    CHECK(adp_mlx_get_qp_layout(qp, &layout) == 0 && layout.bf_stride == 256);
    CHECK(mlx_destroy_cq(cq) == EBUSY);
    reenter_unmap = true;
    CHECK(mlx_destroy_qp(qp) == 0 && mlx_destroy_cq(cq) == 0);
    clean();
}
static void test_create_failures(void)
{
    enum fail_point cq_failures[] = {PD, PARENT, CREATE_CQ, EXPORT_CQ};
    for (size_t i = 0; i < sizeof(cq_failures) / sizeof(cq_failures[0]); ++i) {
        fail = cq_failures[i];
        struct ibv_cq_init_attr_extend ca = cq_attr();
        CHECK(!mlx_create_cq(&context, &ca));
        clean();
    }
    enum fail_point qp_failures[] = {TD, PARENT, CREATE_QP, EXPORT_QP, MAP};
    for (size_t i = 0; i < sizeof(qp_failures) / sizeof(qp_failures[0]); ++i) {
        struct ibv_cq_extend *cq = create_test_cq();
        struct ibv_qp_init_attr_extend qa = qp_attr(cq);
        fail = qp_failures[i];
        CHECK(!mlx_create_qp(&context, &qa));
        CHECK(live_qp == 0 && live_td == 0 && live_mem == 2);
        fail = NONE;
        CHECK(mlx_destroy_cq(cq) == 0);
        clean();
    }
    for (unsigned int i = 1; i <= 2; ++i) {
        struct ibv_cq_init_attr_extend ca = cq_attr();
        fail_alloc = i;
        CHECK(!mlx_create_cq(&context, &ca));
        clean();
        fail_copy = i;
        CHECK(!mlx_create_cq(&context, &ca));
        clean();
        struct ibv_cq_extend *cq = mlx_create_cq(&context, &ca);
        CHECK(cq);
        struct ibv_qp_init_attr_extend qa = qp_attr(cq);
        fail_alloc = allocs + i;
        CHECK(!mlx_create_qp(&context, &qa));
        fail_alloc = 0;
        CHECK(mlx_destroy_cq(cq) == 0);
        clean();
    }
}
static void test_retry(void)
{
    enum fail_point failures[] = {UNMAP, DESTROY_QP, DEALLOC_PD, DEALLOC_TD};
    for (size_t i = 0; i < sizeof(failures) / sizeof(failures[0]); ++i) {
        struct ibv_cq_extend *cq = create_test_cq();
        struct ibv_qp_init_attr_extend qa = qp_attr(cq);
        struct ibv_qp_extend *qp = mlx_create_qp(&context, &qa);
        CHECK(qp);
        fail = failures[i];
        CHECK(mlx_destroy_qp(qp) != 0);
        if (fail == UNMAP || fail == DESTROY_QP)
            CHECK(live_mem == 4 && live_qp == 1 && mlx_destroy_cq(cq) == EBUSY);
        if (fail == DESTROY_QP)
            CHECK(qp->sq_info.db_hw_va.iov_base == NULL);
        fail = NONE;
        CHECK(mlx_destroy_qp(qp) == 0 && mlx_destroy_cq(cq) == 0);
        clean();
    }
    struct ibv_cq_init_attr_extend ca = cq_attr();
    struct ibv_cq_extend *cq = mlx_create_cq(&context, &ca);
    CHECK(cq);
    fail = DESTROY_CQ;
    CHECK(mlx_destroy_cq(cq) == EBUSY && live_mem == 2);
    fail = NONE;
    CHECK(mlx_destroy_cq(cq) == 0);
    clean();
    /* Bad layout + failed destruction leaves a recoverable orphan. */
    cq = mlx_create_cq(&context, &ca);
    CHECK(cq);
    struct ibv_qp_init_attr_extend qa = qp_attr(cq);
    bad_layout = true;
    fail = DESTROY_QP;
    CHECK(!mlx_create_qp(&context, &qa));
    CHECK(live_qp == 1 && mlx_destroy_cq(cq) == EBUSY && adp_mlx_reap_resources(&context) == EBUSY);
    fail = NONE;
    bad_layout = false;
    CHECK(adp_mlx_reap_resources(&context) == 0);
    CHECK(mlx_destroy_cq(cq) == 0);
    clean();
    bad_layout = true;
    fail = DESTROY_CQ;
    CHECK(!mlx_create_cq(&context, &ca) && live_cq == 1);
    fail = NONE;
    bad_layout = false;
    CHECK(adp_mlx_reap_resources(&context) == 0);
    clean();
}
static void test_validation(void)
{
    struct ibv_cq_init_attr_extend ca = cq_attr();
    bad_layout = true;
    CHECK(!mlx_create_cq(&context, &ca) && errno == EPROTO);
    bad_layout = false;
    struct ibv_cq_extend *cq = mlx_create_cq(&context, &ca);
    CHECK(cq);
    struct ibv_qp_init_attr_extend qa = qp_attr(cq);
    qa.qp_cap_flag = 1;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EOPNOTSUPP);
    qa = qp_attr(cq);
    struct ibv_cq foreign = {.context = &context};
    qa.attr.send_cq = &foreign;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EINVAL);
    qa = qp_attr(cq);
    bad_map = true;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EPROTO);
    bad_map = false;
    map_failed = true;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EIO && live_map == 0);
    map_failed = false;
    CHECK(mlx_destroy_cq(cq) == 0);
    CHECK(mlx_destroy_cq((void *)1) == EINVAL);
    clean();
}
static void test_query_error_output(void)
{
    /* The mock writes public output before returning an error. Verify that
     * the entry clears partial results for either error-sign convention. */
    struct ibv_device_attr_extend attr;
    const int errors[] = {EIO, -EIO};
    for (size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); ++i) {
        device_query_error = errors[i];
        memset(&attr, 0xa5, sizeof(attr));
        CHECK(mlx_query_device(&context, &attr) == errors[i]);
        struct ibv_device_attr_extend zero = {0};
        CHECK(!memcmp(&attr, &zero, sizeof(attr)));
    }
    device_query_error = 0;
    clean();
}

static void test_send_sge_capacity(void)
{
    struct ibv_cq_extend *cq = create_test_cq();
    struct ibv_qp_init_attr_extend qa = qp_attr(cq);
    unsigned int allocations = allocs;
    qa.attr.cap.max_send_sge = 0;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EINVAL);
    CHECK(!requested_send_sge && allocs == allocations);

    /* Capacity negotiation only: this mock does not encode multi-SGE WQEs. */
    const uint32_t requests[] = {1, 2, 4, 16};
    for (size_t i = 0; i < sizeof(requests) / sizeof(requests[0]); ++i) {
        qa = qp_attr(cq);
        qa.attr.cap.max_send_sge = requests[i];
        struct ibv_qp_extend *qp = mlx_create_qp(&context, &qa);
        CHECK(qp && requested_send_sge == requests[i]);
        CHECK(qa.attr.cap.max_send_sge == requests[i]);
        CHECK(mlx_destroy_qp(qp) == 0);
    }

    /* The caller must receive the backend's actual capacity, not its request. */
    qa = qp_attr(cq);
    qa.attr.cap.max_send_sge = 4;
    returned_send_sge = 8;
    struct ibv_qp_extend *qp = mlx_create_qp(&context, &qa);
    CHECK(qp && requested_send_sge == 4 && qa.attr.cap.max_send_sge == 8);
    CHECK(mlx_destroy_qp(qp) == 0);
    returned_send_sge = 0;

    /* Let the backend reject an excessive request; release TD/parent/CQ refs. */
    qa = qp_attr(cq);
    qa.attr.cap.max_send_sge = UINT32_MAX;
    qp_create_error = EINVAL;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EINVAL);
    CHECK(requested_send_sge == UINT32_MAX && qa.attr.cap.max_send_sge == UINT32_MAX);
    qp_create_error = 0;

    CHECK(mlx_destroy_cq(cq) == 0);
    clean();
}

static void test_inline_capacity(void)
{
    struct ibv_cq_extend *cq = create_test_cq();
    unsigned int cq_pd = live_pd, cq_td = live_td;
    const uint32_t requests[] = {0, 16, 64, 128, 256};
    for (size_t i = 0; i < sizeof(requests) / sizeof(requests[0]); ++i) {
        struct ibv_qp_init_attr_extend qa = qp_attr(cq);
        qa.attr.cap.max_inline_data = requests[i];
        qa.attr.cap.max_send_sge = 4;
        qa.attr.cap.max_recv_sge = 4;
        qp_sq_blocks = requests[i] ? 4 : 1;
        returned_inline = requests[i] + 12; /* Rounded-up actual capacity. */
        struct ibv_qp_extend *qp = mlx_create_qp(&context, &qa);
        CHECK(qp && requested_inline == requests[i]);
        CHECK(qa.attr.cap.max_inline_data == (uint32_t)returned_inline);
        CHECK(qp->sq_info.qbuf.entry_size == 64);
        CHECK(qp->sq_info.qbuf.entry_cnt == qa.attr.cap.max_send_wr * qp_sq_blocks);
        CHECK(!((uint64_t)qp->sq_info.qbuf.entry_cnt * qp->sq_info.qbuf.entry_size % 4096));
        CHECK(((uintptr_t)qp->sq_info.dbr_pi_va.iov_base & 4095) == 4);
        CHECK(mlx_destroy_qp(qp) == 0);
    }

    /* Backend rejection preserves errno and the caller's request. */
    struct ibv_qp_init_attr_extend qa = qp_attr(cq);
    qa.attr.cap.max_inline_data = UINT32_MAX;
    qp_create_error = EINVAL;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EINVAL);
    CHECK(requested_inline == UINT32_MAX && qa.attr.cap.max_inline_data == UINT32_MAX);
    qp_create_error = 0;

    /* A successful backend must not silently reduce the promised capacity. */
    qa = qp_attr(cq);
    qa.attr.cap.max_inline_data = 64;
    returned_inline = 63;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EPROTO);
    CHECK(qa.attr.cap.max_inline_data == 64 && !live_qp && live_pd == cq_pd && live_td == cq_td && !live_map);
    CHECK(live_mem == 2); /* Only the CQ remains. */

    returned_inline = 64;
    fail = CREATE_QP; /* Failure after SQ/DBR allocation must roll back. */
    CHECK(!mlx_create_qp(&context, &qa) && errno == EIO);
    CHECK(live_mem == 2 && !live_qp && live_pd == cq_pd && live_td == cq_td);
    fail = NONE;
    CHECK(mlx_destroy_cq(cq) == 0);
    clean();
}

static void test_qp_page_geometry(void)
{
    struct ibv_cq_extend *cq = create_test_cq();
    static const struct {
        uint32_t send_wr, recv_wr, send_sge, submitted_send, submitted_recv;
    } cases[] = {
        {1, 1, 1, 64, 256},    {16, 16, 1, 64, 256},    {63, 255, 4, 64, 256}, {64, 256, 2, 64, 256},
        {65, 257, 4, 65, 257}, {128, 512, 1, 128, 512}, {1, 0, 1, 64, 0},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        struct ibv_qp_init_attr_extend qa = qp_attr(cq);
        qa.attr.cap.max_send_wr = cases[i].send_wr;
        qa.attr.cap.max_recv_wr = cases[i].recv_wr;
        qa.attr.cap.max_send_sge = cases[i].send_sge;
        struct ibv_qp_extend *qp = mlx_create_qp(&context, &qa);
        CHECK(qp && requested_send_wr == cases[i].submitted_send && requested_recv_wr == cases[i].submitted_recv);
        CHECK(qa.attr.cap.max_send_sge == cases[i].send_sge && qa.attr.cap.max_recv_sge == 1);
        CHECK(qa.attr.cap.max_send_wr == round2(cases[i].submitted_send));
        CHECK(qa.attr.cap.max_recv_wr == (cases[i].submitted_recv ? round2(cases[i].submitted_recv) : 0));
        CHECK(qp->resv[3] == qa.attr.cap.max_send_wr && qp->resv[4] == qa.attr.cap.max_recv_wr);
        CHECK(!mlx_destroy_qp(qp));
    }
    /* The backend may reject an enlarged queue on a smaller device. */
    struct ibv_qp_init_attr_extend qa = qp_attr(cq);
    struct ibv_qp_cap original = qa.attr.cap;
    qp_create_error = EINVAL;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EINVAL);
    CHECK(requested_send_wr == 64 && requested_recv_wr == 256);
    CHECK(!memcmp(&qa.attr.cap, &original, sizeof(original)) && !live_qp && !live_td);
    qp_create_error = 0;
    for (bad_qp_page = 1; bad_qp_page <= 5; ++bad_qp_page) {
        CHECK(!mlx_create_qp(&context, &qa) && errno == EPROTO);
        CHECK(!live_qp && !live_td && !live_map);
        CHECK(!memcmp(&qa.attr.cap, &original, sizeof(original)));
    }
    bad_qp_page = 0;
    CHECK(!mlx_destroy_cq(cq));
    clean();
}

static void test_private_rq_sge(void)
{
    /* Expected sizes are explicit. Includes rounding SGE capacity, depths on
     * either side of a page, an absent RQ and synthetic page-sized WQEs. */
    static const struct {
        uint32_t recv_wr, recv_sge, submitted_wr, actual_wr, stride, actual_sge;
    } cases[] = {
        {16, 1, 256, 256, 16, 1},  {16, 2, 128, 128, 32, 2},  {16, 3, 64, 64, 64, 4},    {16, 4, 64, 64, 64, 4},
        {64, 4, 64, 64, 64, 4},    {65, 4, 65, 128, 64, 4},   {16, 5, 32, 32, 128, 8},   {16, 8, 32, 32, 128, 8},
        {16, 16, 16, 16, 256, 16}, {16, 17, 16, 16, 512, 32}, {16, 31, 16, 16, 512, 32}, {1, 256, 1, 1, 4096, 256},
        {0, 4, 0, 0, 0, 4},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        struct ibv_cq_extend *cq = create_test_cq();
        struct ibv_qp_init_attr_extend qa = qp_attr(cq);
        qa.attr.cap.max_recv_wr = cases[i].recv_wr;
        qa.attr.cap.max_recv_sge = cases[i].recv_sge;
        qa.attr.cap.max_send_sge = 4;
        struct ibv_qp_extend *qp = mlx_create_qp(&context, &qa);
        CHECK(qp && requested_recv_sge == cases[i].recv_sge && requested_recv_wr == cases[i].submitted_wr);
        CHECK(qa.attr.cap.max_recv_sge == cases[i].actual_sge && qa.attr.cap.max_recv_wr == cases[i].actual_wr);
        CHECK(qp->rq_info.qbuf.entry_size == cases[i].stride && qp->rq_info.qbuf.entry_cnt == cases[i].actual_wr);
        CHECK(qp->resv[4] == cases[i].actual_wr);
        if (cases[i].actual_wr) {
            CHECK(!(qp->rq_info.qbuf.base % 4096));
            size_t bytes = (size_t)qp->rq_info.qbuf.entry_cnt * qp->rq_info.qbuf.entry_size;
            CHECK(!(bytes % 4096));
            unsigned char *data = shadow(qp->rq_info.qbuf.base, bytes);
            for (size_t j = 0; j < bytes; ++j)
                CHECK(!data[j]); /* Initialized only through the H2D callback. */
        } else {
            CHECK(!qp->rq_info.qbuf.base && !qp->rq_info.dbr_pi_va.iov_base);
        }
        CHECK(!mlx_destroy_qp(qp) && !mlx_destroy_cq(cq));
        clean();
    }

    struct ibv_cq_extend *cq = create_test_cq();
    struct ibv_qp_init_attr_extend qa = qp_attr(cq);
    qa.attr.cap.max_recv_wr = 16;
    qa.attr.cap.max_recv_sge = 4;
    struct ibv_qp_cap original = qa.attr.cap;
    for (bad_rq_layout = 1; bad_rq_layout <= 8; ++bad_rq_layout) {
        CHECK(!mlx_create_qp(&context, &qa) && errno == EPROTO);
        CHECK(!live_qp && !live_td && !live_map && live_mem == 2);
        CHECK(!memcmp(&qa.attr.cap, &original, sizeof(original)));
    }
    bad_rq_layout = 0;
    const enum fail_point faults[] = {CREATE_QP, EXPORT_QP, MAP};
    for (size_t i = 0; i < sizeof(faults) / sizeof(faults[0]); ++i) {
        fail = faults[i];
        CHECK(!mlx_create_qp(&context, &qa) && errno == EIO);
        CHECK(!live_qp && !live_td && !live_map && live_mem == 2);
        CHECK(!memcmp(&qa.attr.cap, &original, sizeof(original)));
    }
    fail = NONE;
    /* No overflow in page calculation and no silent clamping to one SGE:
     * hardware limits remain the backend's responsibility. */
    qa.attr.cap.max_recv_sge = UINT32_MAX;
    original = qa.attr.cap;
    qp_create_error = EINVAL;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EINVAL);
    CHECK(requested_recv_sge == UINT32_MAX && requested_recv_wr == 16);
    CHECK(!live_qp && !live_td && live_mem == 2 && !memcmp(&qa.attr.cap, &original, sizeof(original)));
    qp_create_error = 0;
    qa.attr.cap.max_recv_sge = 0;
    struct ibv_qp_extend *qp = mlx_create_qp(&context, &qa);
    CHECK(qp && requested_recv_sge == 0 && requested_recv_wr == 256);
    CHECK(qa.attr.cap.max_recv_sge == 1 && qa.attr.cap.max_recv_wr == 256);
    CHECK(qp->rq_info.qbuf.entry_size == 16 && qp->rq_info.qbuf.entry_cnt == 256);
    CHECK(!mlx_destroy_qp(qp));
    CHECK(!mlx_destroy_cq(cq));
    clean();
}

static void test_allocator_bounds(void)
{
    CHECK(!allocate(0) && errno == EINVAL);
    CHECK(!allocate(SIZE_MAX) && errno == EINVAL);
    CHECK(!allocate((size_t)SECUREC_MEM_MAX_LEN + 1) && errno == EINVAL);
    CHECK(!memory);
    struct mlx_resource r = {.kind = MLX_QP, .ops = callbacks};
    CHECK(!mlx_alloc(NULL, &r, SIZE_MAX, 4096, MLX5DV_RES_TYPE_QP));
    CHECK(!mlx_alloc(NULL, &r, 32, 3, MLX5DV_RES_TYPE_QP));
    CHECK(!mlx_alloc(NULL, &r, 32, 64, MLX5DV_RES_TYPE_SRQ));
    unsigned int before = allocs;
    CHECK(!mlx_alloc(NULL, &r, 4352, 128, MLX5DV_RES_TYPE_QP) && errno == EINVAL);
    CHECK(!mlx_alloc(NULL, &r, SIZE_MAX - 1, 1, MLX5DV_RES_TYPE_DBR) && errno == EOVERFLOW);
    CHECK(!mlx_alloc(NULL, &r, SIZE_MAX - 4094, 8, MLX5DV_RES_TYPE_DBR) && errno == EOVERFLOW);
    CHECK(allocs == before);
    void *p = mlx_alloc(NULL, &r, 8192, 64, MLX5DV_RES_TYPE_QP);
    CHECK(p && !((uintptr_t)p & 4095));
    CHECK(mlx_contains(&r, p, 8192, MLX5DV_RES_TYPE_QP));
    CHECK(!mlx_contains(&r, p, 8193, MLX5DV_RES_TYPE_QP));
    CHECK(!mlx_contains(&r, (void *)((uintptr_t)p - 1), 1, MLX5DV_RES_TYPE_QP));
    mlx_release_memory(&r);
    p = mlx_alloc(NULL, &r, 8192, 8192, MLX5DV_RES_TYPE_QP);
    CHECK(p && !((uintptr_t)p & 8191)); /* Keep stronger libmlx5 alignment. */
    mlx_release_memory(&r);
    p = mlx_alloc(NULL, &r, 8, 8, MLX5DV_RES_TYPE_DBR);
    CHECK(p && !((uintptr_t)p & 4095));
    CHECK(mlx_contains(&r, p, 4096, MLX5DV_RES_TYPE_DBR));
    CHECK(!mlx_contains(&r, p, 4097, MLX5DV_RES_TYPE_DBR));
    unsigned char *db = shadow((uintptr_t)p, 4096);
    for (size_t i = 0; i < 4096; ++i)
        CHECK(!db[i]);
    mlx_release_memory(&r);
    clean();
    r.kind = MLX_CQ;
    fail_copy = 2;
    CHECK(!mlx_alloc(NULL, &r, 8192, 4096, MLX5DV_RES_TYPE_CQ));
    clean();
}

static void test_shared_and_borrowed(void)
{
    struct ibv_cq_init_attr_extend ca = cq_attr();
    ca.attr.parent_domain = &application_pd;
    ca.attr.wc_flags = IBV_WC_STANDARD_FLAGS;
    ca.attr.comp_mask = IBV_CQ_INIT_ATTR_MASK_PD | IBV_CQ_INIT_ATTR_MASK_FLAGS;
    struct ibv_cq_extend *cq = mlx_create_cq(&context, &ca), *rq = mlx_create_cq(&context, &ca);
    CHECK(cq && rq && live_pd == 2); /* Application PD is borrowed. */
    struct ibv_qp_init_attr_extend qa = qp_attr(cq);
    qa.attr.recv_cq = rq->cq;
    struct ibv_qp_extend *q1 = mlx_create_qp(&context, &qa);
    bf_reg = 0x200800;
    struct ibv_qp_extend *q2 = mlx_create_qp(&context, &qa);
    bf_reg = 0x100800;
    CHECK(q1 && q2 && live_map == 2 && q1->sq_info.db_hw_va.iov_base != q2->sq_info.db_hw_va.iov_base);
    CHECK(mlx_destroy_cq(cq) == EBUSY && mlx_destroy_cq(rq) == EBUSY);
    CHECK(mlx_destroy_qp(q1) == 0 && live_map == 1 && mlx_destroy_cq(rq) == EBUSY);
    CHECK(mlx_destroy_qp(q2) == 0 && mlx_destroy_cq(rq) == 0 && mlx_destroy_cq(cq) == 0);
    clean();

    /* Callback table can be stack-local and changed after create. */
    ca = cq_attr();
    struct ibv_extend_ops temporary = callbacks;
    ca.ops = &temporary;
    cq = mlx_create_cq(&context, &ca);
    CHECK(cq);
    memset(&temporary, 0, sizeof(temporary));
    CHECK(mlx_destroy_cq(cq) == 0);
    clean();
}

static void *destroy_worker(void *qp)
{
    return (void *)(intptr_t)mlx_destroy_qp(qp);
}

static void test_concurrent_destroy(void)
{
    struct ibv_cq_extend *cq = create_test_cq();
    struct ibv_qp_init_attr_extend qa = qp_attr(cq);
    struct ibv_qp_extend *qp = mlx_create_qp(&context, &qa);
    CHECK(qp);
    pthread_t thread;
    pthread_mutex_lock(&block_lock);
    block_unmap = true;
    allow_unmap = entered_unmap = false;
    pthread_mutex_unlock(&block_lock);
    CHECK(pthread_create(&thread, NULL, destroy_worker, qp) == 0);
    pthread_mutex_lock(&block_lock);
    while (!entered_unmap)
        pthread_cond_wait(&block_cond, &block_lock);
    pthread_mutex_unlock(&block_lock);
    CHECK(mlx_destroy_qp(qp) == EBUSY && mlx_destroy_cq(cq) == EBUSY);
    pthread_mutex_lock(&block_lock);
    allow_unmap = true;
    pthread_cond_broadcast(&block_cond);
    pthread_mutex_unlock(&block_lock);
    void *result;
    CHECK(pthread_join(thread, &result) == 0 && result == NULL);
    block_unmap = false;
    CHECK(mlx_destroy_cq(cq) == 0);
    clean();
}

static void test_additional_rollback(void)
{
    struct ibv_cq_init_attr_extend ca = cq_attr();
    struct ibv_cq_extend *cq = mlx_create_cq(&context, &ca);
    CHECK(cq);
    fail = DEALLOC_PD;
    CHECK(mlx_destroy_cq(cq) == EBUSY && !live_cq && !live_mem);
    fail = NONE;
    CHECK(mlx_destroy_cq(cq) == 0);
    clean();
    cq = mlx_create_cq(&context, &ca);
    CHECK(cq);
    struct ibv_qp_init_attr_extend qa = qp_attr(cq);
    bad_map = true;
    fail = UNMAP;
    CHECK(!mlx_create_qp(&context, &qa) && live_qp == 1 && live_map == 1);
    CHECK(adp_mlx_reap_resources(&context) == EIO && mlx_destroy_cq(cq) == EIO);
    fail = NONE;
    reentrant_cq = cq;
    CHECK(mlx_destroy_cq(cq) == 0 && !live_map && !live_qp);
    reentrant_cq = NULL;
    bad_map = false;
    clean();
    /* Two queue pages plus one DBR page, including DBR-copy rollback. */
    for (unsigned int i = 1; i <= 3; ++i) {
        cq = mlx_create_cq(&context, &ca);
        CHECK(cq);
        qa = qp_attr(cq);
        fail_copy = copies + i;
        CHECK(!mlx_create_qp(&context, &qa));
        fail_copy = 0;
        CHECK(mlx_destroy_cq(cq) == 0);
        clean();
    }
}

static struct ibv_srq_init_attr_extend srq_attr(uint32_t wrs)
{
    return (struct ibv_srq_init_attr_extend){
        .pd = &application_pd,
        .ops = &callbacks,
        .attr = {.srq_context = (void *)0x2468, .attr = {.max_wr = wrs, .max_sge = 1}},
        .comp_mask = IBV_SRQ_INIT_ATTR_TYPE | IBV_SRQ_INIT_ATTR_PD};
}

static void test_srq_ring(uint32_t wrs, uint32_t sges, uint32_t stride, uint32_t expected_count)
{
    struct ibv_srq_init_attr_extend sa = srq_attr(wrs);
    sa.attr.attr.max_sge = sges;
    struct ibv_srq_extend *srq = mlx_create_srq(&context, &sa);
    CHECK(srq && srq->srq->srq_context == sa.attr.srq_context);
    struct adp_mlx_srq_layout layout;
    CHECK(adp_mlx_get_srq_layout(srq, &layout) == 0 && layout.srqn == 571);
    uint32_t count = srq->srq_info.qbuf.entry_cnt;
    CHECK(count == expected_count && layout.head == 0 && layout.tail == count - 1);
    CHECK(layout.max_wr == sa.attr.attr.max_wr && sa.attr.attr.max_wr == count - 1);
    CHECK(srq->srq_info.qbuf.entry_size == stride && !srq->srq_info.db_hw_va.iov_base);
    CHECK(sa.attr.attr.max_sge == (stride - 16) / 16 && sa.attr.attr.max_sge >= sges);
    CHECK(srq->srq_info.dbr_pi_va.iov_len == 4 &&
          !memcmp(shadow((uintptr_t)srq->srq_info.dbr_pi_va.iov_base, 4), (char[4]){0}, 4));
    unsigned char *sq = shadow(srq->srq_info.qbuf.base, (size_t)count * stride);
    /* Walk the actual big-endian free list across H2D staging boundaries. */
    uint32_t index = layout.head;
    for (uint32_t n = 0; n < count; ++n) {
        CHECK(index == n);
        unsigned char *wqe = sq + (size_t)index * stride;
        index = ((uint32_t)wqe[2] << 8) | wqe[3];
        for (unsigned int b = 0; b < stride; ++b)
            if (b != 2 && b != 3)
                CHECK(wqe[b] == 0);
    }
    CHECK(index == 0 && mlx_destroy_srq(srq) == 0);
    clean();
}

static void test_srq_shared(void)
{
    struct ibv_cq_extend *cq = create_test_cq();
    struct ibv_srq_init_attr_extend sa = srq_attr(7);
    sa.attr.attr.max_sge = 4; /* Multi-SGE SRQ is shared by both QPs. */
    struct ibv_srq_extend *srq = mlx_create_srq(&context, &sa);
    CHECK(srq);
    struct ibv_qp_init_attr_extend qa = qp_attr(cq);
    qa.attr.srq = srq->srq;
    struct ibv_pd wrong_pd = {.context = &context};
    qa.pd = &wrong_pd;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EINVAL);
    qa.pd = &application_pd;
    struct ibv_srq foreign = {.context = &context};
    qa.attr.srq = &foreign;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EINVAL);
    qa.attr.srq = srq->srq;
    qa.attr.cap.max_inline_data = 64;
    qp_sq_blocks = 4;
    struct ibv_qp_extend *a = mlx_create_qp(&context, &qa), *b = mlx_create_qp(&context, &qa);
    CHECK(a && b && a->qp->srq == srq->srq && b->qp->srq == srq->srq);
    CHECK(requested_inline == 64 && qa.attr.cap.max_inline_data == 64);
    CHECK(!a->rq_info.qbuf.base && !b->rq_info.qbuf.entry_cnt && !qa.attr.cap.max_recv_wr);
    CHECK(mlx_destroy_srq(srq) == EBUSY && mlx_destroy_qp(a) == 0 && mlx_destroy_srq(srq) == EBUSY);
    fail = DESTROY_QP;
    CHECK(mlx_destroy_qp(b) == EBUSY && mlx_destroy_srq(srq) == EBUSY);
    fail = NONE;
    CHECK(mlx_destroy_qp(b) == 0 && mlx_destroy_srq(srq) == 0 && mlx_destroy_cq(cq) == 0);
    clean();
}

static void test_srq_errors(void)
{
    enum fail_point points[] = {PARENT, CREATE_SRQ, EXPORT_SRQ};
    for (size_t i = 0; i < sizeof(points) / sizeof(points[0]); ++i) {
        struct ibv_srq_init_attr_extend sa = srq_attr(16);
        fail = points[i];
        CHECK(!mlx_create_srq(&context, &sa));
        clean();
    }
    struct ibv_srq_init_attr_extend sa = srq_attr(256);
    fail_copy = 2;
    CHECK(!mlx_create_srq(&context, &sa) && errno == EIO);
    clean();
    fail_alloc = 2;
    CHECK(!mlx_create_srq(&context, &sa) && errno == ENOMEM);
    clean();
    sa = srq_attr(16);
    bad_layout = true;
    fail = DESTROY_SRQ;
    CHECK(!mlx_create_srq(&context, &sa) && errno == EPROTO && live_srq && live_mem == 2);
    CHECK(adp_mlx_reap_resources(&context) == EBUSY && live_srq);
    fail = NONE;
    CHECK(adp_mlx_reap_resources(&context) == 0);
    clean();
    struct ibv_srq_extend *srq = mlx_create_srq(&context, &sa);
    CHECK(srq);
    fail = DESTROY_SRQ;
    CHECK(mlx_destroy_srq(srq) == EBUSY && live_mem == 2 && srq->srq);
    fail = DEALLOC_PD;
    CHECK(mlx_destroy_srq(srq) == EBUSY && !srq->srq && !live_mem);
    fail = NONE;
    CHECK(mlx_destroy_srq(srq) == 0);
    clean();
}

static void test_orphan_holds_srq(void)
{
    struct ibv_cq_extend *cq = create_test_cq();
    struct ibv_srq_init_attr_extend sa = srq_attr(9);
    struct ibv_srq_extend *srq = mlx_create_srq(&context, &sa);
    CHECK(srq);
    struct ibv_qp_init_attr_extend qa = qp_attr(cq);
    qa.attr.srq = srq->srq;
    bad_layout = true;
    fail = DESTROY_QP;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EPROTO);
    CHECK(live_qp == 1 && mlx_destroy_srq(srq) == EBUSY && mlx_destroy_cq(cq) == EBUSY);
    fail = NONE;
    CHECK(mlx_destroy_srq(srq) == 0 && !live_qp && mlx_destroy_cq(cq) == 0);
    clean();
}

static void test_orphan_with_live_qp(void)
{
    struct ibv_cq_extend *cq = create_test_cq();
    struct ibv_cq_extend *other = create_test_cq();
    struct ibv_qp_init_attr_extend qa = qp_attr(cq);
    struct ibv_qp_extend *live = mlx_create_qp(&context, &qa);
    CHECK(live);
    bad_layout = true;
    transient_destroy_failures = 1;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EPROTO && live_qp == 1);
    fail = DESTROY_QP;
    CHECK(!mlx_create_qp(&context, &qa) && errno == EPROTO && live_qp == 2);
    struct ibv_qp_init_attr_extend other_qa = qp_attr(other);
    CHECK(!mlx_create_qp(&context, &other_qa) && live_qp == 3);
    fail = NONE;
    /* Recover exactly the failed QP on cq. Keep the public QP and the
     * unrelated orphan alive. No application-side recovery call. */
    CHECK(mlx_destroy_cq(cq) == EBUSY && live_qp == 2);
    CHECK(mlx_destroy_qp(live) == 0 && mlx_destroy_cq(cq) == 0 && live_qp == 1);
    CHECK(mlx_destroy_cq(other) == 0 && !live_qp);
    clean();
}

static void test_modify_qp_callback(struct ibv_context_extend *ext)
{
    struct ibv_qp qp = {.context = &context};
    struct ibv_qp_attr_extend attr = {.qp = &qp, .udp_src_port = 50001};
    const int mask = IBV_QP_ATTR_EXTEND_UDP_SRC_PORT;
    udp_calls = 0;
    CHECK(ext->ops->modify_qp(&context, NULL, mask) == -1 && errno == EINVAL);
    attr.qp = NULL;
    CHECK(ext->ops->modify_qp(&context, &attr, mask) == -1 && errno == EINVAL);
    attr.qp = &qp;
    CHECK(ext->ops->modify_qp(&context, &attr, 0) == -1 && errno == EOPNOTSUPP);
    CHECK(ext->ops->modify_qp(&context, &attr, IBV_QP_ATTR_EXTEND_LAG_PORT) == -1 && errno == EOPNOTSUPP);
    const uint32_t invalid[] = {0, 65536, UINT32_MAX};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        attr.udp_src_port = invalid[i];
        CHECK(ext->ops->modify_qp(&context, &attr, mask) == -1 && errno == EINVAL);
    }
    CHECK(udp_calls == 0);
    const uint32_t valid[] = {1, 50001, 65535};
    for (size_t i = 0; i < sizeof(valid) / sizeof(valid[0]); ++i) {
        attr.udp_src_port = valid[i];
        CHECK(ext->ops->modify_qp(&context, &attr, mask) == 0);
        CHECK(udp_qp == &qp && udp_port == valid[i] && udp_calls == i + 1);
    }
    udp_result = EOPNOTSUPP;
    CHECK(ext->ops->modify_qp(&context, &attr, mask) == EOPNOTSUPP);
    udp_result = -1;
    udp_error = EIO;
    CHECK(ext->ops->modify_qp(&context, &attr, mask) == -1 && errno == EIO);
    CHECK(udp_calls == 5);
    udp_result = udp_error = 0;
    clean();
}

static void test_cq_flags(struct ibv_context_extend *ext)
{
    const uint32_t flags[] = {0, IBV_CREATE_CQ_ATTR_IGNORE_OVERRUN};
    const uint32_t masks[] = {0, IBV_CQ_INIT_ATTR_MASK_FLAGS};
    for (size_t i = 0; i < sizeof(flags) / sizeof(flags[0]); ++i) {
        for (size_t j = 0; j < sizeof(masks) / sizeof(masks[0]); ++j) {
            struct ibv_cq_init_attr_extend ca = cq_attr();
            ca.attr.flags = flags[i];
            ca.attr.comp_mask = masks[j];
            struct ibv_cq_extend *cq = ext->ops->create_cq(&context, &ca);
            CHECK(cq && requested_cq_flags == flags[i] && requested_cq_mask == masks[j]);
            CHECK(ca.attr.flags == flags[i] && ca.attr.comp_mask == masks[j]);
            CHECK(ext->ops->destroy_cq(cq) == 0);
            clean();
        }
    }
    /* The backend receives the flags and may reject them after allocation. */
    struct ibv_cq_init_attr_extend rejected = cq_attr();
    rejected.attr.flags = UINT32_C(0x80000000);
    rejected.attr.comp_mask = IBV_CQ_INIT_ATTR_MASK_FLAGS;
    rejected.attr.wc_flags = UINT64_C(1) << 63;
    cq_create_error = EOPNOTSUPP;
    CHECK(!ext->ops->create_cq(&context, &rejected) && errno == EOPNOTSUPP);
    CHECK(requested_cq_flags == rejected.attr.flags && requested_wc_flags == rejected.attr.wc_flags);
    CHECK(allocs == 2);
    clean();
    /* Model rejection by the command layer after queue/DBR allocation. */
    struct ibv_cq_init_attr_extend ca = cq_attr();
    ca.attr.comp_mask = UINT32_MAX;
    cq_create_error = EOPNOTSUPP;
    CHECK(!ext->ops->create_cq(&context, &ca) && errno == EOPNOTSUPP);
    CHECK(requested_cq_mask == UINT32_MAX && ca.attr.comp_mask == UINT32_MAX);
    CHECK(allocs == 2);
    clean();
}

/* Invalid provider-specific inputs must be rejected before queue/DBR allocation.
 * Exercise the registered resource callbacks, not the private constructors whose
 * inputs are now guaranteed by these entry points. */
static void test_registered_validation(struct ibv_context_extend *ext)
{
    struct ibv_context_extend_ops *ops = ext->ops;
    struct ibv_cq_init_attr_extend ca = cq_attr();
    struct ibv_srq_init_attr_extend sa = srq_attr(7);
    struct ibv_device_attr_extend caps;
    CHECK(!ops->create_cq(NULL, &ca) && errno == EINVAL);
    CHECK(!ops->create_cq(&context, NULL) && errno == EINVAL);
    CHECK(!ops->create_srq(NULL, &sa) && errno == EINVAL);
    CHECK(!ops->create_srq(&context, NULL) && errno == EINVAL);
    CHECK(!ops->create_qp(&context, NULL) && errno == EINVAL);
    CHECK(ops->query_device(NULL, &caps) == EINVAL);
    CHECK(ops->query_device(&context, NULL) == EINVAL);
    CHECK(ops->destroy_qp(NULL) == EINVAL && ops->destroy_cq(NULL) == EINVAL && ops->destroy_srq(NULL) == EINVAL);
    const int invalid_cqe[] = {-1, 0, 1 << 24};
    for (size_t i = 0; i < sizeof(invalid_cqe) / sizeof(invalid_cqe[0]); ++i) {
        ca = cq_attr();
        ca.attr.cqe = invalid_cqe[i];
        CHECK(!ops->create_cq(&context, &ca) && errno == EINVAL);
    }
    ca = cq_attr();
    ca.attr.channel = (void *)1;
    CHECK(!ops->create_cq(&context, &ca) && errno == EOPNOTSUPP);
    ca = cq_attr();
    ca.cq_cap_flag = 1;
    CHECK(!ops->create_cq(&context, &ca) && errno == EOPNOTSUPP);
    ca = cq_attr();
    ca.resv[0] = 1;
    CHECK(!ops->create_cq(&context, &ca) && errno == EOPNOTSUPP);
    const uint32_t invalid_wr[] = {0, UINT16_MAX + 1U};
    for (size_t i = 0; i < sizeof(invalid_wr) / sizeof(invalid_wr[0]); ++i) {
        sa = srq_attr(invalid_wr[i]);
        CHECK(!ops->create_srq(&context, &sa) && errno == EINVAL);
    }
    sa = srq_attr(7);
    sa.srq_cap_flag = 1;
    CHECK(!ops->create_srq(&context, &sa) && errno == EOPNOTSUPP);
    sa = srq_attr(7);
    sa.attr.attr.srq_limit = 1;
    CHECK(!ops->create_srq(&context, &sa) && errno == EOPNOTSUPP);
    struct ibv_context foreign_context = {0};
    struct ibv_pd foreign_pd = {.context = &foreign_context};
    ca = cq_attr();
    ca.attr.parent_domain = &foreign_pd;
    CHECK(!ops->create_cq(&context, &ca) && errno == EINVAL);
    sa = srq_attr(7);
    sa.pd = &foreign_pd;
    CHECK(!ops->create_srq(&context, &sa) && errno == EINVAL);
    CHECK(!allocs && !live_pd && !live_td);

    ca = cq_attr();
    struct ibv_cq_extend *cq = ops->create_cq(&context, &ca);
    CHECK(cq);
    unsigned before = allocs, pds = live_pd;
    struct ibv_qp_init_attr_extend qa = qp_attr(cq);
    CHECK(!ops->create_qp(NULL, &qa) && errno == EINVAL);
    for (unsigned i = 0; i < 5; ++i) {
        struct ibv_extend_ops bad = callbacks;
        switch (i) {
            case 0:
                bad.alloc = NULL;
                break;
            case 1:
                bad.free = NULL;
                break;
            case 2:
                bad.memcpy_s = NULL;
                break;
            case 3:
                bad.db_mmap = NULL;
                break;
            case 4:
                bad.db_unmap = NULL;
                break;
        }
        qa = qp_attr(cq);
        qa.ops = &bad;
        CHECK(!ops->create_qp(&context, &qa) && errno == EINVAL);
        if (i < 3) {
            ca = cq_attr();
            ca.ops = &bad;
            sa = srq_attr(7);
            sa.ops = &bad;
            CHECK(!ops->create_cq(&context, &ca) && errno == EINVAL);
            CHECK(!ops->create_srq(&context, &sa) && errno == EINVAL);
        }
    }
    qa = qp_attr(cq);
    qa.attr.send_cq = NULL;
    CHECK(!ops->create_qp(&context, &qa) && errno == EINVAL);
    qa = qp_attr(cq);
    qa.attr.recv_cq = NULL;
    CHECK(!ops->create_qp(&context, &qa) && errno == EINVAL);
    qa = qp_attr(cq);
    qa.pd = &foreign_pd;
    CHECK(!ops->create_qp(&context, &qa) && errno == EINVAL);
    CHECK(allocs == before && live_pd == pds && !live_td && !live_qp);
    CHECK(ops->destroy_qp((struct ibv_qp_extend *)cq) == EINVAL);
    CHECK(ops->destroy_srq((struct ibv_srq_extend *)cq) == EINVAL);
    CHECK(!ops->destroy_cq(cq));
    clean();
}

int main(void)
{
    mlx_test_backend = &mock;
    CHECK(registered && strcmp(registered->name, "mlx5") == 0);
    struct ibv_context_extend *ext = registered->alloc_context(&context);
    CHECK(ext && ext->ops->version == IBV_EXTEND_DRIVER_VERSION_V2);
    CHECK(ext->ops->create_qp == mlx_create_qp && ext->ops->create_cq == mlx_create_cq);
    CHECK(ext->ops->create_srq && ext->ops->destroy_qp && ext->ops->destroy_cq && ext->ops->destroy_srq);
    CHECK(ext->ops->query_device && ext->ops->modify_qp && !ext->ops->query_qp);
    test_normal();
    test_create_failures();
    test_retry();
    test_validation();
    test_registered_validation(ext);
    test_cq_flags(ext);
    test_query_error_output();
    test_send_sge_capacity();
    test_inline_capacity();
    test_qp_page_geometry();
    test_private_rq_sge();
    test_allocator_bounds();
    test_shared_and_borrowed();
    test_concurrent_destroy();
    test_additional_rollback();
    test_srq_ring(1, 0, 32, 128);
    test_srq_ring(256, 1, 32, 512);
    test_srq_ring(UINT16_MAX, 4, 128, 65536);
    test_srq_ring(129, 2, 64, 256);
    test_srq_ring(17, 3, 64, 64);
    test_srq_ring(2, 256, 8192, 4); /* WQE larger than H2D staging block. */
    test_srq_shared();
    test_srq_errors();
    test_orphan_holds_srq();
    test_orphan_with_live_qp();
    test_modify_qp_callback(ext);
    registered->free_context(ext);
    printf("PASS: %u lifecycle/validation/fault cases; device memory was PROT_NONE\n", tests);
    return 0;
}
