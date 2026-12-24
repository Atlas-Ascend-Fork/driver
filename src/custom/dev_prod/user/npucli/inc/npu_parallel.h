/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef __NPU_PARALLEL_H__
#define __NPU_PARALLEL_H__

#ifndef _WIN32
#include <pthread.h>
#endif

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

/* 并发执行的分批粒度：每批最多同时存在该数量的线程，整批 join 后再派发下一批，
 * 避免一次性向底层接口压入过多并发查询 */
#define NPU_PARALLEL_BATCH_NUM 32

/* 通用并行任务：处理函数返回 int，返回值保存在 result 中，供调用方 join 后统一处理 */
struct npu_parallel_task {
    int (*func)(void *arg); /* 任务处理函数 */
    void *arg;              /* 任务处理入参 */
    int result;             /* 任务处理返回值 */
    int thread_created;     /* 1 = 线程创建成功；0 = 由调用方补做 */

#ifndef _WIN32
    pthread_t tid; /* 每个任务一个线程句柄 */
#endif
};

/*
 * 分批并发执行任务：批内并发、批间串行，仅负责派发与回收。
 * 未创建线程的任务（单任务、Windows、创建失败）保持 thread_created = 0，
 * 由调用方串行补做，结果统一保存在 task->result。
 *
 * tasks 指向通用任务数组首地址，业务参数通过 task->arg 传入。
 */
void npu_parallel_execute(struct npu_parallel_task *tasks, int count);

/*
 * 串行补做未创建线程的任务（单任务、Windows、线程创建失败），
 * 结果同样保存在 task->result。
 */
void npu_tasks_serial(struct npu_parallel_task *tasks, int count);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __NPU_PARALLEL_H__ */