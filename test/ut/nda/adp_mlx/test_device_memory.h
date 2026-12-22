/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef NDA_TEST_DEVICE_MEMORY_H
#define NDA_TEST_DEVICE_MEMORY_H

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <securec.h>
#include <sys/mman.h>
#include "ibv_extend.h"

/* Shared device-memory simulation for lifecycle and queue tests. Only the
 * Host shadow is accessible to the CPU; exported addresses stay PROT_NONE. */
struct memory {
    struct memory *next;
    void *map, *raw;
    size_t size, span;
    unsigned char *shadow;
};
static struct memory *memory;
static unsigned int allocs, copies, fail_alloc, fail_copy;

static void *allocate(size_t size)
{
    if (++allocs == fail_alloc)
        return NULL;
    if (!size || size > SIZE_MAX - 4096 || size > SECUREC_MEM_MAX_LEN) {
        errno = EINVAL;
        return NULL;
    }
    struct memory *m = calloc(1, sizeof(*m));
    if (!m)
        return NULL;
    m->span = (size + 1 + 4095) & ~(size_t)4095;
    m->map = mmap(NULL, m->span, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    CHECK(m->map != MAP_FAILED);
    m->raw = (char *)m->map + 1; /* Aligned device VA differs from the raw free VA. */
    m->size = size;
    m->shadow = malloc(size);
    CHECK(m->shadow);
    CHECK(memset_s(m->shadow, size, 0xa5, size) == EOK);
    m->next = memory;
    memory = m;
    return m->raw;
}

static void release(void *ptr)
{
    struct memory **link = &memory;
    while (*link && (*link)->raw != ptr)
        link = &(*link)->next;
    CHECK(*link);
    struct memory *m = *link;
    *link = m->next;
    CHECK(!munmap(m->map, m->span));
    free(m->shadow);
    free(m);
}

static unsigned char *shadow(uintptr_t address, size_t size)
{
    for (struct memory *m = memory; m; m = m->next) {
        uintptr_t raw = (uintptr_t)m->raw;
        if (address >= raw && address - raw <= m->size && size <= m->size - (address - raw))
            return m->shadow + (address - raw);
    }
    CHECK(false);
    return NULL;
}

static int copy(void *dst, size_t capacity, void *src, size_t size, uint32_t direction)
{
    CHECK(capacity >= size && direction == MEMCPY_DIR_HOST_TO_DEVICE);
    if (++copies == fail_copy)
        return 1;
    CHECK(memcpy_s(shadow((uintptr_t)dst, size), size, src, size) == EOK);
    return 0;
}

#endif
