/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2025. All rights reserved.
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
#ifndef QUEUE_UT

#include "ka_kernel_def_pub.h"
#include "ka_ioctl_pub.h"
#include "queue_module.h"
#include "queue_fops.h"

STATIC int queue_open(ka_inode_t *inode, ka_file_t *file)
{
    return queue_drv_open(inode, file);
}

STATIC int queue_release(ka_inode_t *inode, ka_file_t *file)
{
    return queue_drv_release(inode, file);
}

STATIC long queue_ioctl(ka_file_t *filep, unsigned int cmd, unsigned long arg)
{
    struct queue_context *context = filep->private_data;

    if (context == NULL) {
        queue_err("The filep private_data is NULL.\n");
        return -EINVAL;
    }

#ifndef EMU_ST
    if (context->pid != (int)ka_task_get_current()->tgid) {
        queue_warn("Fork thread is not allowed. (cur_pid=%d; file_pid=%d)\n", ka_task_get_current()->tgid,
                   context->pid);
        return -ECHILD;
    }
#endif

    if (_KA_IOC_TYPE(cmd) != QUEUE_IOC_MAGIC || (unsigned int)_KA_IOC_NR(cmd) >= (unsigned int)QUEUE_CMD_MAX) {
        return -EINVAL;
    }

    if (arg == 0) {
        queue_err("Arg is null. (_IOC_NR=%u)\n", _KA_IOC_NR(cmd));
        return -EINVAL;
    }

    if (drv_queue_ioctl_handlers[_KA_IOC_NR(cmd)] == NULL) {
        queue_err("invalid cmd, cmd = %u\n", _KA_IOC_NR(cmd));
        return -EINVAL;
    }

    return drv_queue_ioctl_handlers[_KA_IOC_NR(cmd)](filep, cmd, arg);
}

static const ka_file_operations_t g_queue_fops = {
    .owner = KA_THIS_MODULE,
    .unlocked_ioctl = queue_ioctl,
    .open = queue_open,
    .release = queue_release,
};

STATIC int KA_MODULE_INIT queue_module_init(void)
{
    int ret;

    ret = queue_drv_module_init(&g_queue_fops);
    if (ret != 0) {
        queue_err("module init failed, ret=%d.\n", ret);
        return ret;
    }

    return ret;
}

STATIC void KA_MODULE_EXIT queue_module_exit(void)
{
    queue_drv_module_exit();
}

ka_module_init(queue_module_init);
ka_module_exit(queue_module_exit);

KA_MODULE_LICENSE("GPL");
#else
void queue_module_ut(void)
{
    return;
}
#endif
