/**
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "dcmi_log.h"
#include "dcmi_common.h"
#include "npu_parallel.h"

#ifndef _WIN32
/* 通用线程入口：执行任务并保存返回结果 */
STATIC void *npu_parallel_thread(void *arg)
{
    struct npu_parallel_task *task = (struct npu_parallel_task *)arg;

    task->result = task->func(task->arg);
    return NULL;
}
#endif

DCMIDLL_HIDDEN void npu_parallel_execute(struct npu_parallel_task *tasks, int count)
{
#ifndef _WIN32
    struct npu_parallel_task *task = NULL;
    int batch_start, batch_end, index, ret;

    if ((tasks == NULL) || (count <= 0)) {
        return;
    }

    for (batch_start = 0; batch_start < count; batch_start += NPU_PARALLEL_BATCH_NUM) {
        batch_end = batch_start + NPU_PARALLEL_BATCH_NUM;
        if (batch_end > count) {
            batch_end = count;
        }

        for (index = batch_start; index < batch_end; index++) {
            task = &tasks[index];
            ret = pthread_create(&task->tid, NULL, npu_parallel_thread, task);
            if (ret != 0) {
                /* 创建失败：该任务由调用方串行补做 */
                gplog(LOG_ERR, "pthread_create failed. (task_idx=%d, ret=%d)", index, ret);
                continue;
            }
            task->thread_created = 1;
        }

        /* 本批全部结束后再进入下一批，控制同时在位的查询数 */
        for (index = batch_start; index < batch_end; index++) {
            task = &tasks[index];
            if (task->thread_created != 1) {
                continue;
            }
            ret = pthread_join(task->tid, NULL);
            if (ret != 0) {
                gplog(LOG_ERR, "pthread_join failed. (task_idx=%d, ret=%d)", index, ret);
            }
        }
    }
#else
    /* Windows 不创建线程，全部任务由调用方串行补做 */
    (void)tasks;
    (void)count;
#endif
}

/* 未建线程的任务由主线程补做：单 die、Windows、创建失败的 die 共用这一条路径 */
DCMIDLL_HIDDEN void npu_tasks_serial(struct npu_parallel_task *tasks, int count)
{
    int index;

    for (index = 0; index < count; index++) {
        if (tasks[index].thread_created == 0) {
            tasks[index].result = tasks[index].func(tasks[index].arg);
        }
    }
}