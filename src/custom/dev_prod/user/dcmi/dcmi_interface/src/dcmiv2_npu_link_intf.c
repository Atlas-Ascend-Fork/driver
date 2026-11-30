/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <stdio.h>
#include <time.h>
#include <limits.h>
#include <errno.h>
#include <ctype.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <fcntl.h>
#include <sys/types.h>
#include <pthread.h>
#include <linux/pci.h>

#ifndef _WIN32
#include "ascend_hal.h"
#endif
#include "securec.h"
#include "dsmi_network_interface.h"
#include "dsmi_common_interface.h"
#include "dsmi_common_interface_custom.h"
#include "dcmi_interface_api.h"
#include "dcmi_init_basic.h"
#include "dcmi_fault_manage_intf.h"
#include "dcmi_log.h"
#include "dcmi_virtual_intf.h"
#include "dcmi_inner_cfg_manage.h"
#include "dcmi_os_adapter.h"
#include "dcmi_product_judge.h"
#include "dcmi_environment_judge.h"
#include "dcmi_inner_info_get.h"
#include "dcmi_attribute_set.h"
#include "dcmi_basic_info_intf.h"
#include "dcmi_network_intf.h"
#include "dcmi_npu_link_intf.h"

/* Mesh直连设备关系硬编码 */
/* 数组元素代表该端口连接的对端设备id */
const int MESH_TOPO_TABLE[MESH_DEV_NUM][MESH_PORT_NUM] = {{2, 1, 3}, {3, 2, 0}, {0, 3, 1}, {1, 2, 0}};

int dcmiv2_get_topo_info_by_device_id(int dev_id1, int dev_id2, int *topo_type)
{
    int ret;
    enum dcmi_unit_type device_type1 = INVALID_TYPE;
    enum dcmi_unit_type device_type2 = INVALID_TYPE;

    if (topo_type == NULL) {
        gplog(LOG_ERR, "topo_type is NULL");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (dcmi_get_attribute_set()->dcmi_version != DCMI_V2) {
        gplog(LOG_OP, "This device does not support get Topo.");
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    ret = dcmiv2_get_device_type(dev_id1, &device_type1);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmiv2_get_device_type for device1 failed. (ret=%d)", ret);
        return ret;
    }

    ret = dcmiv2_get_device_type(dev_id2, &device_type2);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmiv2_get_device_type for device2 failed. (ret=%d)", ret);
        return ret;
    }

    if (device_type1 == NPU_TYPE && device_type2 == NPU_TYPE) {
        return dcmiv2_query_topo_type(dev_id1, dev_id2, topo_type);
    } else {
        gplog(LOG_ERR, "device_type %d and %d is not support.", device_type1, device_type2);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }
}

int dcmiv2_get_affinity_cpu_info_by_dev_id(int dev_id, char *affinity_cpu, int *len)
{
    int ret, card_id, device_id;
    enum dcmi_unit_type device_type = INVALID_TYPE;

    if (affinity_cpu == NULL || len == NULL) {
        gplog(LOG_ERR, "Affinity_cpu or length is NULL.");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (dcmi_get_attribute_set()->dcmi_version != DCMI_V2) {
        gplog(LOG_OP, "This device does not support get Cpu affinity.");
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    ret = dcmiv2_get_device_type(dev_id, &device_type);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmiv2_get_device_type for device failed. (ret=%d)", ret);
        return ret;
    }

    ret = dcmiv2_inner_get_card_id_device_id_from_logicid(&card_id, &device_id, dev_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmiv2_inner_get_card_id_device_id_from_logicid failed. (ret=%d)", ret);
        return ret;
    }

    if (device_type == NPU_TYPE) {
        if (dcmi_mainboard_is_a900_a5_pcie(g_mainboard_info.mainboard_id)) {
            return dcmi_get_cpu_affinity_by_device_id(card_id, device_id, affinity_cpu, len);
        } else {
            return dcmi_get_ub_cpu_affinity_by_device_id(dev_id, affinity_cpu, len);
        }
    } else {
        gplog(LOG_ERR, "device_type %d is not support.", device_type);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }
}

int dcmiv2_get_serdes_quality_info(int dev_id, unsigned int macro_id,
                                   struct dcmi_serdes_quality_info *serdes_quality_info)
{
    int ret;
    enum dcmi_unit_type device_type = INVALID_TYPE;
    unsigned int out_size = sizeof(struct dcmi_serdes_quality_info);

    if (serdes_quality_info == NULL) {
        gplog(LOG_ERR, "serdes_quality_info is NULL.");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (dcmi_get_attribute_set()->dcmi_version != DCMI_V2) {
        gplog(LOG_OP, "This product does not support this api.");
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    ret = checkv2_serdes_environment_is_invalid(dev_id, macro_id);
    if (ret != DCMI_OK) {
        return ret;
    }

    ret = dcmiv2_get_device_type(dev_id, &device_type);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmiv2_get_device_type failed. (ret=%d)", ret);
        return ret;
    }

    if (device_type == NPU_TYPE) {
        serdes_quality_info->macro_id = macro_id;
        ret = dsmi_get_device_info(dev_id, DSMI_MAIN_CMD_SERDES, DSMI_SERDES_SUB_CMD_QUALITY_INFO,
                                   (void *)serdes_quality_info, &out_size);
        if ((ret != DSMI_OK) && (ret != DSMI_ERR_NOT_SUPPORT)) {
            gplog(LOG_ERR, "call dsmi_get_device_info failed. (ret=%d)", ret);
        }

        return dcmi_convert_error_code(ret);
    } else {
        gplog(LOG_ERR, "device_type %d is not support.", device_type);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }
}

STATIC bool dcmi_support_get_pcie_bandwidth()
{
    unsigned int mainboard_id = dcmi_get_maindboard_id_inner();
    if (!dcmi_board_chip_type_is_ascend_950_card() && (mainboard_id != DCMI_A_X_950_UBX_MAIN_BOARD_ID)) {
        return FALSE;
    }
    return TRUE;
}

int dcmiv2_get_pcie_link_bandwidth_info(int dev_id, struct dcmi_pcie_link_bandwidth_info *pcie_link_bandwidth_info)
{
    int ret;
    unsigned int env_flag = ENV_PHYSICAL;
    enum dcmi_unit_type device_type = INVALID_TYPE;
    unsigned int out_size = sizeof(struct dcmi_pcie_link_bandwidth_info);

    if (dcmiv2_check_chip_is_in_split_mode(dev_id) == DCMI_ERR_CODE_OPER_NOT_PERMITTED) {
        gplog(LOG_ERR, "Operation not permitted, this api cannot be called in split mode.");
        return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
    }

    if (pcie_link_bandwidth_info == NULL) {
        gplog(LOG_ERR, "pcie_link_bandwidth_info is NULL.");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (dcmi_check_run_in_docker()) {
        ret = dcmi_get_environment_flag(&env_flag);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_get_environment_flag failed. (ret=%d)", ret);
            return DCMI_ERR_CODE_INNER_ERR;
        }
        if (env_flag != ENV_PHYSICAL_PRIVILEGED_CONTAINER && env_flag != ENV_VIRTUAL_PRIVILEGED_CONTAINER) {
            gplog(LOG_ERR, "Operation not permitted, only privileged containers are supported. (Current env_flag=%u)",
                  env_flag);
            return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
        }
    }

    if (!dcmi_support_get_pcie_bandwidth()) {
        gplog(LOG_OP, "This device does not support get pcie link bandwidth info.");
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    ret = dcmiv2_get_device_type(dev_id, &device_type);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmiv2_get_device_type failed. (ret=%d)", ret);
        return ret;
    }

    if (device_type == NPU_TYPE) {
        ret = dsmi_get_device_info(dev_id, DSMI_MAIN_CMD_PCIE_BANDWIDTH, DSMI_PCIE_CMD_GET_BANDWIDTH,
                                   (void *)pcie_link_bandwidth_info, &out_size);
        if ((ret != DSMI_OK) && (ret != DSMI_ERR_NOT_SUPPORT)) {
            gplog(LOG_ERR, "call dsmi_get_device_info failed. (ret=%d)", ret);
        }
        return dcmi_convert_error_code(ret);
    } else {
        gplog(LOG_ERR, "device_type %d is not supported.", device_type);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }
}

int dcmiv2_get_ub_realtime_bandwidth_info(int dev_id, unsigned int profiling_time,
                                          struct dcmi_ub_port_info *ub_port_info,
                                          struct dcmi_ub_bandwidth_info *ub_bandwidth_info)
{
    int ret;
    enum dcmi_unit_type device_type = INVALID_TYPE;
    struct ub_bandwidth_t bandwidth = {0};
    if (ub_bandwidth_info == NULL || ub_port_info == NULL) {
        gplog(LOG_ERR, "ub_bandwidth_info[%d] or ub_port_info[%d] is NULL.", ub_bandwidth_info == NULL,
              ub_port_info == NULL);
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    // 仅支持A5
    if (dcmi_get_attribute_set()->dcmi_version != DCMI_V2) {
        gplog(LOG_OP, "This device does not support get ub link bandwidth info.");
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    // 判断入参是否满足
    ret = dcmiv2_ub_bandwidth_info_check(dev_id, profiling_time, ub_port_info);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmiv2_ub_bandwidth_info_check failed. ret: %d, dev_id: %d.", ret, dev_id);
        return ret;
    }

    ret = dcmiv2_get_device_type(dev_id, &device_type);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Dcmi_get_device_type failed. ret:%d, dev_id: %d.", ret, dev_id);
        return ret;
    }

    if (device_type == NPU_TYPE) {
        ret = dsmi_get_ub_bandwidth(dev_id, ub_port_info->udie_id, ub_port_info->port_id, profiling_time, &bandwidth);
        if (ret != DSMI_OK) {
            gplog(LOG_ERR, "Call dsmi_get_ub_bandwidth failed. err:%d, dev_id: %d.", ret);
            return dcmi_convert_error_code(ret);
        }
        ub_bandwidth_info->tx_bandwidth = bandwidth.tx_bandwidth;
        ub_bandwidth_info->rx_bandwidth = bandwidth.rx_bandwidth;
    } else {
        gplog(LOG_ERR, "Device_type %d is not support. dev_id: %d", device_type, dev_id);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }
    return DCMI_OK;
}

/* 线程参数结构体 */
typedef struct {
    int device_id;
    int index;
    struct dcmi_port_info_data *port_info;
    int ret;
} topo_thread_arg_t;

/* 线程执行函数 */
static void *dcmiv2_query_port_thread(void *arg)
{
    topo_thread_arg_t *thread_arg = (topo_thread_arg_t *)arg;
    thread_arg->ret = dsmi_get_dev_all_port_info(thread_arg->device_id,
                                                 (struct dsmi_port_info_data *)thread_arg->port_info);
    return NULL;
}

/* 多线程查询设备端口状态 */
static int dcmiv2_query_topo_device_port_status_thread(int device_count, int *device_id_list,
                                                       struct dcmi_port_info_data *dev_port_info)
{
    int i;
    int ret = DCMI_OK;
    pthread_t *threads = NULL;
    topo_thread_arg_t *thread_args = NULL;

    threads = (pthread_t *)malloc(sizeof(pthread_t) * device_count);
    if (threads == NULL) {
        gplog(LOG_ERR, "malloc threads failed.");
        return DCMI_ERR_CODE_MEM_OPERATE_FAIL;
    }

    thread_args = (topo_thread_arg_t *)malloc(sizeof(topo_thread_arg_t) * device_count);
    if (thread_args == NULL) {
        gplog(LOG_ERR, "malloc thread_args failed.");
        free(threads);
        return DCMI_ERR_CODE_MEM_OPERATE_FAIL;
    }

    for (i = 0; i < device_count; i++) {
        thread_args[i].device_id = device_id_list[i];
        thread_args[i].index = i;
        thread_args[i].port_info = &dev_port_info[i];
        thread_args[i].ret = DSMI_OK;

        ret = pthread_create(&threads[i], NULL, dcmiv2_query_port_thread, &thread_args[i]);
        if (ret != 0) {
            gplog(LOG_ERR, "pthread_create failed. (index=%d, ret=%d)", i, ret);
            thread_args[i].ret = DCMI_ERR_CODE_INNER_ERR;
            for (int j = 0; j < i; j++) {
                (void)pthread_join(threads[j], NULL);
            }
            free(threads);
            free(thread_args);
            return DCMI_ERR_CODE_INNER_ERR;
        }
    }

    for (i = 0; i < device_count; i++) {
        (void)pthread_join(threads[i], NULL);
        if (thread_args[i].ret != DSMI_OK) {
            gplog(LOG_ERR, "dev_id[%d] call dsmi_get_dev_all_port_info failed. (ret=%d)", device_id_list[i],
                  thread_args[i].ret);
            ret = dcmi_convert_error_code(thread_args[i].ret);
        }
    }

    free(threads);
    free(thread_args);
    return ret;
}

/* 获取所有topo设备端口连通状态 */
int dcmiv2_query_topo_device_port_status(int device_count, int *device_id_list,
                                         struct dcmi_port_info_data *dev_port_info)
{
    int i;

    if (device_count <= 0) {
        gplog(LOG_ERR, "input para device_count[%d] is invalid.", device_count);
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (device_id_list == NULL || dev_port_info == NULL) {
        gplog(LOG_ERR, "input para device_id_list or dev_port_info is NULL.");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    for (i = 0; i < device_count; i++) {
        if (device_id_list[i] < 0 || device_id_list[i] >= MAX_CARD_NUM) {
            gplog(LOG_ERR, "input para device_id_list[%d]: %d is invalid.", i, device_id_list[i]);
            return DCMI_ERR_CODE_INVALID_PARAMETER;
        }
    }

    return dcmiv2_query_topo_device_port_status_thread(device_count, device_id_list, dev_port_info);
}

/* 获取设备可连通的交换机的端口位图 */
/* 如果device 1的 udie1 的4、5、6、7号UB端口是up状态，则结果为0b11110000 */
/* 如果device 2的 udie1 的4、6号UB端口是up状态，则结果为0b01010000 */
STATIC unsigned int dcmiv2_query_sw_reach_num(const struct dcmi_port_info_data *port_info_data)
{
    unsigned int mask_bitmap = 0;
    const struct dcmi_port_info_ext *info = NULL;
    int sw_port_end = UB_SW_PORT_START + UB_SW_NUM;

    if (port_info_data == NULL || port_info_data->num == 0) {
        return mask_bitmap;
    }

    for (int i = 0; i < port_info_data->num; i++) {
        info = &port_info_data->data[i];

        if (info->udie_id != 1) {
            continue;
        }
        if (info->port_type != PORT_TYPE_UB || info->port_id < UB_SW_PORT_START || info->port_id >= sw_port_end) {
            continue;
        }
        if (info->link_status == LINK_STATUS_UP) {
            mask_bitmap |= 1U << info->port_id;
        }
    }

    return mask_bitmap;
}

/* 统计两个设备共同可达的交换机数量 */
/* 该函数可用的前提是每台设备的相同位次的端口连接的是同一台交换机 */
/* 比如设备1的4号端口和设备2的4号端口连接同一台交换机，设备1的5号端口和设备2的5号端口都连接另外一台相同的交换机， */
STATIC int dcmiv2_query_sw_reach_count(unsigned int common_bitmap)
{
    unsigned int temp_mask = common_bitmap;
    int count = 0;
    while (temp_mask) {
        temp_mask &= (temp_mask - 1U);
        count++;
    }
    return count;
}

/* 在Mesh表中查找 src 连接 dst 对应的端口号 */
STATIC int dcmiv2_find_mesh_port(int src, int dst)
{
    int ret = -1;
    int i;
    for (i = 0; i < MESH_PORT_NUM; i++) {
        if (MESH_TOPO_TABLE[src][i] == dst) {
            return i;
        }
    }
    return ret;
}

/* 检查指定设备的指定UB端口是否处于 UP 状态 */
STATIC bool dcmiv2_check_port_is_up(const struct dcmi_port_info_data *port_info, int target_port)
{
    int i;
    const struct dcmi_port_info_ext *info = NULL;

    if (port_info == NULL || port_info->num == 0) {
        return false;
    }

    for (i = 0; i < port_info->num; i++) {
        info = &port_info->data[i];
        if (info->udie_id == 1 && info->port_type == PORT_TYPE_UB && info->port_id == target_port &&
            info->link_status == LINK_STATUS_UP) {
            return true;
        }
    }
    return false;
}

/* Mesh连通性检测 */
STATIC bool dcmiv2_check_mesh_link(int index_i, int index_j, const struct dcmi_port_info_data *port_info_i,
                                   const struct dcmi_port_info_data *port_info_j)
{
    int target_port_i = -1;
    int target_port_j = -1;
    bool port_i_up = false;
    bool port_j_up = false;

    if (port_info_i == NULL || port_info_j == NULL) {
        gplog(LOG_ERR, "input para port_info_data is NULL.");
        return false;
    }

    target_port_i = dcmiv2_find_mesh_port(index_i, index_j);
    target_port_j = dcmiv2_find_mesh_port(index_j, index_i);
    if (target_port_i < 0 || target_port_j < 0) {
        return false;
    }

    port_i_up = dcmiv2_check_port_is_up(port_info_i, target_port_i);
    port_j_up = dcmiv2_check_port_is_up(port_info_j, target_port_j);

    return port_i_up && port_j_up;
}

void dcmiv2_calculate_dev_ub_topo_matrix(int device_count, struct dcmi_port_info_data *dev_port_info,
                                         unsigned int *device_phy_id_list,
                                         struct ub_port_link_info (*ub_topo_matrix)[UB_DEV_MAX_COUNT])
{
    int i, j;
    int block_i, block_j, index_i, index_j;
    unsigned int sw_mask[UB_DEV_MAX_COUNT] = {0};
    unsigned int common_sw;
    struct ub_port_link_info initial_info = {false, false, 0};

    if (device_count <= 0 || device_count > UB_DEV_MAX_COUNT) {
        gplog(LOG_ERR, "input para device_count[%d] is invalid.", device_count);
        return;
    }

    if (dev_port_info == NULL || device_phy_id_list == NULL || ub_topo_matrix == NULL) {
        gplog(LOG_ERR, "input para dev_port_info or device_phy_id_list or ub_topo_matrix is invalid.");
        return;
    }

    /* 初始化ub topo矩阵 */
    for (i = 0; i < device_count; i++) {
        for (j = 0; j < device_count; j++) {
            ub_topo_matrix[i][j] = initial_info;
        }
    }

    /* 计算每个设备连通的交换机掩码 */
    for (i = 0; i < device_count; i++) {
        sw_mask[i] = dcmiv2_query_sw_reach_num(&dev_port_info[i]);
    }

    /* 遍历topo设备对, 填充topo矩阵 */
    for (i = 0; i < device_count; i++) {
        block_i = device_phy_id_list[i] / MESH_DEV_NUM;
        index_i = device_phy_id_list[i] % MESH_DEV_NUM;
        for (j = i; j < device_count; j++) {
            struct ub_port_link_info link_info = {false, false, 0};
            block_j = device_phy_id_list[j] / MESH_DEV_NUM;
            index_j = device_phy_id_list[j] % MESH_DEV_NUM;

            /* Self */
            if (i == j) {
                link_info.is_self = true;
                ub_topo_matrix[i][j] = link_info;
                continue;
            }

            /* Mesh连通性检测 */
            if (block_i == block_j) {
                link_info.has_mesh = dcmiv2_check_mesh_link(index_i, index_j, &dev_port_info[i], &dev_port_info[j]);
            }

            /* 交换机连通性检测 */
            common_sw = sw_mask[i] & sw_mask[j];
            if (common_sw != 0) {
                link_info.sw_count = dcmiv2_query_sw_reach_count(common_sw);
            }

            ub_topo_matrix[i][j] = link_info;
            ub_topo_matrix[j][i] = link_info;
        }
    }
}
