/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
/* Production backend, synthetic verbs replies. No RDMA/NPU hardware access. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <infiniband/driver.h>
#include "adp_mlx_internal.h"

#define CHECK(x)                                                                  \
    do {                                                                          \
        if (!(x)) {                                                               \
            fprintf(stderr, "query check failed at line %d: %s\n", __LINE__, #x); \
            exit(1);                                                              \
        }                                                                         \
    } while (0)

static struct ibv_device device;
static struct verbs_context context;
static struct ibv_device_attr_ex reply;
static bool mlx5_device = true;
static int query_error, legacy_error;
static unsigned int queries, legacy_queries;

bool mlx5dv_is_supported(struct ibv_device *dev)
{
    CHECK(dev == &device);
    return mlx5_device;
}

static int query_ex(struct ibv_context *ctx, const struct ibv_query_device_ex_input *input,
                    struct ibv_device_attr_ex *attr, size_t size)
{
    CHECK(ctx == &context.context && !input && size == sizeof(*attr));
    ++queries;
    *attr = reply; /* Error responses may also contain partial/stale data. */
    return query_error;
}

int ibv_query_device(struct ibv_context *ctx, struct ibv_device_attr *attr)
{
    CHECK(ctx == &context.context);
    ++legacy_queries;
    *attr = reply.orig_attr;
    return legacy_error;
}

static void expect_zero(const struct ibv_device_attr_extend *attr)
{
    struct ibv_device_attr_extend zero = {0};
    CHECK(!memcmp(attr, &zero, sizeof(zero)));
}

int main(void)
{
    context.sz = sizeof(context);
    context.context.abi_compat = __VERBS_ABI_IS_EXTENDED;
    context.context.device = &device;
    context.query_device_ex = query_ex;
    reply.orig_attr.device_cap_flags = UINT32_C(0x81234567);
    reply.device_cap_flags_ex = UINT64_C(0xfedcba9876543210);

    struct ibv_device_attr_extend attr;
    CHECK(mlx_real_backend.query_device);
    /* These are synthetic replies with mlx5 ownership already established.
     * IDs must not gate query/support; this does not validate these devices. */
    const struct {
        uint32_t vendor, part;
    } identities[] = {
        {0x02c9, 0x1021},
        {UINT32_MAX, UINT32_MAX},
    };
    for (size_t i = 0; i < sizeof(identities) / sizeof(identities[0]); ++i) {
        unsigned int before = queries;
        reply.orig_attr.vendor_id = identities[i].vendor;
        reply.orig_attr.vendor_part_id = identities[i].part;
        memset(&attr, 0xa5, sizeof(attr));
        CHECK(mlx_query_device(&context.context, &attr) == 0);
        CHECK(queries == before + 1 && legacy_queries == 0);
        CHECK(attr.ext_cap == IBV_EXTEND_DEV_NDA);
        CHECK(attr.resv[0] == reply.orig_attr.device_cap_flags);
        for (size_t j = 1; j < sizeof(attr.resv) / sizeof(attr.resv[0]); ++j)
            CHECK(attr.resv[j] == 0);
    }
    unsigned int before = queries;
    CHECK(mlx_real_backend.supported(&context.context));
    CHECK(queries == before + 1);

    query_error = EIO;
    memset(&attr, 0xa5, sizeof(attr));
    CHECK(mlx_query_device(&context.context, &attr) == EIO);
    expect_zero(&attr);
    CHECK(!mlx_real_backend.supported(&context.context));
    query_error = 0;

    before = queries;
    mlx5_device = false;
    CHECK(mlx_query_device(&context.context, &attr) == EOPNOTSUPP);
    CHECK(!mlx_real_backend.supported(&context.context));
    CHECK(queries == before);
    expect_zero(&attr);
    mlx5_device = true;

    /* ibv_query_device_ex provides the stock legacy-query fallback itself. */
    query_error = EOPNOTSUPP;
    CHECK(mlx_query_device(&context.context, &attr) == 0);
    CHECK(legacy_queries == 1 && attr.ext_cap == IBV_EXTEND_DEV_NDA);
    CHECK(attr.resv[0] == reply.orig_attr.device_cap_flags);
    legacy_error = ENODEV;
    CHECK(mlx_query_device(&context.context, &attr) == ENODEV);
    expect_zero(&attr);
    query_error = legacy_error = 0;

    reply.orig_attr.device_cap_flags = 0;
    CHECK(mlx_query_device(&context.context, &attr) == 0);
    CHECK(attr.ext_cap == IBV_EXTEND_DEV_NDA && attr.resv[0] == 0);
    context.context.device = NULL;
    CHECK(mlx_query_device(&context.context, &attr) == EINVAL);
    expect_zero(&attr);
    CHECK(mlx_query_device(NULL, &attr) == EINVAL);
    CHECK(mlx_query_device(&context.context, NULL) == EINVAL);
    puts("PASS: production query ignores vendor/part IDs, reports flags and preserves provider/error guards; "
         "legacy fallback and zeroed output verified");
    return 0;
}
