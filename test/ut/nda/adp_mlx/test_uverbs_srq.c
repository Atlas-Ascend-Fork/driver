/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
/* Real NDA constructor/destructor and outer rollback, mocked kernel commands.
 * NPU addresses stay PROT_NONE; only the simulated ACL writes Host shadows. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mlx5.h>
#include "adp_mlx_internal.h"
#include "test_backend.h"

#define CHECK(x)                                                                    \
    do {                                                                            \
        if (!(x)) {                                                                 \
            fprintf(stderr, "%s:%d: %s errno=%d\n", __FILE__, __LINE__, #x, errno); \
            exit(1);                                                                \
        }                                                                           \
    } while (0)
#include "test_device_memory.h"

static unsigned int commands, destroys;
static unsigned int host_calls, fail_host;
static bool count_host, bad_capacity, bad_sge, fail_export;
static unsigned int bad_stride;
static int command_error, destroy_error;
static uint32_t next_srqn = 0x12001;
static struct mlx5_device device;
static struct mlx5_context context;
static struct mlx5_pd base;
static unsigned int live_parents;
static struct mlx5_srq *replacement;

void *__real_calloc(size_t count, size_t size);
void *__wrap_calloc(size_t count, size_t size)
{
    if (count_host && ++host_calls == fail_host) {
        errno = ENOMEM;
        return NULL;
    }
    return __real_calloc(count, size);
}

static struct ibv_extend_ops callbacks = {.alloc = allocate, .free = release, .memcpy_s = copy};

int ibv_cmd_create_srq(struct ibv_pd *pd, struct ibv_srq *ib, struct ibv_srq_init_attr *attr,
                       struct ibv_create_srq *command, size_t command_size, struct ib_uverbs_create_srq_resp *response,
                       size_t response_size)
{
    struct mlx5_srq *s = to_msrq(ib);
    struct mlx5_parent_domain *parent = to_mparent_domain(pd);
    struct mlx_resource *r = parent->pd_context;
    struct mlx5_create_srq *cmd = container_of(command, struct mlx5_create_srq, ibv_cmd);
    struct mlx5_create_srq_resp *resp = container_of(response, struct mlx5_create_srq_resp, ibv_resp);
    CHECK(command_size == sizeof(*cmd) && response_size == sizeof(*resp));
    CHECK(s->vsrq.srq_type == IBV_SRQT_BASIC && ib->pd == pd && ib->srq_context == attr->srq_context);
    CHECK(!ib->events_completed && !s->head && s->tail == s->max - 1 && !s->counter);
    CHECK(s->max == (int)r->srq_entries && s->wrid);
    CHECK((1U << s->wqe_shift) == r->srq_stride);
    CHECK(s->max_gs == (int)(r->srq_stride - 16) / 16);
    CHECK(s->nwqes == (unsigned int)s->max && s->free_wqe_bitmap);
    CHECK(bitmap_empty(s->free_wqe_bitmap, s->max));
    CHECK(s->waitq_head == -1 && s->waitq_tail == -1 && !s->wq_sig && !cmd->flags);
    CHECK(attr->attr.max_wr == r->srq_entries - 1 && attr->attr.max_sge == (unsigned int)s->max_gs &&
          !attr->attr.srq_limit);
    CHECK(cmd->buf_addr == (uintptr_t)s->buf.buf && cmd->db_addr == (uintptr_t)s->db);
    CHECK(!(cmd->buf_addr & (device.page_size - 1)) && !(cmd->db_addr & (device.page_size - 1)));
    /* Model the kernel's length, independently of the allocation padding. */
    unsigned int kernel_entries = 1, kernel_stride = 32;
    while (kernel_entries < attr->attr.max_wr + 1)
        kernel_entries <<= 1;
    while (kernel_stride < 16 + attr->attr.max_sge * 16)
        kernel_stride <<= 1;
    size_t kernel_bytes = (size_t)kernel_entries * kernel_stride;
    CHECK(kernel_bytes == s->buf.length && !(kernel_bytes & (device.page_size - 1)));
    CHECK(s->buf.type == MLX5_ALLOC_TYPE_CUSTOM && s->buf.mparent_domain == parent && s->custom_db);
    CHECK(s->buf.resource_type == MLX5DV_RES_TYPE_SRQ);
    CHECK(s->buf.req_alignment ==
          (r->srq_stride > (unsigned int)device.page_size ? r->srq_stride : (unsigned int)device.page_size));
    CHECK(!(cmd->buf_addr & (r->srq_stride - 1)));
    CHECK(atomic_load(&parent->mpd.refcount) == 1);
    CHECK(pthread_mutex_trylock(&context.srq_table_mutex) == EBUSY);
    CHECK(!pthread_spin_trylock(&s->lock.lock) && !pthread_spin_unlock(&s->lock.lock));
    unsigned char *ring = shadow(cmd->buf_addr, s->buf.length);
    for (uint32_t entry = 0; entry < r->srq_entries; ++entry) {
        unsigned char *wqe = ring + (size_t)entry * r->srq_stride;
        uint16_t next = (uint16_t)((entry + 1) % r->srq_entries);
        CHECK(wqe[2] == (next >> 8) && wqe[3] == (next & 0xff));
        for (size_t i = 0; i < r->srq_stride; ++i)
            if (i != 2 && i != 3)
                CHECK(!wqe[i]);
    }
    CHECK((size_t)r->srq_entries * r->srq_stride == s->buf.length);
    unsigned char *db = shadow(cmd->db_addr, device.page_size);
    for (size_t i = 0; i < (size_t)device.page_size; ++i)
        CHECK(!db[i]);
    /* Match the 2410 command helper's initialization, including errors. */
    ib->context = pd->context;
    CHECK(!pthread_mutex_init(&ib->mutex, NULL) && !pthread_cond_init(&ib->cond, NULL));
    ++commands;
    if (command_error)
        return command_error;
    ib->handle = 0x7000 + commands;
    resp->srqn = next_srqn++;
    if (bad_capacity)
        ++attr->attr.max_wr;
    if (bad_sge)
        ++attr->attr.max_sge;
    return 0;
}

int ibv_cmd_destroy_srq(struct ibv_srq *ib)
{
    struct mlx5_srq *s = to_msrq(ib);
    CHECK(ib->handle >= 0x7001 && ib->context == &context.ibv_ctx.context);
    CHECK(mlx_contains(to_mparent_domain(ib->pd)->pd_context, s->db, 8, MLX5DV_RES_TYPE_DBR));
    CHECK(!pthread_mutex_trylock(&ib->mutex) && !pthread_mutex_unlock(&ib->mutex));
    CHECK(!pthread_mutex_trylock(&context.srq_table_mutex) && !pthread_mutex_unlock(&context.srq_table_mutex));
    ++destroys;
    if (!destroy_error && replacement) {
        unsigned int index = s->srqn >> MLX5_SRQ_TABLE_SHIFT;
        context.srq_table[index].table[s->srqn & MLX5_SRQ_TABLE_MASK] = replacement;
        ++context.srq_table[index].refcnt; /* Native mlx5_store_srq semantics. */
        replacement = NULL;
    }
    return destroy_error;
}

static struct mlx5_srq *lookup_srq(uint32_t srqn)
{
    unsigned int index = srqn >> MLX5_SRQ_TABLE_SHIFT;
    CHECK(index < MLX5_SRQ_TABLE_SIZE);
    if (!context.srq_table[index].refcnt)
        return NULL;
    CHECK(context.srq_table[index].table);
    return context.srq_table[index].table[srqn & MLX5_SRQ_TABLE_MASK];
}

static struct ibv_pd *parent_alloc(struct mlx_resource *r, struct ibv_pd *pd)
{
    CHECK(pd == &base.ibv_pd);
    struct mlx5_parent_domain *p = calloc(1, sizeof(*p));
    CHECK(p);
    p->mpd.mprotection_domain = &base;
    p->mpd.ibv_pd = base.ibv_pd;
    atomic_init(&p->mpd.refcount, 1);
    p->alloc = mlx_alloc;
    p->free = mlx_free;
    p->pd_context = r;
    r->parent = &p->mpd.ibv_pd;
    ++live_parents;
    return r->parent;
}

static int parent_free(struct ibv_pd *pd)
{
    struct mlx5_parent_domain *p = to_mparent_domain(pd);
    CHECK(p && atomic_load(&p->mpd.refcount) == 1 && live_parents);
    free(p);
    --live_parents;
    return 0;
}

static bool supported(struct ibv_context *ctx)
{
    return ctx == &context.ibv_ctx.context;
}
static int export_srq(struct ibv_srq *s, struct mlx5dv_srq *dv)
{
    if (fail_export)
        return EIO;
    struct mlx5_srq *srq = to_msrq(s);
    CHECK(srq->wqe_shift < 32);
    dv->buf = srq->buf.buf;
    dv->dbrec = srq->db;
    dv->stride = bad_stride ? bad_stride : (1U << srq->wqe_shift);
    dv->head = srq->head;
    dv->tail = srq->tail;
    dv->srqn = srq->srqn;
    dv->comp_mask = MLX5DV_SRQ_MASK_SRQN;
    return 0;
}

static void clean(void)
{
    CHECK(!memory && !live_parents);
    for (unsigned int i = 0; i < MLX5_SRQ_TABLE_SIZE; ++i)
        CHECK(!context.srq_table[i].refcnt && !context.srq_table[i].table);
    allocs = copies = fail_alloc = fail_copy = commands = destroys = 0;
    host_calls = fail_host = 0;
    count_host = bad_capacity = bad_sge = fail_export = false;
    bad_stride = 0;
    command_error = destroy_error = 0;
    next_srqn = 0x12001;
}

static struct ibv_srq_init_attr attributes(unsigned int wrs)
{
    return (struct ibv_srq_init_attr){.srq_context = &base, .attr = {.max_wr = wrs, .max_sge = 1}};
}

static void init_resource(struct mlx_resource *r)
{
    *r = (struct mlx_resource){.kind = MLX_SRQ, .context = &context.ibv_ctx.context, .ops = callbacks};
    CHECK(parent_alloc(r, &base.ibv_pd));
}

static void test_depth(unsigned int requested, unsigned int sges, unsigned int stride, unsigned int actual_sges)
{
    struct mlx_resource r;
    init_resource(&r);
    struct ibv_srq_init_attr attr = attributes(requested);
    attr.attr.max_sge = sges;
    struct ibv_srq *s = mlx_create_srq_nda(r.parent, &attr);
    CHECK(s && r.out.srq.srq == s && attr.attr.max_wr == r.srq_entries - 1);
    CHECK(atomic_load(&to_mparent_domain(r.parent)->mpd.refcount) == 2);
    struct mlx5_srq *srq = to_msrq(s);
    CHECK(srq->srqn == 0x12001 && srq->head == 0 && (uint32_t)srq->tail == attr.attr.max_wr);
    CHECK(srq->wqe_shift < 32 && (1U << srq->wqe_shift) == stride);
    CHECK(attr.attr.max_sge == actual_sges);
    CHECK(lookup_srq(0x12001) == srq);
    CHECK(!mlx_destroy_srq_nda(s) && !r.allocations && !lookup_srq(0x12001));
    CHECK(!parent_free(r.parent));
    clean();
}

static void test_page_aligned_depth(void)
{
    static const struct {
        unsigned int wrs, sges, page, entries, stride;
    } cases[] = {
        {16, 1, 4096, 128, 32}, /* Original failing NPU case: preserve SGE=1. */
        {16, 7, 4096, 32, 128},   {127, 1, 4096, 128, 32},
        {128, 1, 4096, 256, 32},  {16, 1, 65536, 2048, 32}, /* Synthetic page granule, no hardware claim. */
        {16, 7, 65536, 512, 128},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        device.page_size = cases[i].page;
        struct mlx_resource r;
        init_resource(&r);
        struct ibv_srq_init_attr attr = attributes(cases[i].wrs);
        attr.attr.max_sge = cases[i].sges;
        struct ibv_srq *s = mlx_create_srq_nda(r.parent, &attr);
        CHECK(s && attr.attr.max_wr == cases[i].entries - 1);
        CHECK(attr.attr.max_sge == cases[i].sges);
        CHECK(r.srq_entries == cases[i].entries && r.srq_stride == cases[i].stride);
        CHECK(!mlx_destroy_srq_nda(s) && !parent_free(r.parent));
        clean();
    }
    device.page_size = 4096;

    /* A requested depth can fit while the page-aligned capacity does not. */
    struct mlx_resource r;
    init_resource(&r);
    struct ibv_srq_init_attr attr = attributes(16);
    context.max_srq_recv_wr = 63;
    CHECK(!mlx_create_srq_nda(r.parent, &attr) && errno == EINVAL);
    CHECK(!allocs && !commands && attr.attr.max_wr == 16 && attr.attr.max_sge == 1);
    context.max_srq_recv_wr = 65536;
    /* A synthetic 4 MiB page would overflow the SRQ's 16-bit next index. */
    device.page_size = 4 * 1024 * 1024;
    CHECK(!mlx_create_srq_nda(r.parent, &attr) && errno == EINVAL && !allocs && !commands);
    device.page_size = 4096;
    CHECK(!parent_free(r.parent));
    clean();
}

static void test_failures(void)
{
    /* Eight Host calloc sites, including the free-WQE bitmap. */
    unsigned int host_faults = 8;
    for (unsigned int fault = 1; fault <= host_faults + 7; ++fault) {
        struct mlx_resource r;
        init_resource(&r);
        struct ibv_srq_init_attr attr = attributes(33); /* 64 * 128B ring + DBR page. */
        attr.attr.max_sge = 4;
        if (fault <= host_faults) {
            fail_host = fault;
            count_host = true;
        } else if (fault <= host_faults + 2) {
            fail_alloc = fault - host_faults;
        } else if (fault <= host_faults + 5) {
            fail_copy = fault - host_faults - 2;
        } else if (fault == host_faults + 6) {
            command_error = EFAULT;
        } else {
            bad_capacity = true;
        }
        CHECK(!mlx_create_srq_nda(r.parent, &attr));
        count_host = false;
        CHECK(attr.attr.max_wr == 33 && attr.attr.max_sge == 4);
        if (bad_capacity) {
            CHECK(errno == EPROTO && r.out.srq.srq && r.allocations && !context.srq_table[0x12].refcnt);
            destroy_error = EBUSY;
            CHECK(mlx_destroy_srq_nda(r.out.srq.srq) == EBUSY && r.allocations);
            destroy_error = 0;
            CHECK(!mlx_destroy_srq_nda(r.out.srq.srq));
        } else {
            CHECK(!r.out.srq.srq && !r.allocations && !memory);
            CHECK(errno == (fault <= host_faults + 2 ? ENOMEM : fault <= host_faults + 5 ? EIO : EFAULT));
        }
        CHECK(!parent_free(r.parent));
        clean();
    }
}

static void test_tables(void)
{
    struct mlx_resource a, b, c;
    init_resource(&a);
    init_resource(&b);
    init_resource(&c);
    struct ibv_srq_init_attr attr = attributes(7);
    struct ibv_srq *sa = mlx_create_srq_nda(a.parent, &attr);
    struct ibv_srq *sb = mlx_create_srq_nda(b.parent, &attr);
    CHECK(sa && sb && context.srq_table[0x12].refcnt == 2);
    next_srqn = to_msrq(sa)->srqn; /* Occupied slot must never be overwritten. */
    CHECK(!mlx_create_srq_nda(c.parent, &attr) && errno == EBUSY && c.out.srq.srq);
    CHECK(lookup_srq(to_msrq(sa)->srqn) == to_msrq(sa));
    CHECK(!mlx_destroy_srq_nda(c.out.srq.srq) && context.srq_table[0x12].refcnt == 2);
    CHECK(!mlx_destroy_srq_nda(sa) && context.srq_table[0x12].refcnt == 1);
    CHECK(lookup_srq(to_msrq(sb)->srqn) == to_msrq(sb));
    CHECK(!mlx_destroy_srq_nda(sb));
    CHECK(!parent_free(a.parent) && !parent_free(b.parent) && !parent_free(c.parent));
    clean();
    init_resource(&a);
    next_srqn = 1U << 24;
    CHECK(!mlx_create_srq_nda(a.parent, &attr) && errno == EPROTO && a.out.srq.srq);
    CHECK(!mlx_destroy_srq_nda(a.out.srq.srq) && !parent_free(a.parent));
    clean();
    init_resource(&a);
    sa = mlx_create_srq_nda(a.parent, &attr);
    CHECK(sa);
    struct mlx5_srq native = {0};
    replacement = &native;
    CHECK(!mlx_destroy_srq_nda(sa));
    CHECK(context.srq_table[0x12].refcnt == 1 && lookup_srq(0x12001) == &native);
    free(context.srq_table[0x12].table); /* Simulate the later native destroy. */
    context.srq_table[0x12].table = NULL;
    context.srq_table[0x12].refcnt = 0;
    CHECK(!parent_free(a.parent));
    clean();
}

static void test_outer_rollback(void)
{
    struct mlx_backend backend = mlx_real_backend;
    backend.supported = supported;
    backend.alloc_parent = parent_alloc;
    backend.dealloc_pd = parent_free;
    backend.export_srq = export_srq;
    mlx_test_backend = &backend;
    struct ibv_srq_init_attr_extend attr = {.pd = &base.ibv_pd, .ops = &callbacks, .attr = attributes(7)};
    attr.attr.attr.max_sge = 4;
    bad_sge = true;
    destroy_error = EBUSY;
    CHECK(!mlx_create_srq(&context.ibv_ctx.context, &attr) && errno == EPROTO && memory);
    CHECK(attr.attr.attr.max_sge == 4); /* Failed create must not publish capacities. */
    destroy_error = 0;
    CHECK(!adp_mlx_reap_resources(&context.ibv_ctx.context));
    clean();
    const unsigned int invalid_strides[] = {16, 96, 64, 256};
    for (size_t i = 0; i < sizeof(invalid_strides) / sizeof(invalid_strides[0]); ++i) {
        bad_stride = invalid_strides[i];
        CHECK(!mlx_create_srq(&context.ibv_ctx.context, &attr) && errno == EPROTO);
        CHECK(attr.attr.attr.max_sge == 4);
        clean();
    }
    bad_capacity = true;
    destroy_error = EBUSY;
    CHECK(!mlx_create_srq(&context.ibv_ctx.context, &attr) && errno == EPROTO);
    CHECK(live_parents == 1 && memory && destroys == 2); /* Retry, then orphan. */
    CHECK(adp_mlx_reap_resources(&context.ibv_ctx.context) == EBUSY && memory);
    destroy_error = 0;
    CHECK(!adp_mlx_reap_resources(&context.ibv_ctx.context));
    clean();
    fail_export = true;
    destroy_error = EBUSY;
    CHECK(!mlx_create_srq(&context.ibv_ctx.context, &attr) && errno == EIO && memory);
    CHECK(context.srq_table[0x12].refcnt == 1);
    destroy_error = 0;
    CHECK(!adp_mlx_reap_resources(&context.ibv_ctx.context));
    clean();
    struct ibv_srq_extend *s = mlx_create_srq(&context.ibv_ctx.context, &attr);
    CHECK(s && s->srq_info.qbuf.entry_cnt == 32 && s->srq_info.qbuf.entry_size == 128);
    CHECK(attr.attr.attr.max_sge == 7);
    destroy_error = EBUSY;
    CHECK(mlx_destroy_srq(s) == EBUSY && s->srq && memory);
    CHECK(lookup_srq(to_msrq(s->srq)->srqn) == to_msrq(s->srq));
    destroy_error = 0;
    CHECK(!mlx_destroy_srq(s));
    clean();
    context.max_rq_desc_sz = 4096;
    context.max_recv_wr = 8192;
    attr.attr = attributes(2);
    attr.attr.attr.max_sge = 256;
    s = mlx_create_srq(&context.ibv_ctx.context, &attr);
    CHECK(s && s->srq_info.qbuf.entry_size == 8192 && attr.attr.attr.max_sge == 511);
    CHECK(!(s->srq_info.qbuf.base & 8191));
    CHECK(!mlx_destroy_srq(s));
    context.max_rq_desc_sz = 256;
    context.max_recv_wr = 512;
    mlx_test_backend = NULL;
    clean();
}

static void test_validation(void)
{
    struct mlx_resource r;
    init_resource(&r);
    struct ibv_srq_init_attr attr = attributes(7);
    CHECK(!setenv("MLX5_SRQ_SIGNATURE", "0", 1));
    CHECK(!mlx_create_srq_nda(r.parent, &attr) && errno == EOPNOTSUPP && !allocs);
    CHECK(!unsetenv("MLX5_SRQ_SIGNATURE"));
    /* Public max_wr/srq_limit validation is tested at the registered entry. */
    device.page_size = 16;
    CHECK(!mlx_create_srq_nda(r.parent, &attr) && errno == EINVAL && !allocs);
    device.page_size = 4096;
    unsigned int rejected[] = {17, UINT32_MAX};
    for (size_t i = 0; i < sizeof(rejected) / sizeof(rejected[0]); ++i) {
        attr.attr.max_sge = rejected[i];
        CHECK(!mlx_create_srq_nda(r.parent, &attr) && errno == EINVAL && !allocs && !commands);
    }
    context.max_rq_desc_sz = 0;
    attr.attr.max_sge = 0;
    CHECK(!mlx_create_srq_nda(r.parent, &attr) && errno == EINVAL && !allocs);
    context.max_rq_desc_sz = 256;
    context.max_recv_wr = 64;
    attr.attr.max_sge = 4; /* 80 bytes rounds to 128, beyond this stride bound. */
    CHECK(!mlx_create_srq_nda(r.parent, &attr) && errno == EINVAL && !allocs);
    context.max_recv_wr = 512;
    CHECK(!parent_free(r.parent));
    clean();
}

int main(void)
{
    device.page_size = 4096;
    context.ibv_ctx.context.device = &device.verbs_dev.device;
    context.max_srq_recv_wr = 65536;
    context.max_rq_desc_sz = 256;
    context.max_recv_wr = 512;
    CHECK(!pthread_mutex_init(&context.srq_table_mutex, NULL));
    base.ibv_pd.context = &context.ibv_ctx.context;
    base.ibv_pd.handle = 0x19;
    test_depth(1, 0, 32, 1);
    test_depth(129, 1, 32, 1);
    test_depth(129, 2, 64, 3);
    test_depth(1, 3, 64, 3);
    test_depth(65535, 4, 128, 7);
    test_depth(7, 16, 512, 31);
    /* Synthetic capability exercises multi-block WQE initialization; it is
     * not a claim that any tested hardware supports 256 SGEs. */
    context.max_rq_desc_sz = 4096;
    context.max_recv_wr = 8192;
    test_depth(2, 256, 8192, 511);
    context.max_rq_desc_sz = 256;
    context.max_recv_wr = 512;
    test_page_aligned_depth();
    test_failures();
    test_tables();
    test_validation();
    test_outer_rollback();
    CHECK(!pthread_mutex_destroy(&context.srq_table_mutex));
    puts("PASS: standard SRQ with ACL-only memory, page-aligned queue depth, SRQ table lookup, shared "
         "buckets, "
         "all allocation/copy/command faults, orphan rollback and destroy retry");
    return 0;
}
