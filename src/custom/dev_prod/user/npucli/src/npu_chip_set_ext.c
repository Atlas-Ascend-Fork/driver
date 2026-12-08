/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include "securec.h"
#include "dcmi_interface_api.h"
#include "npu_error_code.h"
#include "npu_common.h"
#include "dcmi_log.h"
#include "dcmi_inner_cfg_manage.h"
#include "npu_set_print.h"
#include "npu_file_operate.h"
#include "dcmi_virtual_intf.h"
#include "dcmi_product_judge.h"
#include "dcmi_hot_reset_intf.h"
#include "dcmi_inner_cfg_persist.h"
#include "dcmi_inner_info_get.h"
#include "dcmi_mcu_intf.h"
#include "dcmi_environment_judge.h"
#include "dcmi_permission_judge.h"
#include "npu_feature_map.h"
#include "npu_chip_set.h"

static void print_cert_set_status(struct npu_smi_operate_info *operate_info, int ret)
{
    if (ret == NPU_ERR_CODE_NOT_SUPPORT) {
        printf("This device does not support setting %s.\n", operate_info->stype);
        return;
    } else if (ret == NPU_ERR_CODE_PARTITION_NOT_RIGHT) {
        printf("The certificate does not match the CSR file of %s.\n", operate_info->stype);
        return;
    } else if (ret != NPU_OK) {
        printf("\t%-30s : %s\n", "Status", "Fail");
        printf("\t%-30s : Failed to set %s.\n", "Message", operate_info->stype);
        return;
    }

    gplog(LOG_OP, "Set %s for card %d chip %d successfully.", operate_info->stype, operate_info->id,
          operate_info->chip_id);
    printf("\t%-30s : %s\n", "Status", "OK");
    printf("\t%-30s : The %s of the chip is set successfully.\n", "Message", operate_info->stype);
    return;
}

static int set_tls_cert_period_inner_work(struct npu_smi_operate_info *operate_info)
{
    int ret, period = -1;
    unsigned char cert_period;
    const char *buf = operate_info->sdata;

    ret = str2int(&period, buf);
    if ((ret != NPU_OK) || (period < CERT_PERIOD_MIN) || (period > CERT_PERIOD_MAX)) {
        printf("Error parameter of -s.\n");
        gplog(LOG_ERR, "Input para of -s is invalid, period is %d, ret of str_to_int is %d, err is %d.", period, ret,
              NPU_ERR_CODE_INVALID_PARAMETER);
        gplog(LOG_OP, "Failed to set tls cert period.");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }
    cert_period = (unsigned char)period;
#ifndef NPU_SMI_V2
    ret = dcmi_set_user_config(operate_info->id, operate_info->chip_id, CERT_CONFIG_EXPIRED, 1, &cert_period);
#else
    ret = dcmiv2_set_device_user_config(operate_info->id, CERT_CONFIG_EXPIRED, 1, (char *)&cert_period);
#endif
    if (ret != DCMI_OK) {
        print_cert_set_status(operate_info, ret);
        gplog(LOG_OP, "Failed to set tls cert period, err is %d.", ret);
        return dcmi_to_npu_error_code(ret);
    }

    print_cert_set_status(operate_info, ret);
    return NPU_OK;
}

int set_tls_cert_period(struct npu_smi_operate_info *operate_info)
{
#ifndef _WIN32
    int ret;
    const struct npu_feature_map_t *feature_map = npu_get_feature_map();
#ifndef NPU_SMI_V2
    if ((feature_map != NULL && !feature_map->support_cert) ||
        (npu_check_npu_chip_id(operate_info->id, operate_info->chip_id) != NPU_OK)) {
        print_cert_set_status(operate_info, NPU_ERR_CODE_NOT_SUPPORT);
        return NPU_ERR_CODE_NOT_SUPPORT;
    }
#else
    operate_info->chip_id = 0;
    if ((feature_map != NULL && !feature_map->support_cert) ||
        (npu_check_npu_chip_id(operate_info->id, operate_info->chip_id) != NPU_OK)) {
        print_cert_set_status(operate_info, NPU_ERR_CODE_NOT_SUPPORT);
        return NPU_ERR_CODE_NOT_SUPPORT;
    }
#endif

    if ((dcmi_board_type_is_310p_duo_chips() || dcmi_board_chip_type_is_ascend_910_93()) &&
        (operate_info->chip_id != 0)) {
        gplog(LOG_OP, "The Atlas 300I Duo card and 910_93 is only supported on chip 0.");
        print_cert_set_status(operate_info, NPU_ERR_CODE_NOT_SUPPORT);
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    ret = set_tls_cert_period_inner_work(operate_info);
    return ret;

#else
    gplog(LOG_OP, "unsupport set %s.", operate_info->stype);
    return NPU_ERR_CODE_NOT_SUPPORT;
#endif
}

int reset_operation_with_v2(struct npu_smi_operate_info *operate_info)
{
    int ret;
    if (operate_info == NULL) {
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    // 预复位
#ifndef NPU_SMI_V2
    ret = dcmi_pre_reset_soc(operate_info->id, operate_info->chip_id);
#else
    ret = dcmiv2_pre_reset_device(operate_info->id);
#endif
    if (ret != DCMI_OK) {
        printf("Failed to start prereset chip %d.\n", operate_info->chip_id);
        printf("Please reboot OS to reset card.\n");
        return ret;
    }

    // 复位
#ifndef NPU_SMI_V2
    ret = dcmi_reset_device(operate_info->id, operate_info->chip_id);
#else
    ret = dcmiv2_reset_device(operate_info->id, OUTBAND_CHANNEL);
#endif
    if (ret != DCMI_OK) {
        printf("Failed to reset chip %d in card %d.\n", operate_info->chip_id, operate_info->id);
        printf("Please reboot OS to reset card.\n");
        return ret;
    }

    sleep(3); // 延时3s

    // 重新扫描
#ifndef NPU_SMI_V2
    ret = dcmi_rescan_soc(operate_info->id, operate_info->chip_id);
#else
    ret = dcmiv2_rescan_device(operate_info->id);
#endif
    if (ret != DCMI_OK) {
        printf("Failed to rescan chip %d.\n", operate_info->chip_id);
        printf("Please reboot OS to reset card.\n");
        return ret;
    }

    // 获取NPU芯片热复位状态
    ret = get_chip_boot_status(operate_info->id, operate_info->chip_id);
    if (ret != NPU_OK) {
        gplog(LOG_ERR, "get_chip_boot_status failed. errcode: %d", ret);
    }

    return ret;
}

int npu_set_saturation_mode(struct npu_smi_operate_info *operate_info, int card_id, int device_id,
                            unsigned int msg_type)
{
    int ret;

    if (dcmi_check_vnpu_in_docker_or_virtual(card_id) == TRUE) {
        // 算力切分场景下，不支持该命令
        printf("This command cannot be executed on a vnpu.\n");
        gplog(LOG_OP, "In the vNPU scenario, this device does not support dcmi_set_saturation_mode.");
        return NPU_ERR_CODE_OPER_NOT_PERMITTED;
    }

    // 拦截普通容器
    if (dcmi_check_run_in_docker() && !dcmi_check_run_in_privileged_docker()) {
        printf("This command cannot be executed on a common container.\n");
        return NPU_ERR_CODE_OPER_NOT_PERMITTED;
    }

    // 仅支持物理机root + 虚机的root + 特权容器root
    if (!(dcmi_is_in_phy_machine_root() || dcmi_is_in_vm_root() || dcmi_is_in_privileged_docker_root())) {
        gplog(LOG_ERR, "Operation not permitted, only root user on physical, vm, privileged docker can call this api.");
        return NPU_ERR_CODE_OPER_NOT_PERMITTED;
    }

    const struct npu_feature_map_t *feature_map = npu_get_feature_map();
    if (feature_map != NULL && !feature_map->support_saturation_mode) {
        gplog(LOG_ERR, "This device does not support set saturation mode.");
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    ret = dcmi_set_saturation_mode(card_id, device_id, operate_info->enable_value, msg_type);
    if (ret == DCMI_ERR_CODE_NOT_SUPPORT) {
        printf("This device does not support setting %s.\n", operate_info->stype);
    }
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Failed to set saturation mode. (card_id=%d, device_id=%d, mode=%d, ret=%d).", card_id,
              device_id, operate_info->enable_value, ret);
        return dcmi_to_npu_error_code(ret);
    }

    return NPU_OK;
}

STATIC int set_saturation_mode(struct npu_smi_operate_info *operate_info, unsigned int msg_type)
{
    int ret;
    int card_count = 0;
    int card_id;
    int card_id_list[MAX_CARD_NUM] = {0};
    int device_id;
    int device_num = 0;
    int mcu_id = 0;
    int cpu_id = 0;

    if (operate_info->enable_value == NPU_INVALID_VALUE) {
        printf("Must input parameter of -d.\n");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    if (msg_type != DCMI_TYPE_ATOMIC_BF16_OVERFLOW_MODE_SET && msg_type != DCMI_TYPE_ATOMIC_INT_OVERFLOW_MODE_SET) {
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    ret = dcmi_get_card_list(&card_count, card_id_list, MAX_CARD_NUM);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_card_list failed. (ret=%d).", ret);
        return dcmi_to_npu_error_code(ret);
    }

    for (card_id = 0; card_id < card_count; card_id++) {
        ret = dcmi_get_device_id_in_card(card_id_list[card_id], &device_num, &mcu_id, &cpu_id);
        if (ret != NPU_OK) {
            gplog(LOG_ERR, "dcmi_get_device_id_in_card failed. (card_id=%d, ret=%d)", card_id_list[card_id], ret);
            return dcmi_to_npu_error_code(ret);
        }
        for (device_id = 0; device_id < device_num; device_id++) {
            ret = npu_set_saturation_mode(operate_info, card_id_list[card_id], device_id, msg_type);
            if (ret != NPU_OK) {
                gplog(LOG_ERR, "npu_set_saturation_mode failed. (card_id=%d, device_id=%d, ret=%d).",
                      card_id_list[card_id], device_id, ret);
                return ret;
            }
        }
    }

    printf("\t%-30s : %s\n", "Status", "OK");
    printf("\t%-30s : The %s is set successfully.\n", "Message", operate_info->stype);
    gplog(LOG_OP, "Set saturation mode success. mode=%d.", operate_info->enable_value);

    return NPU_OK;
}

int set_bf16_saturation_mode(struct npu_smi_operate_info *operate_info)
{
    return set_saturation_mode(operate_info, DCMI_TYPE_ATOMIC_BF16_OVERFLOW_MODE_SET);
}

int set_int_saturation_mode(struct npu_smi_operate_info *operate_info)
{
    return set_saturation_mode(operate_info, DCMI_TYPE_ATOMIC_INT_OVERFLOW_MODE_SET);
}

int set_chip_ssh_enable(struct npu_smi_operate_info *operate_info)
{
    int ret;
    enum dcmi_unit_type device_type = INVALID_TYPE;

    ret = dcmi_get_device_type(operate_info->id, operate_info->chip_id, &device_type);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_type failed. ret is %d", ret);
        print_ssh_result(ret, CHIP_SET, operate_info);
        return dcmi_to_npu_error_code(ret);
    }

    // 310p双芯片卡为SMP模式，不支持设置单个芯片的ssh使能状态
    bool check_result = (dcmi_board_type_is_310p_duo_chips() || (device_type != NPU_TYPE));
    if (check_result) {
        printf("This device does not support setting %s.\n", operate_info->stype);
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    if (operate_info->enable_value == NPU_INVALID_VALUE) {
        printf("Must input parameter of -d.\n");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    char enable_value = (char)operate_info->enable_value;
    if (enable_value == 1) {
        printf("[WARNING]: Enabling SSH will raise the safety risks.\n");
    }
    ret = dcmi_set_device_user_config(operate_info->id, operate_info->chip_id, "ssh_status", 1, &enable_value);
    print_ssh_result(ret, CHIP_SET, operate_info);
    if (ret != DCMI_OK) {
        gplog(LOG_OP, "Set the SSH function for chip%d of card%d failed. enable_flag=%d.", operate_info->chip_id,
              operate_info->id, operate_info->enable_value);
        return dcmi_to_npu_error_code(ret);
    }

    gplog(LOG_OP, "Set the SSH function for chip%d of card%d success. enable_flag=%d.", operate_info->chip_id,
          operate_info->id, operate_info->enable_value);
    return NPU_OK;
}

int master_id_is_invalid(int data)
{
    if (data <= 0 || data >= QOS_MASTER_ID_MAX || data == QOS_MASTER_ID_INVALID || data == QOS_MASTER_ID_AIC_DATA ||
        data == QOS_MASTER_ID_AIV_DATA) {
        return 1;
    }

    if (!dcmi_board_chip_type_is_ascend_950()) {
        return 0;
    } else {
        switch (data) {
            case QOS_MASTER_ID_VDEC:
            case QOS_MASTER_ID_ROCE:
            case QOS_MASTER_ID_NIC:
            case QOS_MASTER_ID_PCIE:
                return 1;
            default:
                return 0;
        }
    }
}

static int parse_validate_int_range(const char *str, int *out, int min, int max, const char *name)
{
    int ret = str2int(out, str);
    if (ret != NPU_OK || *out < min || *out > max) {
        printf("Error parameter of %s.\n", name);
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }
    return NPU_OK;
}

static int parse_validate_uint_range(const char *str, unsigned int *out, unsigned int max, const char *name)
{
    int tmp = 0;
    int ret = str2int(&tmp, str);
    if (ret != NPU_OK || tmp < 0 || (unsigned int)tmp > max) {
        printf("Error parameter of %s.\n", name);
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }
    *out = (unsigned int)tmp;
    return NPU_OK;
}
static int parse_validate_str_range(const char *str, char *out, size_t out_size)
{
    int ret = NPU_OK, len;
    size_t i;
    if (str == NULL) {
        printf("Error parameter of name.\n");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }
    len = strlen(str);
    if (len == 0 || len >= out_size) {
        printf("Error parameter of name.\n");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }
    for (i = 0; i < len; i++) {
        if (!isalnum((unsigned char)str[i]) && str[i] != '_' && str[i] != '-') {
            printf("Error parameter of name. Only letters, digits, hyphens and underscores are allowed.\n");
            return NPU_ERR_CODE_INVALID_PARAMETER;
        }
    }
    ret = strncpy_s(out, out_size, str, out_size - 1);
    if (ret != EOK) {
        gplog(LOG_ERR, "call strncpy_s failed, ret = %d", ret);
        ret = NPU_ERR_CODE_SECURE_FUN_FAIL;
    }
    return ret;
}

static int qos_mata_para_parse(struct npu_smi_operate_info *operate_info, struct dcmi_qos_mata_config *mata_cfg)
{
    int ret = 0, argc = 0;
    char *str = operate_info->sdata;

    while ((argc < QOS_MATA_CONFIG_PARA_NUM_MAX) && (*str != '\0')) {
        switch (argc) {
            case QOS_MATA_CONFIG_MPAMID:
                ret = parse_validate_int_range(str, &mata_cfg->mpamid, 0, QOS_MATA_MPAMID_MAX, "mpamid");
                break;
            case QOS_MATA_CONFIG_BW_HIGH:
                ret = parse_validate_uint_range(str, &mata_cfg->bw_high, QOS_MATA_BW_HIGH_MAX, "bw_high");
                break;
            case QOS_MATA_CONFIG_BW_LOW:
                ret = parse_validate_uint_range(str, &mata_cfg->bw_low, mata_cfg->bw_high, "bw_low");
                break;
            case QOS_MATA_CONFIG_HARDLIMIT:
                ret = parse_validate_int_range(str, &mata_cfg->hardlimit, 0, 1, "hardlimit");
                break;
            case QOS_MATA_CONFIG_NAME:
                ret = parse_validate_str_range(str, mata_cfg->name, DCMI_QOS_MATA_NAME_LEN);
                break;
            default:
                break;
        }
        if (ret != NPU_OK) {
            return NPU_ERR_CODE_INVALID_PARAMETER;
        }
        str += strlen(str) + 1;
        argc++;
    }
    if (mata_cfg->hardlimit == 1 && mata_cfg->bw_high == 0) {
        printf("Error parameter of bw_high.\n");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }
    return NPU_OK;
}

int set_qos_mata(struct npu_smi_operate_info *operate_info)
{
    int ret = DCMI_OK;
    struct dcmi_qos_mata_config mata_cfg = {0};

    if (operate_info == NULL) {
        gplog(LOG_ERR, "operate_info is NULL.");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    if ((!dcmi_is_in_phy_privileged_docker_root()) && (!dcmi_is_in_phy_machine_root())) {
        printf("This command can be executed only by the root user on physical machine or "
               "on physical privilege container.\n");
        gplog(LOG_OP, "This command can be executed only by the root user on physical machine or "
                      "on physical privilege container.");
        return NPU_ERR_CODE_OPER_NOT_PERMITTED;
    }

    // 参数解析
    ret = qos_mata_para_parse(operate_info, &mata_cfg);
    if (ret != NPU_OK) {
        return ret;
    }

    if (!(dcmi_board_chip_type_is_ascend_910_93() || dcmi_board_chip_type_is_ascend_950())) {
        printf("This device does not support setting %s.\n", operate_info->stype);
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    ret = show_qos_mata_config_risk();
    if (ret != NPU_OK) {
        return ret;
    }

#ifndef NPU_SMI_V2
    ret = dcmi_set_device_info(operate_info->id, operate_info->chip_id, DCMI_MAIN_CMD_QOS, DCMI_QOS_SUB_MATA_CONFIG,
                               &mata_cfg, sizeof(mata_cfg));
#else
    ret = dcmiv2_set_device_info(operate_info->id, DCMI_MAIN_CMD_QOS, DCMI_QOS_SUB_MATA_CONFIG, &mata_cfg,
                                 sizeof(mata_cfg));
#endif
    print_result(ret, operate_info, CHIP_SET, FALSE);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "qos-mata-config for chip%d of card%d failed.", operate_info->chip_id, operate_info->id);
        return dcmi_to_npu_error_code(ret);
    }

    gplog(LOG_OP,
          "Set qos-mata-config for chip%d of card%d success. (mpamid=%d, bw_high=%u, bw_low=%u, hardlimit=%d,"
          "name=%s)",
          operate_info->chip_id, operate_info->id, mata_cfg.mpamid, mata_cfg.bw_high, mata_cfg.bw_low,
          mata_cfg.hardlimit, mata_cfg.name);
    return NPU_OK;
}

int set_swplugin_policy(struct npu_smi_operate_info *operate_info)
{
    int ret = DCMI_OK;

    if (operate_info == NULL) {
        gplog(LOG_ERR, "operate_info is NULL.");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    if ((!dcmi_is_in_phy_privileged_docker_root()) && (!dcmi_is_in_phy_machine_root())) {
        printf("This command can be executed only by the root user on physical machine or "
               "on physical privilege container.\n");
        gplog(LOG_OP, "This command can be executed only by the root user on physical machine or "
                      "on physical privilege container.");
        return NPU_ERR_CODE_OPER_NOT_PERMITTED;
    }

    // 参数解析
    if (operate_info->enable_value < MIN_SWPLUGIN_POLICY || operate_info->enable_value > MAX_SWPLUGIN_POLICY) {
        printf("Error parameter of swplugin_policy.\n");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    if (!(dcmi_board_chip_type_is_ascend_910b() || dcmi_board_chip_type_is_ascend_910_93() ||
          dcmi_board_chip_type_is_ascend_950_card())) {
        printf("This device does not support setting %s.\n", operate_info->stype);
        return NPU_ERR_CODE_NOT_SUPPORT;
    }
#ifndef NPU_SMI_V2
    ret = dcmi_set_device_info(operate_info->id, operate_info->chip_id, DCMI_MAIN_CMD_UPGRADE,
                               DCMI_UPGRADE_SUB_TYPE_SWPLUGIN_POLICY, &operate_info->enable_value, sizeof(int));
#else
    ret = dcmiv2_set_device_info(operate_info->id, DCMI_MAIN_CMD_UPGRADE, DCMI_UPGRADE_SUB_TYPE_SWPLUGIN_POLICY,
                                 &operate_info->enable_value, sizeof(int));
#endif
    print_result(ret, operate_info, CHIP_SET, FALSE);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "swplugin-policy for chip%d of card%d failed.", operate_info->chip_id, operate_info->id);
        return dcmi_to_npu_error_code(ret);
    }

    gplog(LOG_OP, "Set swplugin-policy for chip%d of card%d success. (swplugin_policy=%d)", operate_info->chip_id,
          operate_info->id, operate_info->enable_value);
    return NPU_OK;
}