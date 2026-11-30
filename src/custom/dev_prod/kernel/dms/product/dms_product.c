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
#include <linux/time.h>
#include <linux/delay.h>
#include <linux/hrtimer.h>
#include <linux/kthread.h>
#include <linux/kfifo.h>
#include <linux/sched.h>
#include <linux/mutex.h>
#include <linux/signal.h>

#include "dms_template.h"
#include "dms/dms_cmd_def.h"
#include "dms_acc_ctrl.h"
#include "devdrv_user_common.h"
#include "devdrv_manager_common.h"
#include "comm_kernel_interface.h"
#include "dms_product.h"
#include "udis.h"
#include "pbl_uda.h"
#include "davinci_interface.h"
#include "pbl_davinci_api.h"
#include "ascend_kernel_hal.h"
#ifdef CFG_FEATURE_DMS_PRODUCT_HOST
#include "dms_product_host.h"
#endif
#ifdef CFG_SOC_PLATFORM_CLOUDV4
#include "ipc/dms_product_ipc.h"
#include "securec.h"
#include "ascend_platform.h"
#include "comm_kernel_interface.h"
#endif
#include <linux/ktime.h>
#ifdef CFG_FEATURE_AO_LOG_COLLECT
#include "ao_log_collect_fs.h"
#endif

BEGIN_DMS_MODULE_DECLARATION(DMS_PRODUCT_CMD_NAME)
BEGIN_FEATURE_COMMAND()
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_GET_PCIE_ID_INFO_ALL, NULL, NULL,
                    DMS_SUPPORT_ALL, devdrv_get_pcie_id_all)
#ifdef CFG_FEATURE_DMS_PRODUCT_HOST
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_GET_WORK_MODE, NULL, NULL, DMS_SUPPORT_ALL,
                    devdrv_get_work_mode)
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_GET_CARD_MULTI_DIE_POLICY, NULL, NULL,
                    DMS_SUPPORT_ALL, devdrv_get_card_multi_die_policy)
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_SET_CARD_MULTI_DIE_POLICY, NULL, NULL,
                    DMS_SUPPORT_ALL, devdrv_set_card_multi_die_policy)
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_GET_NPU_PROCESS_NAMES, NULL, NULL,
                    DMS_SUPPORT_ALL, devdrv_get_npu_process_names)

#if defined(CFG_SOC_PLATFORM_CLOUD_V4)
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_GET_NPU_BOOT_STATUS, NULL, NULL,
                    DMS_SUPPORT_ALL, dms_feature_get_npu_boot_status)
#endif

#if defined(CFG_SOC_PLATFORM_CLOUD_V2) || defined(CFG_SOC_PLATFORM_CLOUD_V4)
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_GET_UTIL_AVERAGE, NULL, NULL,
                    DMS_SUPPORT_ALL, dms_feature_get_util_average)
#endif
#endif

#ifdef CFG_SOC_PLATFORM_CLOUD_V2
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_GET_HCCS_STATUS, NULL, NULL, DMS_SUPPORT_ALL,
                    devdrv_get_hccs_status)
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_GET_MAINBOARD_ID, NULL, NULL,
                    DMS_SUPPORT_ALL, devdrv_get_mainboard_id)
#endif
#ifdef CFG_FEATURE_HCCS_BANDWIDTH
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_GET_HCCS_BANDWIDTH_INFO, NULL, NULL,
                    DMS_SUPPORT_ALL, dms_feature_get_hccs_bandwidth_info)
#endif
#ifdef CFG_FEATURE_PCIE_HCCS_BANDWIDTH
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_GET_PCIE_BANDWIDTH_INFO, NULL, NULL,
                    DMS_SUPPORT_ALL, dms_feature_get_pcie_bandwidth_info)
#endif
#if (defined(CFG_FEATURE_HBM_MANUFACTURER_ID) && !defined(CFG_FEATURE_DMS_PRODUCT_HOST))
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_GET_HBM_MANUFACTURER_ID, NULL, NULL,
                    DMS_SUPPORT_ALL, dms_feature_get_hbm_manufacturer_id)
#endif
#ifdef CFG_SOC_PLATFORM_CLOUD_V4
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_GET_OUTBAND_PCIE_INFO, NULL, NULL,
                    DMS_SUPPORT_ALL, dms_feature_get_pcie_info)
#endif
#ifdef CFG_FEATURE_HCCS_LINK_ERROR_INFO
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_GET_HCCS_LINK_ERROR_INFO, NULL, NULL,
                    DMS_SUPPORT_ALL, dms_feature_get_hccs_link_error_info)
#endif

#ifdef CFG_FEATURE_PCIE_LINK_ERROR_INFO
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_GET_PCIE_LINK_ERROR_INFO, NULL, NULL,
                    DMS_SUPPORT_ALL, dms_feature_get_pcie_link_error_info)
#endif

#ifdef CFG_SOC_PLATFORM_CLOUDV4
ADD_FEATURE_COMMAND(DMS_PRODUCT_CMD_NAME, DMS_MAIN_CMD_PRODUCT, DMS_SUBCMD_SEND_TO_AO_SYNC, NULL, NULL, DMS_SUPPORT_ALL,
                    dms_feature_send_to_ao_sync)
#endif

END_FEATURE_COMMAND()
END_MODULE_DECLARATION()

#ifdef CFG_SOC_PLATFORM_CLOUDV4
STATIC int hbm_mfr_register(unsigned int udevid)
{
    int ret;
    unsigned int hbm_mfr_id;
    struct udis_dev_info set_info = {0};

    ret = dms_feature_get_hbm_manufacturer_id(NULL, (void *)&udevid, sizeof(unsigned int), (void *)&hbm_mfr_id,
                                              sizeof(unsigned int));
    if (ret != 0) {
        dms_err("Get hbm manufacturer_id failed. (udevid=%u; ret=%d)\n", udevid, ret);
        return ret;
    }
    dms_info("Dms udis_hbm_mfr_info : 0x%x\n", hbm_mfr_id);
    ret = sprintf_s(set_info.name, UDIS_MAX_NAME_LEN, "hbm_mfr_id");
    if (ret < 0) {
        dms_err("Sprintf_s failed. (ret=%d)\n", ret);
        return DRV_ERROR_INNER_ERR;
    }
    ret = memcpy_s(set_info.data, UDIS_MAX_DATA_LEN, &hbm_mfr_id, sizeof(unsigned int));
    if (ret != 0) {
        dms_err("Memcpy_s failed. (ret=%d)\n", ret);
        return DRV_ERROR_INNER_ERR;
    }

    set_info.acc_ctrl = DMS_SUPPORT_ALL;
    set_info.data_len = sizeof(unsigned int);

    ret = hal_kernel_set_udis_info(udevid, UDIS_MODULE_DEVMNG, &set_info);
    if (ret != 0) {
        dms_err("Set hbm mfr id udis info failed. (udevid=%u; module_type=%u; name=%s; ret=%d)\n", udevid,
                UDIS_MODULE_DEVMNG, set_info.name, ret);
        return ret;
    }
    dms_info("Dms udis_hbm_mfr_register success. (dev_id=%u)\n", udevid);
    return 0;
}

STATIC int hbm_mfr_notifier_func(unsigned int udevid, enum uda_notified_action action)
{
    int ret = 0;

    if (udevid >= ASCEND_DEV_MAX_NUM) {
        dms_err("Invalid udevid. (udevid=%u)\n", udevid);
        return -EINVAL;
    }

    if (action == UDA_INIT) {
        ret = hbm_mfr_register(udevid);
        if (ret != 0) {
            dms_err("hbm_mfr_task_register failed. (udevid=%u; ret=%d)\n", udevid, ret);
        }
    }

    return ret;
}
#endif

#ifdef CFG_FEATURE_DMS_PRODUCT_HOST
#if defined(CFG_SOC_PLATFORM_CLOUD_V2) || defined(CFG_SOC_PLATFORM_CLOUD_V4)
static struct task_struct *g_util_info_thread = NULL; // 线程描述符（单线程轮询）
static struct dms_util_info g_util_info_fifo[MAX_DEVICE_NUM][UTIL_INFO_RECORD_NUM] = {0}; // 循环buffer数组，每设备一个
static struct mutex g_util_info_mutex[MAX_DEVICE_NUM];                                    // 互斥锁数组
static atomic_t g_util_info_thread_running = ATOMIC_INIT(0);                              // 线程状态
static unsigned int g_device_count = 0;                                                   // 实际设备数量
static unsigned int g_util_record_cnt[MAX_DEVICE_NUM] = {0};                              // 利用率记录计数
static atomic_t g_util_info_full_flag = ATOMIC_INIT(0);                                   // buffer是否已满标志位
static unsigned long error_count_index = 0;                                               // 报错计数
static unsigned int g_util_udevid[MAX_DEVICE_NUM];                                        // 存储物理id的数组
static struct dms_dev_status g_util_udevid_status[MAX_DEVICE_NUM] = {0}; // 存储卡的状态信息数组
static unsigned int g_util_udevid_count[MAX_DEVICE_NUM] = {0};           // 存储卡的启动时间计数
// 获取当前单调时间（毫秒）
static unsigned long get_time_ms(void)
{
    return (unsigned long)(ktime_get_ns() / MILLISECONDS_PER_SECOND);
}

// 速率限制检查：若距离上次打印超过 interval_ms 毫秒，则更新并返回 true
static bool rate_limit(unsigned int interval_ms)
{
    unsigned long now = 0;
    now = get_time_ms();
    if (now - error_count_index >= interval_ms) {
        error_count_index = now;
        return true;
    }
    return false;
}

#ifndef CONFIG_LLT
static int util_info_fifo_put(unsigned int dev_id, struct dms_util_info *util_info)
{
    int ret;
    ret = memcpy_s(&g_util_info_fifo[dev_id][g_util_record_cnt[dev_id]], sizeof(struct dms_util_info), util_info,
                   sizeof(struct dms_util_info));
    if (ret) {
        dms_err("Call memcpy_s failed. (dev_id= %u;ret=%d)\n", dev_id, ret);
        return -EINVAL;
    }

    g_util_record_cnt[dev_id]++;
    if (g_util_record_cnt[dev_id] >= UTIL_INFO_RECORD_NUM) {
        atomic_set(&g_util_info_full_flag, 1);
        g_util_record_cnt[dev_id] = 0;
    }

    return 0;
}
#define UDA_UDEV_INVALID 0xffffffff
static void util_info_udevid_init(void)
{
    unsigned int dev_id;
    unsigned int udev_id;
    int ret;
    for (dev_id = 0; dev_id < g_device_count; dev_id++) {
        g_util_udevid[dev_id] = UDA_UDEV_INVALID;
        ret = uda_devid_to_udevid(dev_id, &udev_id);
        if (ret != 0) {
            continue;
        }
        g_util_udevid[dev_id] = udev_id;
    }
    return;
}

static bool util_check_is_heart_lose(unsigned int udevid)
{
    struct ascend_intf_get_status_para hb_mon_para = {0};
    int ret;
    unsigned int status;
    hb_mon_para.type = DAVINCI_STATUS_TYPE_DEVICE;
    hb_mon_para.para.device_id = udevid;
    ret = ascend_intf_get_status(hb_mon_para, &status);
    if (ret != 0) {
        return true;
    }

    if ((status & DAVINCI_INTF_DEVICE_STATUS_HEARTBIT_LOST) != 0) {
        return true;
    }
    return false;
}

#define UDEV_STATUS_OFFLINE 0
#define UDEV_STATUS_ONLINE 1
static void util_udevid_status_info_init(void)
{
    int i;
    for (i = 0; i < MAX_DEVICE_NUM; i++) {
        g_util_udevid_status[i].udevid = UDA_UDEV_INVALID;
        g_util_udevid_status[i].status = UDEV_STATUS_OFFLINE;
    }
    return;
}

void util_udevid_status_set(unsigned int udev_id, unsigned int status)
{
    int i;
    for (i = 0; i < MAX_DEVICE_NUM; i++) {
        if (g_util_udevid_status[i].udevid == udev_id) {
            g_util_udevid_status[i].status = status;
            dms_info("util udevid(%u) status (%u) set.\n", udev_id, status);
            break;
        }
        if (g_util_udevid_status[i].udevid == UDA_UDEV_INVALID) {
            g_util_udevid_status[i].udevid = udev_id;
            g_util_udevid_status[i].status = status;
            dms_info("util udevid(%u) status (%u) set.\n", udev_id, status);
            break;
        }
    }
    return;
}

unsigned int util_udevid_status_get(unsigned int udev_id)
{
    int i;
    for (i = 0; i < g_device_count; i++) {
        if (g_util_udevid_status[i].udevid == udev_id) {
            return g_util_udevid_status[i].status;
        }
    }
    return UDEV_STATUS_OFFLINE;
}

void util_udevid_count_clear(unsigned int udev_id)
{
    int i;
    for (i = 0; i < MAX_DEVICE_NUM; i++) {
        if (g_util_udevid[i] == udev_id) {
            g_util_udevid_count[i] = 0;
            break;
        }
    }
    return;
}

void util_all_udevid_count_add(void)
{
    int i;
    for (i = 0; i < g_device_count; i++) {
        g_util_udevid_count[i]++;
    }
    return;
}

STATIC int util_host_notifier_func(unsigned int udev_id, enum uda_notified_action action)
{
    if (action == UDA_INIT) {
        util_udevid_status_set(udev_id, UDEV_STATUS_ONLINE);
        util_udevid_count_clear(udev_id);
    } else if (action == UDA_UNINIT) {
        util_udevid_status_set(udev_id, UDEV_STATUS_OFFLINE);
    } else if (action == UDA_HOTRESET) {
        util_udevid_status_set(udev_id, UDEV_STATUS_OFFLINE);
    } else if (action == UDA_PRE_HOTRESET) {
        util_udevid_status_set(udev_id, UDEV_STATUS_OFFLINE);
    } else if ((action == UDA_HOTRESET_CANCEL) || (action == UDA_PRE_HOTRESET_CANCEL)) {
        util_udevid_status_set(udev_id, UDEV_STATUS_ONLINE);
    }
    return 0;
}
#define UIIL_HOST_NOTIFIER "util_host"
#define UDA_PRI5 5
int util_udevid_status_init(void)
{
    struct uda_dev_type type = {0};
    int ret;
    uda_davinci_near_real_entity_type_pack(&type);
    // udis的优先级是4，保证在udis处理完成后处理
    ret = uda_notifier_register(UIIL_HOST_NOTIFIER, &type, UDA_PRI5, util_host_notifier_func);
    if (ret != 0) {
        dms_err("Register notifier failed. (ret=%d)\n", ret);
        return ret;
    }
    util_udevid_status_info_init();
    return 0;
}
#define UTIL_INFO_COLLECT_MAX_COUNT 10
/* 线程函数 */
static int util_info_collect_thread(void *data)
{
    struct dms_util_info util_info;
    unsigned int dev_id;
    int ret;
    int ret_lock;

    allow_signal(SIGTERM);
    ret = util_udevid_status_init();
    if (ret != 0) {
        dms_err("util_udevid_status_init failed. (ret=%d)\n", ret);
        return ret;
    }
    atomic_set(&g_util_info_thread_running, 1);
    while (!kthread_should_stop()) {
        g_device_count = uda_get_detected_phy_dev_num();
        // 内核态需要使用物理id获取数据，因此要做一次逻辑id转换成物理id的操作。
        util_info_udevid_init();
        /* 遍历所有设备依次采集 */
        for (dev_id = 0; dev_id < g_device_count; dev_id++) {
            util_info.dev_id = dev_id;
            if (g_util_udevid[dev_id] == UDA_UDEV_INVALID) {
                continue;
            }
            if (util_check_is_heart_lose(g_util_udevid[dev_id])) {
                continue;
            }
            // 卡在刚上线时候先做1s的延时，保证udis的数据已经准备好
            if (util_udevid_status_get(g_util_udevid[dev_id]) != UDEV_STATUS_ONLINE) {
                continue;
            }
            if (g_util_udevid_count[dev_id] < UTIL_INFO_COLLECT_MAX_COUNT) {
                continue;
            }
            ret = dms_get_all_util_info(g_util_udevid[dev_id], &util_info);
            if (ret != 0) {
                if (rate_limit(LOG_LIMIT_MS)) {
                    dms_err("dms_get_all_util_info failed. (dev_id=%u; ret=%d)", dev_id, ret);
                }
                continue;
            }
            /* 写入对应设备的buffer */
            ret_lock = mutex_lock_interruptible(&g_util_info_mutex[dev_id]);
            if (ret_lock != 0) {
                dms_err("mutex_lock failed. (dev_id=%u)", dev_id);
                continue;
            }
            ret = util_info_fifo_put(dev_id, &util_info);
            mutex_unlock(&g_util_info_mutex[dev_id]);
        }
        util_all_udevid_count_add();
        msleep(SLEEP_MS_TIME);
    }

    atomic_set(&g_util_info_thread_running, 0); // 线程状态置为退出
    return 0;
}

int dms_feature_get_npu_boot_status(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    unsigned int *dev_id;
    unsigned int *status;

    if ((in == NULL) || (in_len != sizeof(unsigned int))) {
        dms_err("Invalid input parameter.");
        return -EINVAL;
    }

    if ((out == NULL) || (out_len != sizeof(unsigned int))) {
        dms_err("Invalid output parameter.");
        return -EINVAL;
    }

    dev_id = (unsigned int *)in;
    status = (unsigned int *)out;
    *status = util_udevid_status_get(g_util_udevid[*dev_id]);

    return 0;
}
#endif
#endif
#endif

int dms_product_init(void)
{
#ifdef CFG_SOC_PLATFORM_CLOUDV4
    int ret = 0;
    struct uda_dev_type type = {0};
    uda_davinci_local_real_agent_type_pack(&type);
    ret = uda_notifier_register(HBM_MFR_NOTIFIER, &type, UDA_PRI3, hbm_mfr_notifier_func);
    if (ret != 0) {
        dms_err("hbm_mfr_notifier_func for pf failed. (ret=%d)\n", ret);
        return ret;
    }
#endif
#ifdef CFG_FEATURE_DMS_PRODUCT_HOST
#if defined(CFG_SOC_PLATFORM_CLOUD_V2) || defined(CFG_SOC_PLATFORM_CLOUD_V4)
    int i;
    g_device_count = uda_get_detected_phy_dev_num();

    for (i = 0; i < MAX_DEVICE_NUM; i++) {
        mutex_init(&g_util_info_mutex[i]);
    }
#ifndef CONFIG_LLT
    g_util_info_thread = kthread_run(util_info_collect_thread, NULL, "util_info_collect");
    if (IS_ERR(g_util_info_thread)) {
        dms_err("Create util_info_collect thread failed.");
        return PTR_ERR(g_util_info_thread);
    }
#else
    g_util_info_thread = (struct task_struct *)1;
#endif
#endif
#endif
#ifdef CFG_FEATURE_AO_LOG_COLLECT
    u32 i;
    dms_ao_log_top_fs_init();
    for (i = 0; i < AO_LOG_MAX_DEV_NUM; i++) {
        dms_ao_log_fs_init(i);
        dms_ao_uart_fs_init(i);
        dms_ao_cnt_fs_init(i);
    }
#endif

    CALL_INIT_MODULE(DMS_PRODUCT_CMD_NAME);
    return 0;
}

void dms_product_exit(void)
{
#ifdef CFG_SOC_PLATFORM_CLOUDV4
    int ret = 0;
    struct uda_dev_type agent_type = {0};
    uda_davinci_local_real_agent_type_pack(&agent_type);
    ret = uda_notifier_unregister(HBM_MFR_NOTIFIER, &agent_type);
    if (ret != 0) {
        dms_err("hbm uda_notifier_unregister failed. (ret=%d)\n", ret);
    }
#endif
#ifdef CFG_FEATURE_DMS_PRODUCT_HOST
#if defined(CFG_SOC_PLATFORM_CLOUD_V2) || defined(CFG_SOC_PLATFORM_CLOUD_V4)
    unsigned int i;
#ifndef CONFIG_LLT
    int ret_host = 0;
    struct uda_dev_type type = {0};
    if (g_util_info_thread != NULL) {
        kthread_stop(g_util_info_thread);
        g_util_info_thread = NULL;
    }
    uda_davinci_near_real_entity_type_pack(&type);
    ret_host = uda_notifier_unregister(UIIL_HOST_NOTIFIER, &type);
    if (ret_host != 0) {
        dms_err("host util uda_notifier_unregister failed. (ret=%d)\n", ret_host);
    }
#else
    g_util_info_thread = NULL;
#endif

    for (i = 0; i < MAX_DEVICE_NUM; i++) {
        if (memset_s(&g_util_info_fifo[i], sizeof(struct dms_util_info) * UTIL_INFO_RECORD_NUM, 0,
                     sizeof(struct dms_util_info) * UTIL_INFO_RECORD_NUM) != 0) {
            dms_err("memset_s failed. (dev_id=%u)\n", i);
        }
        g_util_record_cnt[i] = 0;
        mutex_destroy(&g_util_info_mutex[i]);
    }
    atomic_set(&g_util_info_full_flag, 0);
#endif
#endif
#ifdef CFG_FEATURE_AO_LOG_COLLECT
    dms_ao_log_top_fs_uninit();
#endif
    CALL_EXIT_MODULE(DMS_PRODUCT_CMD_NAME);
}

int devdrv_get_pcie_id_all(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    struct dmanage_pcie_id_info_all *pcie_id_info = NULL;
    struct devdrv_pcie_id_info id_info = {0};
    unsigned int dev_id, virt_id, vfid;
    int ret;

    if (in == NULL || (in_len != sizeof(unsigned int))) {
        dms_err("Input char is NULL or in_len is wrong.");
        return -EINVAL;
    }

    if (out == NULL || (out_len != sizeof(struct dmanage_pcie_id_info_all))) {
        dms_err("Out char is NULL or in_len is wrong.");
        return -EINVAL;
    }

    virt_id = *(unsigned int *)in;
    ret = devdrv_manager_container_logical_id_to_physical_id(virt_id, &dev_id, &vfid);
    if (ret != 0) {
        dms_err("Can't transfor virt id, (virt id = %u, ret = %d)\n", virt_id, ret);
        return ret;
    }

    ret = devdrv_get_pcie_id_info(dev_id, &id_info);
    if (ret != 0) {
        dms_err("Devdrv_get_pcie_id_info failed.\n");
        return ret;
    }

    pcie_id_info = (struct dmanage_pcie_id_info_all *)out;
    pcie_id_info->venderid = id_info.venderid;
    pcie_id_info->subvenderid = id_info.subvenderid;
    pcie_id_info->deviceid = id_info.deviceid;
    pcie_id_info->subdeviceid = id_info.subdeviceid;
    pcie_id_info->domain = id_info.domain;
    pcie_id_info->bus = id_info.bus;
    pcie_id_info->device = id_info.device;
    pcie_id_info->fn = id_info.fn;

    return 0;
}

int devdrv_get_mainboard_id(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    int ret;
    unsigned int board_id, mainboard_id;
    unsigned int device_id;
    struct devdrv_info *device_info = NULL;

    if (in == NULL || (in_len != sizeof(unsigned int))) {
        dms_err("In char is NULL or in_len is wrong.\n");
        return -EINVAL;
    }

    if (out == NULL || (out_len != sizeof(unsigned int))) {
        dms_err("Out char is NULL or out_len is wrong.\n");
        return -EINVAL;
    }

    device_id = *(unsigned int *)in;
    device_info = devdrv_manager_get_devdrv_info(device_id);
    if (device_info == NULL) {
        dms_err("The device_info is Null. (device_id=%u)\n", device_id);
        return -EINVAL;
    }
    board_id = device_info->board_id >> A2_BOARD_TYPE_SHIFT;
    if ((board_id <= A2_CARD_BOARD_TYPE_MAX) && (board_id >= A2_CARD_BOARD_TYPE_MIN)) {
        // A2标卡形态，mainboardid置为默认非法值
        mainboard_id = A2_CARD_DEFAULT_MAINBOARD_ID;
    } else {
        mainboard_id = device_info->mainboard_id;
    }

    ret = memcpy_s((void *)out, out_len, (void *)&mainboard_id, sizeof(unsigned int));
    if (ret) {
        dms_err("Call memcpy_s failed. (ret=%d)\n", ret);
        return -EINVAL;
    }

    return ret;
}

#ifdef CFG_FEATURE_HCCS_BANDWIDTH
typedef struct {
    struct hrtimer timer;        // 高精度定时器
    int info_status;             // 状态信息
    wait_queue_head_t waitqueue; // 等待队列
} hccs_context_t;

STATIC const unsigned long hccs_hdlc_phy_addr[LINK_NUM] = {
    HCCS_HDLC2_BASE_ADDR, HCCS_HDLC2_BASE_ADDR, HCCS_HDLC3_BASE_ADDR, HCCS_HDLC3_BASE_ADDR,
    HCCS_HDLC0_BASE_ADDR, HCCS_HDLC0_BASE_ADDR, HCCS_HDLC1_BASE_ADDR, HCCS_HDLC1_BASE_ADDR,
};

STATIC void dms_hccs_bandwidth_trans(hccs_statistic_info *hccs_statistic_infofir,
                                     hccs_statistic_info *hccs_statistic_infolast,
                                     hccs_link_bandwidth_t *hccs_link_bandwidth)
{
    int i;
    unsigned int tx_diff;
    unsigned int rx_diff;
    for (i = 0; i < HCCS_MAX_PCS_NUM; i++) {
        if (hccs_statistic_infolast->tx_cnt[i] < hccs_statistic_infofir->tx_cnt[i]) {
            tx_diff = (U32_MAX - hccs_statistic_infofir->tx_cnt[i] + hccs_statistic_infolast->tx_cnt[i] + OVERFLOWADD);
        } else {
            tx_diff = hccs_statistic_infolast->tx_cnt[i] - hccs_statistic_infofir->tx_cnt[i];
        }
        hccs_link_bandwidth->tx_bandwidth[i] = tx_diff;

        if (hccs_statistic_infolast->rx_cnt[i] < hccs_statistic_infofir->rx_cnt[i]) {
            rx_diff = (U32_MAX - hccs_statistic_infofir->rx_cnt[i] + hccs_statistic_infolast->rx_cnt[i] + OVERFLOWADD);
        } else {
            rx_diff = hccs_statistic_infolast->rx_cnt[i] - hccs_statistic_infofir->rx_cnt[i];
        }
        hccs_link_bandwidth->rx_bandwidth[i] = rx_diff;
    }
}

STATIC enum hrtimer_restart hccs_bandwidth_hrtimer_callback(struct hrtimer *timer)
{
    hccs_context_t *ctx = container_of(timer, hccs_context_t, timer); // 获取上下文
    ctx->info_status = INFO_TRUE;                                     // 设置状态
    wake_up_interruptible(&ctx->waitqueue);
    return HRTIMER_NORESTART;
}

STATIC void init_hrtimer(hccs_link_bandwidth_t *hccs_link_bandwidth, hccs_context_t *ctx)
{
    ktime_t interval;
    unsigned long nsecs;
    int profiling_time = hccs_link_bandwidth->profiling_time;
    nsecs = (unsigned long)profiling_time * MS_TO_NS;
    interval = ktime_set(0, nsecs);
    hrtimer_init(&ctx->timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
    ctx->timer.function = hccs_bandwidth_hrtimer_callback;
    hrtimer_start(&ctx->timer, interval, HRTIMER_MODE_REL);
}

STATIC int dms_get_hccs_bandwidth_info(unsigned int dev_id, hccs_statistic_info *hccs_statistic)
{
    unsigned int i = 0;
    int ret;
    unsigned long link_index;
    void __iomem *hccs_base_addr = NULL;
    devdrv_hardware_info_t hardware_info = {0};

    ret = hal_kernel_get_hardware_info(dev_id, &hardware_info);
    if (ret != 0) {
        dms_err("Failed to invoke hal_kernel_get_hardware_info. (devid=%u; ret=%d)\n", dev_id, ret);
        return ret;
    }

    for (i = 0; i < LINK_NUM; i++) {
        hccs_base_addr = ioremap(hccs_hdlc_phy_addr[i] + hardware_info.phy_addr_offset, HCCS_HDLC_REG_MAP_SIZE);
        if (hccs_base_addr == NULL) {
            dms_err("Failed to ioremap for hdlc info. (dev_id=%u)\n", dev_id);
            return -ENOMEM;
        }
        link_index = i % HDLC_LINK_HCCS_NUM;
        hccs_statistic->tx_cnt[i] = hccs_reg_read(((unsigned long)(uintptr_t)hccs_base_addr) +
                                                  (HCCS_HDLC_TX_CNT_ADDR + (link_index * HCCS_HDLC_REG_SIZE)));

        hccs_statistic->rx_cnt[i] = hccs_reg_read(((unsigned long)(uintptr_t)hccs_base_addr) +
                                                  (HCCS_HDLC_RX_CNT_ADDR + (link_index * HCCS_HDLC_REG_SIZE)));
        iounmap(hccs_base_addr);
        hccs_base_addr = NULL;
    }
    return 0;
}

STATIC int dms_get_hccs_bandwidth_by_dev_id(unsigned int dev_id, hccs_link_bandwidth_t *hccs_link_bandwidth)
{
    int ret;
    hccs_context_t ctx = {0}; // 局部变量，存储上下文信息
    hccs_statistic_info hccs_statistic_infofir = {0};
    hccs_statistic_info hccs_statistic_infolast = {0};
    // 初始化等待队列
    init_waitqueue_head(&ctx.waitqueue);
    if ((hccs_link_bandwidth->profiling_time < PROFILING_TIME_HCCS_MIN) ||
        (hccs_link_bandwidth->profiling_time > PROFILING_TIME_HCCS_MAX)) {
        dms_err("Get hccs bandwidth profiling time invalid. (device_id=%u; profiling_time=%d)\n", dev_id,
                hccs_link_bandwidth->profiling_time);
        return -EINVAL;
    }
    ret = dms_get_hccs_bandwidth_info(dev_id, &hccs_statistic_infofir);
    if (ret != 0) {
        return ret;
    }

    init_hrtimer(hccs_link_bandwidth, &ctx);
    ret = wait_event_interruptible_timeout(ctx.waitqueue, ctx.info_status == INFO_TRUE,
                                           msecs_to_jiffies(hccs_link_bandwidth->profiling_time));
    // 任务完成，关闭定时器
    hrtimer_cancel(&ctx.timer);
    if (ret == 0) {
        dms_err("Profiling time out\n");
        return -ETIMEDOUT;
    } else if (ret < 0) {
        // 处理信号中断
        dms_err("Wait queue interrupted by signal\n");
        return -EINTR;
    }
    ctx.info_status = INFO_FALSE; // 重置状态

    ret = dms_get_hccs_bandwidth_info(dev_id, &hccs_statistic_infolast);
    if (ret != 0) {
        return ret;
    }

    dms_hccs_bandwidth_trans(&hccs_statistic_infofir, &hccs_statistic_infolast, hccs_link_bandwidth);
    return 0;
}

STATIC int dms_get_hccs_bandwidth(struct dms_get_device_info_in *in, unsigned int *out_size)
{
    int ret;
    hccs_link_bandwidth_t hccs_link_bandwidth = {0};

    ret = copy_from_user(&hccs_link_bandwidth, (void *)(uintptr_t)in->buff, sizeof(hccs_link_bandwidth_t));
    if (ret != 0) {
        dms_err("Copy_from_user failed. (dev_id=%u; ret=%d)\n", in->dev_id, ret);
        return ret;
    }

    ret = dms_get_hccs_bandwidth_by_dev_id(in->dev_id, &hccs_link_bandwidth);
    if (ret != 0) {
        return ret;
    }

    ret = copy_to_user((void *)(uintptr_t)in->buff, &hccs_link_bandwidth, sizeof(hccs_link_bandwidth_t));
    if (ret != 0) {
        dms_err("Copy_from_user failed. (dev_id=%u; ret=%d)\n", in->dev_id, ret);
        return ret;
    }

    *out_size = sizeof(hccs_link_bandwidth_t);
    return 0;
}

int dms_feature_get_hccs_bandwidth_info(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    int ret;
    struct dms_get_device_info_in *input = NULL;
    struct dms_get_device_info_out *output = {0};
    unsigned int out_size = 0;

    if ((in == NULL) || (in_len != sizeof(struct dms_get_device_info_in))) {
        dms_err("Input argument is null, or in_len is wrong. (in_len=%u)\n", in_len);
        return -EINVAL;
    }

    input = (struct dms_get_device_info_in *)in;
    if ((input->buff == NULL) || (input->buff_size < sizeof(hccs_link_bandwidth_t))) {
        dms_err("Input buffer is null or buffer size is not valild. (buff_is_null=%d; buff_size=%u)\n",
                (input->buff == NULL), input->buff_size);
        return -EINVAL;
    }

    output = (struct dms_get_device_info_out *)out;
    if ((out == NULL) || (out_len != sizeof(struct dms_get_device_info_out))) {
        dms_err("Output argument is null or out_len is wrong. (buff_is_null=%d; out_len=%u)\n", (out == NULL), out_len);
        return -EINVAL;
    }

    ret = dms_get_hccs_bandwidth(input, &out_size);
    if (ret != 0) {
        dms_err("Dms get hccs bandwidth failed. (dev_id=%u; ret=%d)\n", input->dev_id, ret);
        return ret;
    }

    output->out_size = out_size;
    return 0;
}
#endif

#ifdef CFG_FEATURE_PCIE_HCCS_BANDWIDTH
STATIC void dms_pcie_bandwidth_trans(pcie_link_bandwidth_t *pcie_link_bandwidth)
{
    /* trans bandwith from bytes/us to Mbytes/ms */
    int i;

    for (i = 0; i < AGENTDRV_PROF_DATA_NUM; i++) {
        pcie_link_bandwidth->rx_cpl_bw[i] = (pcie_link_bandwidth->rx_cpl_bw[i] * PROFILING_US_TRANS_TO_MS) /
                                            PROFILING_BYTE_TRANS_TO_MBYTE;
        pcie_link_bandwidth->rx_np_bw[i] = (pcie_link_bandwidth->rx_np_bw[i] * PROFILING_US_TRANS_TO_MS) /
                                           PROFILING_BYTE_TRANS_TO_MBYTE;
        pcie_link_bandwidth->rx_p_bw[i] = (pcie_link_bandwidth->rx_p_bw[i] * PROFILING_US_TRANS_TO_MS) /
                                          PROFILING_BYTE_TRANS_TO_MBYTE;
        pcie_link_bandwidth->tx_cpl_bw[i] = (pcie_link_bandwidth->tx_cpl_bw[i] * PROFILING_US_TRANS_TO_MS) /
                                            PROFILING_BYTE_TRANS_TO_MBYTE;
        pcie_link_bandwidth->tx_np_bw[i] = (pcie_link_bandwidth->tx_np_bw[i] * PROFILING_US_TRANS_TO_MS) /
                                           PROFILING_BYTE_TRANS_TO_MBYTE;
        pcie_link_bandwidth->tx_p_bw[i] = (pcie_link_bandwidth->tx_p_bw[i] * PROFILING_US_TRANS_TO_MS) /
                                          PROFILING_BYTE_TRANS_TO_MBYTE;
    }

    return;
}

STATIC int dms_get_pcie_bandwidth_by_dev_id(unsigned int dev_id, pcie_link_bandwidth_t *pcie_link_bandwidth)
{
    int ret;
    struct prof_peri_para prof_para = {0};
    struct agentdrv_profiling_buf agentdrv_profiling_buf_temp = {0};

    if ((pcie_link_bandwidth->profiling_time < 0) || (pcie_link_bandwidth->profiling_time > PROFILING_TIME_MAX)) {
        dms_err("Get pcie bandwidth profiling time invalid. (device_id=%u; profiling_time=%d)\n", dev_id,
                pcie_link_bandwidth->profiling_time);
        return -EINVAL;
    }

    prof_para.device_id = dev_id;
    prof_para.buff = &agentdrv_profiling_buf_temp;
    prof_para.buff_len = sizeof(struct agentdrv_profiling_buf);

    ret = agentdrv_pcie_profiling_open(prof_para);
    if (ret != 0) {
        dms_err("Start pcie bandwidth profiling failed. (device_id=%u; ret=%d)\n", dev_id, ret);
        return ret;
    }

    msleep(pcie_link_bandwidth->profiling_time);

    ret = agentdrv_pcie_profiling_sampling(prof_para);
    if (ret < 0) {
        dms_err("Get pcie bandwidth profiling data failed. (device_id=%u; ret=%d)\n", dev_id, ret);
        return ret;
    }

    ret = agentdrv_pcie_profiling_close(prof_para);
    if (ret != 0) {
        dms_err("Stop pcie bandwidth profiling failed. (device_id=%u; ret=%d)\n", dev_id, ret);
        return ret;
    }

    ret = memcpy_s(pcie_link_bandwidth->tx_p_bw, sizeof(struct agentdrv_profiling_buf) - sizeof(u32) - sizeof(u64),
                   agentdrv_profiling_buf_temp.tx_p_bw,
                   sizeof(struct agentdrv_profiling_buf) - sizeof(u32) - sizeof(u64));
    if (ret != 0) {
        dms_err("Copy pcie bandwidth profiling result failed. (device_id=%u; ret=%d)\n", dev_id, ret);
        return ret;
    }

    dms_pcie_bandwidth_trans(pcie_link_bandwidth);

    return 0;
}

STATIC int dms_get_pcie_bandwidth(struct dms_get_device_info_in *in, unsigned int *out_size)
{
    int ret;
    pcie_link_bandwidth_t pcie_link_bandwidth = {0};

    ret = copy_from_user(&pcie_link_bandwidth, (void *)(uintptr_t)in->buff, sizeof(pcie_link_bandwidth_t));
    if (ret != 0) {
        dms_err("copy_from_user failed. (dev_id=%u; ret=%d)\n", in->dev_id, ret);
        return ret;
    }

    ret = dms_get_pcie_bandwidth_by_dev_id(in->dev_id, &pcie_link_bandwidth);
    if (ret != 0) {
        return ret;
    }

    ret = copy_to_user((void *)(uintptr_t)in->buff, &pcie_link_bandwidth, sizeof(pcie_link_bandwidth_t));
    if (ret != 0) {
        dms_err("copy_to_user failed. (dev_id=%u; ret=%d)\n", in->dev_id, ret);
        return ret;
    }

    *out_size = sizeof(pcie_link_bandwidth_t);
    return 0;
}

int dms_feature_get_pcie_bandwidth_info(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    int ret;
    struct dms_get_device_info_in *input = NULL;
    struct dms_get_device_info_out *output = {0};
    unsigned int out_size = 0;

    if ((in == NULL) || (in_len != sizeof(struct dms_get_device_info_in))) {
        dms_err("Input argument is null, or in_len is wrong. (in_len=%u)\n", in_len);
        return -EINVAL;
    }

    input = (struct dms_get_device_info_in *)in;
    if ((input->buff == NULL) || (input->buff_size < sizeof(pcie_link_bandwidth_t))) {
        dms_err("Input buffer is null or buffer size is not valild. (buff_is_null=%d; buff_size=%u)\n",
                (input->buff != NULL), input->buff_size);
        return -EINVAL;
    }

    output = (struct dms_get_device_info_out *)out;
    if ((out == NULL) || (out_len != sizeof(struct dms_get_device_info_out))) {
        dms_err("Output argument is null, or out_len is wrong. (out_len=%u)\n", out_len);
        return -EINVAL;
    }

    ret = dms_get_pcie_bandwidth(input, &out_size);
    if (ret != 0) {
        dms_err("Dms get pcie bandwidth failed. (dev_id=%u; ret=%d)\n", input->dev_id, ret);
        return ret;
    }

    output->out_size = out_size;
    return 0;
}
#endif

#if (defined(CFG_FEATURE_HBM_MANUFACTURER_ID) && !defined(CFG_FEATURE_DMS_PRODUCT_HOST))
#ifndef CFG_SOC_PLATFORM_CLOUD_V4
STATIC int dms_get_chip_die_offset(u32 dev_id, u64 *chip_base_addr, u64 *chip_offset, u64 *die_offset)
{
    u32 connect_type;

    connect_type = devdrv_get_connect_protocol(dev_id);
    if (connect_type == CONNECT_PROTOCOL_PCIE) {
        *chip_base_addr = FULLMESH_CHIP_BASE_ADDR;
        *chip_offset = FULLMESH_CHIP_OFFSET;
        *die_offset = FULLMESH_DIE_OFFSET;
    } else if (connect_type == CONNECT_PROTOCOL_HCCS) {
        *chip_base_addr = HCCS_CHIP_BASE_ADDR;
        *chip_offset = HCCS_CHIP_OFFSET;
        *die_offset = HCCS_DIE_OFFSET;
    } else {
        return -EINVAL;
    }

    return 0;
}

STATIC int dms_get_local_sram_base_addr(u32 dev_id, u64 *base)
{
    int ret;
    u32 chip_id, die_id;
    u64 chip_base_addr, chip_offset, die_offset;

    ret = devdrv_get_chip_die_id(dev_id, &chip_id, &die_id); /* get chip id and die id by device id */
    if (ret != 0) {
        dms_err("Get chip id and die id failed, dev_id = %u\n", dev_id);
        return ret;
    }

    ret = dms_get_chip_die_offset(dev_id, &chip_base_addr, &chip_offset, &die_offset);
    if (ret != 0) {
        dms_err("Get chip and die offset failed, dev_id = %u\n", dev_id);
        return ret;
    }
    // 主die从die的hbm厂家相同，当前bios值写入主die数据，统一从主die获取，不添加从die偏移
    *base = chip_base_addr + (uint64_t)chip_id * chip_offset;
    return 0;
}
#endif

int dms_feature_get_hbm_manufacturer_id(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    unsigned int *manufacturer_id = NULL;
    u32 tmp_manufacturer_id = MANUFACTURER_ID_ERROR;
    u64 chip_base = CHIP_BASE_ADDR;
    u64 load_sram_base;
    void __iomem *manufacturer_sram_base = NULL;
#ifndef CFG_SOC_PLATFORM_CLOUD_V4
    int ret;
    unsigned int dev_id;
#endif
    if ((in == NULL) || (in_len != sizeof(unsigned int))) {
        dms_err("Input char is NULL or in_len is wrong.");
        return -EINVAL;
    }

    if ((out == NULL) || (out_len != sizeof(unsigned int))) {
        dms_err("Output argument is null, or out_len is wrong. (out_len=%u)\n", out_len);
        return -EINVAL;
    }

    manufacturer_id = (unsigned int *)out;

#ifndef CFG_SOC_PLATFORM_CLOUD_V4
    dev_id = *(unsigned int *)in;
    ret = dms_get_local_sram_base_addr(dev_id, &chip_base);
    if (ret != 0) {
        dms_err("Get local sram base addr failed. (ret=%d)\n", ret);
        return -EINVAL;
    }
#endif

    load_sram_base = chip_base + DEVDRV_LOAD_SRAM_ADDR;
    manufacturer_sram_base = ioremap(load_sram_base + DEVDRV_MANUFACTURER_ID_OFFSET, DEVDRV_LOAD_SRAM_SIZE);
    if (manufacturer_sram_base == NULL) {
        dms_err("Sram ioremap error.\n");
        return -EINVAL;
    }

    tmp_manufacturer_id = readl((void __iomem *)manufacturer_sram_base);

    iounmap(manufacturer_sram_base);
    manufacturer_sram_base = NULL;
    *manufacturer_id = tmp_manufacturer_id;
    return 0;
}
#endif

#if defined(CFG_SOC_PLATFORM_CLOUD_V4)
int dms_feature_get_pcie_info(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    unsigned int *pcie_info = NULL;
    u32 val = PCIE_INFO_ERROR;

    u64 chip_base = PCIE_CHIP_BASE_ADDR;
    u64 pcie_base;
    void __iomem *pcie_reg_base = NULL;

    if ((in == NULL) || (in_len != sizeof(unsigned int))) {
        dms_err("Input char is NULL or in_len is wrong.");
        return -EINVAL;
    }

    if ((out == NULL) || (out_len != sizeof(unsigned int))) {
        dms_err("Output argument is null, or out_len is wrong. (out_len=%u)\n", out_len);
        return -EINVAL;
    }

    pcie_info = (unsigned int *)out;
    pcie_base = chip_base + DEVDRV_PCIE_INFO_ADDR;

    pcie_reg_base = ioremap(pcie_base, PCIE_ADDR_SIZE);
    if (pcie_reg_base == NULL) {
        dms_err("Pcie ioremap error.\n");
        return -EINVAL;
    }

    val = readl((void __iomem *)(pcie_reg_base + PCIE_OFFSET));

    iounmap(pcie_reg_base);
    pcie_reg_base = NULL;

    *pcie_info = val;

    return 0;
}
#endif

#ifdef CFG_SOC_PLATFORM_CLOUD_V2
int devdrv_get_hccs_status(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    int ret;
    unsigned int device_id;
    unsigned int hccs_group_id[HCCS_GROUP_SUPPORT_MAX_CHIPNUM] = {0};
    unsigned int hccs_link_status = 0;

    if ((in == NULL) || (in_len != sizeof(unsigned int))) {
        dms_err("In char is NULL or in_len is wrong.\n");
        return -EINVAL;
    }

    if ((out == NULL) || (out_len != sizeof(unsigned int))) {
        dms_err("Out char is NULL or out_len is wrong.\n");
        return -EINVAL;
    }

    device_id = *(unsigned int *)in;
    ret = devdrv_get_hccs_link_status_and_group_id(device_id, &hccs_link_status, hccs_group_id,
                                                   HCCS_GROUP_SUPPORT_MAX_CHIPNUM);
    if (ret != 0) {
        dms_err("Get hccs link status and group id failed, ret=[%d] (device_id=[%u])\n", ret, device_id);
        return -EINVAL;
    }

    ret = memcpy_s((void *)out, out_len, (void *)&hccs_link_status, sizeof(unsigned int));
    if (ret) {
        dms_err("Call memcpy_s failed. (ret=[%d])\n", ret);
        return -EINVAL;
    }

    return ret;
}
#endif

#ifdef CFG_FEATURE_HCCS_LINK_ERROR_INFO
STATIC int dms_get_link_error_info_details(unsigned int dev_id, struct hccs_statistic_info *hccs_statistic)
{
    int ret;
    void __iomem *hccs_base_addr = NULL;
    devdrv_hardware_info_t hardware_info = {0};

    ret = hal_kernel_get_hardware_info(dev_id, &hardware_info);
    if (ret != 0) {
        dms_err("Failed to invoke hal_kernel_get_hardware_info. (devid=%u; ret=%d)\n", dev_id, ret);
        return ret;
    }

    hccs_base_addr = ioremap(HDLC0_BASE_ADDR + hardware_info.phy_addr_offset, HDLC_REG_MAP_SIZE);
    if (hccs_base_addr == NULL) {
        dms_err("Failed to ioremap for hdlc info. (dev_id=%u)\n", dev_id);
        return -ENOMEM;
    }
    hccs_statistic->retry_cnt[0] = hccs_reg_read(((unsigned long)(uintptr_t)hccs_base_addr) + HDLC_RETRY_CNT_ADDR);

    hccs_statistic->crc_err_cnt[0] = hccs_reg_read(((unsigned long)(uintptr_t)hccs_base_addr) + HDLC_CRC_ERR_CNT_ADDR);
    iounmap(hccs_base_addr);
    return 0;
}

STATIC int dms_get_hccs_link_error_info_by_dev_id(unsigned int dev_id, struct hccs_link_err_info_t *hccs_link_info)
{
    int ret;
    struct hccs_statistic_info info = {0};

    ret = dms_get_link_error_info_details(dev_id, &info);
    if (ret != 0) {
        dms_err("dms_get_link_error_info_details failed. (dev_id=%u; ret=%d)\n", dev_id, ret);
        return ret;
    }
    hccs_link_info->crc_err_cnt = info.crc_err_cnt[0];
    hccs_link_info->retry_cnt = info.retry_cnt[0];
    return 0;
}

STATIC int dms_get_hccs_link_error_info(struct dms_get_device_info_in *in, unsigned int *out_size)
{
    int ret;
    struct hccs_link_err_info_t hccs_link_info = {0};

    ret = copy_from_user(&hccs_link_info, (void *)(uintptr_t)in->buff, sizeof(struct hccs_link_err_info_t));
    if (ret != 0) {
        dms_err("dms_get_hccs_link_error_info Copy_from_user failed. (dev_id=%u; ret=%d)\n", in->dev_id, ret);
        return ret;
    }

    ret = dms_get_hccs_link_error_info_by_dev_id(in->dev_id, &hccs_link_info);
    if (ret != 0) {
        dms_err("dms_get_hccs_link_error_info_by_dev_id failed. (dev_id=%u; ret=%d)\n", in->dev_id, ret);
        return ret;
    }

    ret = copy_to_user((void *)(uintptr_t)in->buff, &hccs_link_info, sizeof(struct hccs_link_err_info_t));
    if (ret != 0) {
        dms_err("dms_get_hccs_link_error_info Copy_from_user failed. (dev_id=%u; ret=%d)\n", in->dev_id, ret);
        return ret;
    }

    *out_size = sizeof(struct hccs_link_err_info_t);
    return 0;
}

int dms_feature_get_hccs_link_error_info(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    int ret;
    struct dms_get_device_info_in *input = NULL;
    struct dms_get_device_info_out *output = NULL;
    unsigned int out_size = 0;

    if ((in == NULL) || (in_len != sizeof(struct dms_get_device_info_in))) {
        dms_err("Input argument is null, or in_len is wrong. (in_len=%u)\n", in_len);
        return -EINVAL;
    }

    input = (struct dms_get_device_info_in *)in;
    if ((input->buff == NULL) || (input->buff_size < sizeof(struct hccs_link_err_info_t))) {
        dms_err("Input buffer is null or buffer size is not valild. (buff_is_null=%d; buff_size=%u)\n",
                (input->buff == NULL), input->buff_size);
        return -EINVAL;
    }

    output = (struct dms_get_device_info_out *)out;
    if ((out == NULL) || (out_len != sizeof(struct dms_get_device_info_out))) {
        dms_err("Output argument is null or out_len is wrong. (buff_is_null=%d; out_len=%u)\n", (out == NULL), out_len);
        return -EINVAL;
    }

    ret = dms_get_hccs_link_error_info(input, &out_size);
    if (ret != 0) {
        dms_err("Dms get hccs bandwidth failed. (dev_id=%u; ret=%d)\n", input->dev_id, ret);
        return ret;
    }

    output->out_size = out_size;
    return 0;
}
#endif

#ifdef CFG_FEATURE_PCIE_LINK_ERROR_INFO
STATIC int dms_pcie_link_err_dump(u32 dev_id, struct soc_misc_pcie_link_err_info *info)
{
    int ret;
    devdrv_hardware_info_t hardware_info = {0};
    void __iomem *reg_virt_addr = NULL;
    u64 reg_phy_addr;

    ret = hal_kernel_get_hardware_info(dev_id, &hardware_info);
    if (ret != 0) {
        dms_err("Failed to get hal_kernel_get_hardware_info. (dev_id=%u)\n", dev_id);
        return ret;
    }

    reg_phy_addr = hardware_info.phy_addr_offset + RAS_PCIE_DFX_LCRC_ERR_NUM;
    reg_virt_addr = ioremap(reg_phy_addr, PCIE_RAS_REG_SIZE);
    if (reg_virt_addr == NULL) {
        dms_err("Failed to ioremap.(dev_id=%u)\n", dev_id);
        return -ENOMEM;
    }
    info->lcrc_err_cnt = readl(reg_virt_addr);
    iounmap(reg_virt_addr);

    reg_phy_addr = 0;
    reg_virt_addr = NULL;
    reg_phy_addr = hardware_info.phy_addr_offset + RAS_PCIE_DFX_RETRY_CNT;
    reg_virt_addr = ioremap(reg_phy_addr, PCIE_RAS_REG_SIZE);
    if (reg_virt_addr == NULL) {
        dms_err("Failed to ioremap.(dev_id=%u)\n", dev_id);
        return -ENOMEM;
    }
    info->retry_cnt = readl(reg_virt_addr);
    iounmap(reg_virt_addr);
    return 0;
}

STATIC int dms_get_pcie_link_error_info(struct dms_get_device_info_in *in, unsigned int *out_size)
{
    int ret;
    struct soc_misc_pcie_link_err_info pcie_link_info = {0};

    ret = copy_from_user(&pcie_link_info, (void *)(uintptr_t)in->buff, sizeof(struct soc_misc_pcie_link_err_info));
    if (ret != 0) {
        dms_err("Copy_from_user failed. (dev_id=%u; ret=%d)\n", in->dev_id, ret);
        return ret;
    }

    ret = dms_pcie_link_err_dump(in->dev_id, &pcie_link_info);
    if (ret != 0) {
        dms_err("dms_pcie_link_err_dump failed. (dev_id=%u; ret=%d)\n", in->dev_id, ret);
        return ret;
    }

    ret = copy_to_user((void *)(uintptr_t)in->buff, &pcie_link_info, sizeof(struct soc_misc_pcie_link_err_info));
    if (ret != 0) {
        dms_err("Copy_from_user failed. (dev_id=%u; ret=%d)\n", in->dev_id, ret);
        return ret;
    }

    *out_size = sizeof(struct soc_misc_pcie_link_err_info);
    return 0;
}

int dms_feature_get_pcie_link_error_info(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    int ret;
    struct dms_get_device_info_in *input = NULL;
    struct dms_get_device_info_out *output = {0};
    unsigned int out_size = 0;

    if ((in == NULL) || (in_len != sizeof(struct dms_get_device_info_in))) {
        dms_err("Input argument is null, or in_len is wrong. (in_len=%u)\n", in_len);
        return -EINVAL;
    }

    input = (struct dms_get_device_info_in *)in;
    if ((input->buff == NULL) || (input->buff_size < sizeof(struct soc_misc_pcie_link_err_info))) {
        dms_err("Input buffer is null or buffer size is not valild. (buff_is_null=%d; buff_size=%u)\n",
                (input->buff == NULL), input->buff_size);
        return -EINVAL;
    }

    output = (struct dms_get_device_info_out *)out;
    if ((out == NULL) || (out_len != sizeof(struct dms_get_device_info_out))) {
        dms_err("Output argument is null or out_len is wrong. (buff_is_null=%d; out_len=%u)\n", (out == NULL), out_len);
        return -EINVAL;
    }

    ret = dms_get_pcie_link_error_info(input, &out_size);
    if (ret != 0) {
        dms_err("Dms get hccs bandwidth failed. (dev_id=%u; ret=%d)\n", input->dev_id, ret);
        return ret;
    }

    output->out_size = out_size;
    return 0;
}
#endif
#ifdef CFG_FEATURE_DMS_PRODUCT_HOST
#if defined(CFG_SOC_PLATFORM_CLOUD_V2) || defined(CFG_SOC_PLATFORM_CLOUD_V4)
static int get_core_util_average(struct dms_core_util_info *core_info, unsigned int *core_average_util)
{
#ifndef CONFIG_LLT
    int i;
    int sum = 0;
    int num;

    if (core_info == NULL) {
        return -EINVAL;
    }

    num = core_info->core_num;
    for (i = 0; i < core_info->core_num; i++) {
        if ((unsigned int)core_info->core[i] <= MAX_UTIL) {
            sum += (unsigned int)core_info->core[i];
        } else {
            num--;
        }
    }

    if (num == 0) {
        dms_err("All core util values are invalid.");
        return -EBADRQC;
    }
    *core_average_util = sum / num;
#endif
    return 0;
}

static int process_core_util_info(struct udis_dev_info *info, struct dms_core_util_info *core_info, void *buf)
{
#ifndef CONFIG_LLT
    int ret;
    unsigned int core_average_util = 0;

    if (info->data_len == 0 || info->data_len > sizeof(struct dms_core_util_info)) {
        dms_err("copy core info fail, invalid data_len=%u", info->data_len);
        return -EINVAL;
    }
    ret = memcpy_s(core_info, sizeof(struct dms_core_util_info), info->data, info->data_len);
    if (ret != 0) {
        dms_err("copy core info fail");
        return -EINVAL;
    }

    if (core_info->core_num == 0) {
        if (rate_limit(LOG_LIMIT_MS)) {
            dms_info("core_num is 0.not core util data");
        }
        return -EBADRQC;
    }

    ret = get_core_util_average(core_info, &core_average_util);
    if (ret != 0) {
        return ret;
    }

    *(unsigned int *)buf = core_average_util;
#endif
    return 0;
}

int dms_get_all_util_info(unsigned int devid, struct dms_util_info *util)
{
    int ret;
    unsigned int val;

    if (util == NULL) {
        dms_err("Invalid parameter: util is NULL. (devid=%u)\n", devid);
        return -EINVAL;
    }

    ret = dms_get_util_info_from_udis(devid, "aic_util", &val);
    if (ret != 0) {
        if (rate_limit(LOG_LIMIT_MS)) { // 每60秒最多打印一次
            dms_err("Failed to get aic_util. (devid=%u; ret=%d)\n", devid, ret);
        }
        return ret;
    }
    util->aic_util = val;

    ret = dms_get_util_info_from_udis(devid, "aiv_util", &val);
    if (ret != 0) {
        if (rate_limit(LOG_LIMIT_MS)) {
            dms_err("Failed to get aiv_util. (devid=%u; ret=%d)\n", devid, ret);
        }
        return ret;
    }
    util->aiv_util = val;

    ret = dms_get_util_info_from_udis(devid, "aicore_util", &val);
    if (ret != 0) {
        if (rate_limit(LOG_LIMIT_MS)) {
            dms_err("Failed to get aicore_util. (devid=%u; ret=%d)\n", devid, ret);
        }
        return ret;
    }
    util->aicore_util = val;

    ret = dms_get_util_info_from_udis(devid, "stars_util", &val);
    if (ret != 0) {
        if (rate_limit(LOG_LIMIT_MS)) {
            dms_err("Failed to get stars_util. (devid=%u; ret=%d)\n", devid, ret);
        }
        return ret;
    }
    util->npu_util = val;

    return 0;
}

int dms_get_util_info_from_udis(unsigned int devid, const char *name, void *buf)
{
    int ret;
    struct udis_dev_info *p_info = NULL;
    struct dms_core_util_info *p_core_info = NULL;

    if (buf == NULL || name == NULL) {
        if (rate_limit(LOG_LIMIT_MS)) { // 每60秒最多打印一次
            dms_err("Invalid parameter. (devid=%u; buf_is_null=%d; name_is_null=%d)\n", devid, (buf == NULL),
                    (name == NULL));
        }
        return -EINVAL;
    }

    p_info = kzalloc(sizeof(struct udis_dev_info), GFP_KERNEL);
    p_core_info = kzalloc(sizeof(struct dms_core_util_info), GFP_KERNEL);
    if (p_info == NULL || p_core_info == NULL) {
        if (rate_limit(LOG_LIMIT_MS)) {
            dms_err("kzalloc failed.(dev_id=%u)\n", devid);
        }
        ret = -ENOMEM;
        goto EXIT;
    }
#ifndef CONFIG_LLT
    ret = strcpy_s(p_info->name, UDIS_MAX_NAME_LEN, name);
    if (ret != 0) {
        if (rate_limit(LOG_LIMIT_MS)) {
            dms_err("Failed to invoke strcpy_s. (devid=%u; name=%s; ret=%d)\n", devid, name, ret);
        }
        ret = -ENOMEM;
        goto EXIT;
    }

    // FIX-THIS: 待A6设备管理支持 udis 后，去掉该条件
#ifndef CFG_SOC_PLATFORM_CLOUD_V5
    ret = hal_kernel_get_udis_info(devid, UDIS_MODULE_TS, p_info);
    if (ret != 0 || p_info->data_len == 0) {
        if (rate_limit(LOG_LIMIT_MS)) {
            dms_err("Get UDIS_MODULE_TS p_info failed. (devid=%u; name=%s; ret=%d)\n", devid, p_info->name, ret);
        }
        goto EXIT;
    }
#endif

    if (strcmp(name, "aic_util") == 0 || strcmp(name, "aiv_util") == 0) {
        ret = process_core_util_info(p_info, p_core_info, buf);
    } else {
        *(unsigned int *)buf = (unsigned int)p_info->data[0];
    }
#endif
EXIT:
    kfree(p_info);
    kfree(p_core_info);
    return ret;
}

static int compute_averages(unsigned int dev_id, unsigned int sample_count, struct dms_util_info *result)
{
#ifndef CONFIG_LLT
    unsigned int i;
    unsigned int cnt;        // 计算多少组数据的标识
    unsigned int actual_cnt; // buffer中有多少数据
    unsigned long long sum_aic = 0, sum_aiv = 0, sum_aicore = 0, sum_npu = 0;

    int is_full = atomic_read(&g_util_info_full_flag); // buffer满没满
    if (is_full) {
        actual_cnt = UTIL_INFO_RECORD_NUM;
        i = (g_util_record_cnt[dev_id] == 0) ? (UTIL_INFO_RECORD_NUM - 1) : (g_util_record_cnt[dev_id] - 1);
    } else {
        if (g_util_record_cnt[dev_id] == 0) {
            dms_err("No record available. (dev_id=%u)\n", dev_id);
            return -EBADRQC;
        }
        actual_cnt = g_util_record_cnt[dev_id];
        i = actual_cnt - 1;
    }

    cnt = (sample_count > actual_cnt) ? actual_cnt : sample_count;

    for (; cnt > 0; cnt--) {
        sum_aic += g_util_info_fifo[dev_id][i].aic_util;
        sum_aiv += g_util_info_fifo[dev_id][i].aiv_util;
        sum_aicore += g_util_info_fifo[dev_id][i].aicore_util;
        sum_npu += g_util_info_fifo[dev_id][i].npu_util;
        i = (i == 0) ? (UTIL_INFO_RECORD_NUM - 1) : (i - 1);
    }

    cnt = (sample_count > actual_cnt) ? actual_cnt : sample_count;

    result->aic_util = (unsigned int)(sum_aic / cnt);
    result->aiv_util = (unsigned int)(sum_aiv / cnt);
    result->aicore_util = (unsigned int)(sum_aicore / cnt);
    result->npu_util = (unsigned int)(sum_npu / cnt);
#endif
    return 0;
}

int dms_get_util_average_by_devid(unsigned int dev_id, unsigned int seconds, struct dms_util_info *result)
{
    int ret = 0;
    unsigned int sample_count;
    unsigned int udev_id;
    unsigned int dev_index = MAX_DEVICE_NUM;
    int i;
    if (result == NULL || dev_id >= MAX_DEVICE_NUM || seconds < 1 || seconds > MAX_PERIOD) {
        dms_err("Invalid parameters. (dev_id=%u, seconds=%u)", dev_id, seconds);
        return -EINVAL;
    }
#ifndef CONFIG_LLT
    ret = uda_devid_to_udevid(dev_id, &udev_id);
    if (ret != 0) {
        dms_err("uda_devid_to_udevid failed. (dev_id=%u; ret=%d)", dev_id, ret);
        return -EINVAL;
    }
    for (i = 0; i < g_device_count; i++) {
        if (g_util_udevid[i] == udev_id) {
            dev_index = i;
            break;
        }
    }
    if (dev_index == MAX_DEVICE_NUM) {
        return -EINVAL;
    }

    if (util_check_is_heart_lose(g_util_udevid[dev_id])) {
        dms_err("util_check_is_heart_lose. (dev_id=%u)", dev_id);
        return -EINVAL;
    }
    mutex_lock(&g_util_info_mutex[dev_index]);
    sample_count = seconds * SAMPLE_COUNT_INDEX;

    ret = compute_averages(dev_index, sample_count, result);
    if (ret == 0) {
        result->dev_id = dev_id;
    }

    mutex_unlock(&g_util_info_mutex[dev_index]);
#endif
    return ret;
}

int dms_feature_get_util_average(void *feature, char *in, u32 in_len, char *out, u32 out_len)
{
    int ret = 0;
    struct dms_feature_util_in *util_in = NULL;
    struct dms_util_info *util_out = NULL;

    if ((in == NULL) || (in_len != sizeof(struct dms_feature_util_in))) {
        dms_err("Invalid input parameter.");
        return -EINVAL;
    }

    if ((out == NULL) || (out_len != sizeof(struct dms_util_info))) {
        dms_err("Invalid output parameter.");
        return -EINVAL;
    }

    util_in = (struct dms_feature_util_in *)in;
    util_out = (struct dms_util_info *)out;

    ret = dms_get_util_average_by_devid(util_in->dev_id, util_in->period, util_out);
    if (ret != 0) {
        dms_err("dms_get_util_average_by_devid failed. (dev_id=%u; ret=%d)", util_in->dev_id, ret);
        return ret;
    }

    return 0;
}
#endif
#endif
