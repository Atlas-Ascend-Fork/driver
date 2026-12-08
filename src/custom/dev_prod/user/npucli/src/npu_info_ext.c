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
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stddef.h>
#include <ctype.h>
#include "securec.h"
#include "dcmi_interface_api.h"
#include "dcmi_log.h"
#include "dcmi_common.h"
#include "npu_common.h"
#include "npu_error_code.h"
#include "dcmi_product_judge.h"
#include "dcmi_inner_info_get.h"
#include "npu_info.h"

#define DECIMAL_BASE 10

void npu_nic_topo_matrix_init(struct topo_info *topo_operate_info, unsigned int nic_num)
{
    int i = 0;
    if (nic_num > NIC_PORT_NUM) {
        gplog(LOG_ERR, "nic count exceeds the array limit. nic_num=%u, NIC_PORT_NUM=%d", nic_num, NIC_PORT_NUM);
        return;
    }

    for (i = 0; i < (int)nic_num; i++) {
        for (int col = 0; col < topo_operate_info->device_count; col++) {
            topo_operate_info->nic_topo_matrix[i][col] = TOPO_TYPE_BUTT;
        }
        (void)memset_s(topo_operate_info->nic_name_list[i], sizeof(topo_operate_info->nic_name_list[i]), 0,
                       sizeof(topo_operate_info->nic_name_list[i]));
        /* 默认矩阵行号与slot_id一致；POD场景下由npu_nic_topo_matrix按slot_id_list覆盖为真实slot_id */
        topo_operate_info->nic_slot_id_list[i] = i;
    }
}

int get_nic_list_for_topo(nic_info_t nic_list[], int *nic_count)
{
    int ret;

    if (is_topo_mainboard_id(g_mainboard_info.mainboard_id)) {
        ret = get_nic_list_from_infiniband(nic_list, nic_count);
    } else {
        ret = get_nic_list_from_sys(nic_list, nic_count);
    }
    if (ret != 0) {
        gplog(LOG_ERR, "Failed to get NIC list from sys");
    }
    return ret;
}

static int cmp_nic_by_name(const void *a, const void *b)
{
    const nic_info_t *na = (const nic_info_t *)a;
    const nic_info_t *nb = (const nic_info_t *)b;
    unsigned int va = 0;
    unsigned int vb = 0;
    int i = 0;

    /* 提取接口名中最后一段数字（即'_'后的编号）进行数值序比较 */
    for (i = 0; i < NIC_NAME_LEN && na->interface_name[i] != '\0'; i++) {
        if (isdigit((unsigned char)na->interface_name[i])) {
            va = va * DECIMAL_BASE + (unsigned int)(na->interface_name[i] - '0');
        } else {
            va = 0; /* 遇到非数字重置，只保留最后一段数字 */
        }
    }
    for (i = 0; i < NIC_NAME_LEN && nb->interface_name[i] != '\0'; i++) {
        if (isdigit((unsigned char)nb->interface_name[i])) {
            vb = vb * DECIMAL_BASE + (unsigned int)(nb->interface_name[i] - '0');
        } else {
            vb = 0;
        }
    }
    if (va != vb) {
        return (va < vb) ? -1 : 1;
    }
    return 0;
}

static int cmp_int_asc(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;
}

/*
 * 提取nic_list中合法的slot_id，升序排序并去重，
 * 结果按顺序存入一维数组slot_id_list，slot_id_count为去重后的数量。
 */
void sort_unique_slot_id(nic_info_t nic_list[], int nic_iface_cnt, int nic_num, int slot_id_list[], int *slot_id_count)
{
    int i = 0;
    int count = 0;
    int unique_count = 0;

    if (nic_list == NULL || slot_id_list == NULL || slot_id_count == NULL) {
        return;
    }

    for (i = 0; i < nic_iface_cnt; i++) {
        if (nic_list[i].slot_id < 0) {
            continue;
        }
        slot_id_list[count++] = nic_list[i].slot_id;
    }

    qsort(slot_id_list, (size_t)count, sizeof(int), cmp_int_asc);

    for (i = 0; i < count; i++) {
        if (i == 0 || slot_id_list[i] != slot_id_list[i - 1]) {
            slot_id_list[unique_count++] = slot_id_list[i];
        }
    }

    *slot_id_count = unique_count;
}

/* 将指定slot_id对应的接口名填入nic_name_list[row]的第一个空位 */
static void fill_nic_name_by_slot(struct topo_info *topo_operate_info, int row, nic_info_t nic_list[],
                                  int nic_iface_cnt, int target_slot_id)
{
    int k = 0, j = 0;
    for (k = 0; k < nic_iface_cnt; k++) {
        if (nic_list[k].slot_id != target_slot_id) {
            continue;
        }
        for (j = 0; j < NIC_MAX_INTERFACES; j++) {
            if (topo_operate_info->nic_name_list[row][j][0] == '\0') {
                (void)strncpy_s(topo_operate_info->nic_name_list[row][j], NIC_NAME_LEN, nic_list[k].interface_name,
                                NIC_NAME_LEN - 1);
                break;
            }
        }
    }
}

/* 按接口名字典序排序后，将slot_id_list[i]对应的接口名填入nic_name_list[i]，
 * 行号i与slot_id_list[i]一一对应 */
static void populate_nic_names(struct topo_info *topo_operate_info, nic_info_t nic_list[], int nic_iface_cnt,
                               const int slot_id_list[], int slot_id_count)
{
    int i = 0;

    /* 按接口名字典序排序，使每行内的接口名有序 */
    qsort(nic_list, nic_iface_cnt, sizeof(nic_info_t), cmp_nic_by_name);

    for (i = 0; i < slot_id_count; i++) {
        fill_nic_name_by_slot(topo_operate_info, i, nic_list, nic_iface_cnt, slot_id_list[i]);
    }
}

/* POD场景：对有接口名的NIC行全量标注UB（NIC与NPU全互联） */
static void mark_pod_all_ub(struct topo_info *topo_operate_info, unsigned int nic_num)
{
    int i = 0;
    int col = 0;

    for (i = 0; i < (int)nic_num; i++) {
        if (topo_operate_info->nic_name_list[i][0][0] == '\0') {
            continue;
        }
        for (col = 0; col < topo_operate_info->device_count; col++) {
            topo_operate_info->nic_topo_matrix[i][col] = TOPO_TYPE_UB;
        }
    }
}

/* POD场景：NIC与NPU全互联，直接全量标注UB，绕过槽位匹配 */
static void npu_nic_topo_matrix_pod(struct topo_info *topo_operate_info, nic_info_t nic_list[], int nic_iface_cnt,
                                    unsigned int nic_num)
{
    int i = 0;
    int slot_id_list[NIC_PORT_NUM] = {0};
    int slot_id_count = 0;
    sort_unique_slot_id(nic_list, nic_iface_cnt, nic_num, slot_id_list, &slot_id_count);

    /* 保存矩阵行号与真实slot_id的对应关系到nic_slot_id_list */
    for (i = 0; i < slot_id_count && i < NIC_PORT_NUM; i++) {
        topo_operate_info->nic_slot_id_list[i] = slot_id_list[i];
    }

    populate_nic_names(topo_operate_info, nic_list, nic_iface_cnt, slot_id_list, slot_id_count);
    mark_pod_all_ub(topo_operate_info, nic_num);
}

/* 非POD场景：按槽位匹配NIC与NPU拓扑关系 */
static void npu_nic_topo_matrix_non_pod(struct topo_info *topo_operate_info, nic_info_t nic_list[], int nic_iface_cnt,
                                        unsigned int nic_num)
{
    int i = 0;
    int matched_count = 0;
    int matched_npu_indices[NIC_NPU_RATIO];
    int slot_id_list[NIC_PORT_NUM] = {0};
    int slot_id_count = 0;

    /* 与POD场景保持一致：提取排序去重slot_id，保存行号↔slot_id映射，按映射填充接口名 */
    sort_unique_slot_id(nic_list, nic_iface_cnt, nic_num, slot_id_list, &slot_id_count);

    for (i = 0; i < slot_id_count && i < NIC_PORT_NUM; i++) {
        topo_operate_info->nic_slot_id_list[i] = slot_id_list[i];
    }

    populate_nic_names(topo_operate_info, nic_list, nic_iface_cnt, slot_id_list, slot_id_count);

    /* 区别于POD场景的全量标注UB, 非POD需逐行匹配NPU并设置拓扑 */
    for (i = 0; i < (int)nic_num; i++) {
        if (topo_operate_info->nic_name_list[i][0][0] == '\0') {
            continue;
        }
        matched_count = match_npu_to_nic(topo_operate_info, i, matched_npu_indices);
        if (matched_count == INVALID_MATCH_CNT) {
            gplog(LOG_ERR, "match_npu_to_nic failed for nic_idx=%d, matched_count=%d", i, matched_count);
            continue;
        }
        set_nic_npu_topo(topo_operate_info, i, matched_npu_indices, matched_count);
    }
}

void npu_nic_topo_matrix(struct topo_info *topo_operate_info)
{
    unsigned int nic_num = 0;
    int ret;
    nic_info_t nic_list[NIC_MAX_DEVICES];
    int nic_iface_cnt = 0;

    if (topo_operate_info == NULL) {
        return;
    }

    ret = dcmi_determine_nic_count(topo_operate_info->device_id_list[0], &nic_num);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "failed to determine nic count. ret is %d", ret);
        return;
    }

    npu_nic_topo_matrix_init(topo_operate_info, nic_num);

    ret = get_nic_list_for_topo(nic_list, &nic_iface_cnt);
    if (ret != 0) {
        return;
    }

    /* 主板ID高三位为 0（POD 场景），NIC 与 NPU 全互联，直接全量标注 UB，绕过槽位匹配 */
    if (dcmi_board_chip_type_is_ascend_950_pod()) {
        npu_nic_topo_matrix_pod(topo_operate_info, nic_list, nic_iface_cnt, nic_num);
    } else {
        npu_nic_topo_matrix_non_pod(topo_operate_info, nic_list, nic_iface_cnt, nic_num);
    }
}