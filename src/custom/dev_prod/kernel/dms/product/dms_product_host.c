/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2025-2025. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/pid.h>
#include <linux/sched.h>
#include <linux/pid_namespace.h>

#include "dms_template.h"
#include "dms/dms_cmd_def.h"
#include "dms_acc_ctrl.h"
#include "devdrv_user_common.h"
#include "devdrv_manager_common.h"
#include "dms_product.h"
#include "dms_product_host.h"

typedef struct {
    unsigned int card_multi_die_policy;
    struct mutex policy_mutex;
} card_multi_die_control;

typedef enum {
    CARD_MUITI_DIE_UNION_POLICY = 0, // A3 多die必须同时通入容器
    CARD_MUITI_DIE_INDEP_POLICY = 1, // A3 支持单die单独通入容器
    CARD_MULTI_DIE_POLICY_MAX = 2
} card_multi_die_policy;

card_multi_die_control g_multi_die_control = {0};

int devdrv_get_work_mode(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    unsigned int work_mode;
    int ret;
#ifndef CFG_SOC_PLATFORM_CLOUD
    struct devdrv_manager_info *manager_info = NULL;
#endif

    if (out == NULL || (out_len != sizeof(unsigned int))) {
        dms_err("Out char is NULL or in_len is wrong.");
        return -EINVAL;
    }

#ifdef CFG_SOC_PLATFORM_CLOUD
    ret = devdrv_manager_get_amp_smp_mode(&work_mode);
    if (ret) {
        dms_err("Get amp smp mode failed. (ret=%d)\n", ret);
        return -EFAULT;
    }
#else
    manager_info = devdrv_get_manager_info();
    if (manager_info == NULL) {
        dms_err("Manager_info is Null\n");
        return -EINVAL;
    }
    work_mode = manager_info->amp_or_smp;
#endif

    ret = memcpy_s((void *)out, out_len, (void *)&work_mode, sizeof(unsigned int));
    if (ret) {
        dms_err("Call memcpy_s failed. (ret=%d)\n", ret);
        return -EINVAL;
    }

    return ret;
}

int devdrv_get_card_multi_die_policy(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    int ret;
    if (out == NULL || (out_len != sizeof(unsigned int))) {
        dms_err("Out char is NULL or out_len is wrong. (out_is_null=%d; out_len=%u)\n", (out == NULL), out_len);
        return -EINVAL;
    }
    mutex_lock(&g_multi_die_control.policy_mutex);
    ret = memcpy_s((void *)out, out_len, (void *)&g_multi_die_control.card_multi_die_policy, sizeof(unsigned int));
    if (ret) {
        dms_err("Call memcpy_s failed. (ret=%d)\n", ret);
        mutex_unlock(&g_multi_die_control.policy_mutex);
        return -ENOMEM;
    }
    mutex_unlock(&g_multi_die_control.policy_mutex);
    return 0;
}

int devdrv_set_card_multi_die_policy(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    unsigned int policy;
    if ((in == NULL) || (in_len != sizeof(unsigned int))) {
        dms_err("Input char is null or in_len is wrong. (in_is_null=%d; in_len=%u)\n", (in == NULL), in_len);
        return -EINVAL;
    }

    policy = *(unsigned int *)in;
    if (policy >= CARD_MULTI_DIE_POLICY_MAX) {
        dms_err("Policy is wrong, policy, policy=%u\n", policy);
        return -EINVAL;
    }
    mutex_lock(&g_multi_die_control.policy_mutex);
    g_multi_die_control.card_multi_die_policy = policy;
    mutex_unlock(&g_multi_die_control.policy_mutex);
    return 0;
}

int devdrv_get_npu_process_names(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    struct npu_process_name_info *info;
    int i;
    int ret;

    if (in == NULL || in_len != sizeof(struct npu_process_name_info)) {
        dms_err("In char is NULL or in_len is wrong. (in_len=%u)\n", in_len);
        return -EINVAL;
    }

    if (out == NULL || out_len != sizeof(struct npu_process_name_info)) {
        dms_err("Out char is NULL or out_len is wrong. (out_len=%u)\n", out_len);
        return -EINVAL;
    }

    info = (struct npu_process_name_info *)in;

    if (info->pid_count < 0 || info->pid_count > MAX_PROC_NUM_IN_DEVICE) {
        dms_err("pid_count is invalid. (pid_count=%d)\n", info->pid_count);
        return -EINVAL;
    }

    for (i = 0; i < info->pid_count; i++) {
        ret = get_comm_by_pid_safe((pid_t)info->pids[i], info->names[i], NPU_PROCESS_NAME_MAX);
        if (ret != 0) {
            dms_err("Get comm for pid %d failed, ret=%d\n", info->pids[i], ret);
        }
    }

    ret = memcpy_s((void *)out, out_len, (void *)info, sizeof(struct npu_process_name_info));
    if (ret) {
        dms_err("Call memcpy_s failed. (ret=%d)\n", ret);
        return -EFAULT;
    }

    return 0;
}

int get_comm_by_pid_safe(pid_t pid, char *comm_buf, size_t buf_size)
{
    struct pid *pid_struct;
    struct task_struct *task;
    char tmp_comm[TASK_COMM_LEN] = {0};
    int ret;

    if (comm_buf == NULL || buf_size == 0)
        return -EINVAL;

    rcu_read_lock();

    pid_struct = find_pid_ns(pid, &init_pid_ns);
    if (pid_struct == NULL) {
        strncpy_s(comm_buf, buf_size, "<INVALID>", sizeof("<INVALID>") - 1);
        rcu_read_unlock();
        return -ESRCH;
    }

    task = pid_task(pid_struct, PIDTYPE_PID);
    if (task == NULL) {
        strncpy_s(comm_buf, buf_size, "<INVALID>", sizeof("<INVALID>") - 1);
        rcu_read_unlock();
        return -ESRCH;
    }

    get_task_comm(tmp_comm, task);
    rcu_read_unlock();

    ret = strncpy_s(comm_buf, buf_size, tmp_comm, TASK_COMM_LEN - 1);
    if (ret != 0) {
        dms_err("strncpy_s failed, ret=%d\n", ret);
        return -EINVAL;
    }

    return 0;
}
