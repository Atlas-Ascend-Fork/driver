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
#include <string.h>
#include <signal.h>
#include <unistd.h>

#include "securec.h"
#include "dsmi_common_interface.h"
#include "dsmi_common_interface_custom.h"
#include "dcmi_interface_api.h"
#include "dcmi_init_basic.h"
#include "dcmi_fault_manage_intf.h"
#include "dcmi_log.h"
#include "dcmi_permission_judge.h"
#include "dcmi_virtual_intf.h"
#include "dcmi_ipmi.h"
#include "dcmi_os_adapter.h"
#include "dcmi_product_judge.h"
#include "dcmi_npu_link_intf.h"
#include "dcmi_inner_cfg_manage.h"
#include "dcmi_inner_info_get.h"
#include "dcmi_environment_judge.h"
#include "dcmi_basic_info_intf.h"
#include "dcmi_support_feature_map.h"
#include "dcmi_attribute_set.h"
#include "dcmi_symbol_control.h"
#include "dcmi_hot_reset_intf.h"

int g_brother_card_id[MAX_RESET_CARD_NUM] = {-1, -1, -1, -1, -1, -1, -1, -1};
#if defined DCMI_VERSION_1
int dcmi_pre_reset_soc(int card_id, int device_id)
{
    return dcmi_set_device_pre_reset(card_id, device_id);
}

int dcmi_rescan_soc(int card_id, int device_id)
{
    return dcmi_set_device_rescan(card_id, device_id);
}

int dcmi_reset_device(int card_id, int device_id)
{
    return dcmi_set_device_reset(card_id, device_id, OUTBAND_CHANNEL);
}

int dcmi_call_dsmi_hot_reset(int device_logic_id)
{
    int ret;

#ifndef _WIN32
    ret = dsmi_hot_reset_atomic(device_logic_id, DSMI_SUBCMD_HOTRESET_ASSEMBLE);
    if (ret != DSMI_OK) {
        gplog(LOG_ERR, "call dsmi_hot_reset_atomic failed. err is %d.", ret);
    }
#else
    ret = dsmi_hot_reset_soc(device_logic_id);
    if (ret != DSMI_OK) {
        gplog(LOG_ERR, "call dsmi_hot_reset_soc failed. err is %d.", ret);
    }
#endif

    return dcmi_convert_error_code(ret);
}

int dcmi_reset_device_inband_param_check(int card_id, int device_id, enum dcmi_unit_type *device_type)
{
    int err;

    if (!dcmi_is_in_phy_machine_root()) {
        gplog(LOG_OP, "Operation not permitted, only root user on physical machine can call this api.");
        return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
    }

    if (dcmi_get_attribute_set()->dcmi_version != DCMI_V2) {
        err = dcmi_get_device_type(card_id, device_id, device_type);
        if (err != DCMI_OK) {
            gplog(LOG_ERR, "dcmi_get_device_type failed. err is %d.", err);
            return err;
        }
    }

    if (dcmi_board_chip_type_is_ascend_910() || dcmi_board_chip_type_is_ascend_910b() ||
        dcmi_board_chip_type_is_ascend_910_93()) {
        gplog(LOG_OP, "The device does not support this api");
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    if (dcmi_board_type_is_model()) {
        gplog(LOG_OP, "The device does not support in-band reset.card_id %d device_id %d", card_id, device_id);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    // 310p双芯片卡为smp模式，仅支持对device id 0进行预复位
    if ((dcmi_board_type_is_310p_duo_chips() == TRUE) && (device_id != 0)) {
        gplog(LOG_OP, "The device does not support in-band reset. device_id %d", device_id);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    return DCMI_OK;
}

int dcmi_reset_device_inband(int card_id, int device_id)
{
    int err;
    int device_logic_id = 0;
    enum dcmi_unit_type device_type = NPU_TYPE;

    err = dcmi_reset_device_inband_param_check(card_id, device_id, &device_type);
    if (err != DCMI_OK) {
        return err;
    }

    if (dcmi_get_attribute_set()->dcmi_version == DCMI_V2) {
        gplog(LOG_OP, "This product does not support this api.");
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    if (device_type == NPU_TYPE) {
        err = dcmi_get_device_logic_id(&device_logic_id, card_id, device_id);
        if (err != DCMI_OK) {
            gplog(LOG_ERR, "dcmi_get_device_logic_id failed. err is %d.", err);
            return err;
        }
        dcmi_npu_msn_env_clean(card_id);
        err = dcmi_call_dsmi_hot_reset(device_logic_id);
        if (err != DCMI_OK) {
            return err;
        }
        gplog(LOG_OP, "reset device inband success. card_id=%d, device_id=%d", card_id, device_id);
        return DCMI_OK;
    } else {
        gplog(LOG_OP, "device_type %d is not support.", device_type);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }
}
#endif

int dcmi_set_device_pre_reset(int card_id, int device_id)
{
    int err;
    enum dcmi_unit_type device_type = NPU_TYPE;
    unsigned int main_board_id = 0;

    // 支持物理机和A3、A5 Pod及Server特权容器场景
    main_board_id = dcmi_get_maindboard_id_inner();
    if (!dcmi_is_in_phy_machine_root() &&
        !(dcmi_is_in_privileged_docker_root() && ((dcmi_mainboard_is_arm_910_93(main_board_id))))) {
        gplog(LOG_OP, "Operation not permitted, only root user on physical machine can call this api.");
        return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
    }

    if (!(dcmi_mainboard_is_arm_910_93(main_board_id))) {
        if (dcmi_check_device_reset_vnpu_mode(card_id) == DCMI_OK) {
            gplog(LOG_OP, "card_id %d is in vnpu mode can not reset.\n", card_id);
            return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
        }
    }

    err = dcmi_get_device_type(card_id, device_id, &device_type);
    if (err != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_type failed. err is %d.", err);
        return err;
    }

    // 310p双芯片卡为smp模式，仅支持对device id0进行复位
    if ((dcmi_board_type_is_310p_duo_chips()) && (device_id != 0)) {
        gplog(LOG_OP, "device_id %d is not support.", device_id);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    if (device_type == NPU_TYPE) {
        err = dcmi_set_npu_device_pre_reset(card_id, device_id);
        if (err != DCMI_OK) {
            gplog(LOG_OP, "set pre reset failed. card_id=%d, device_id=%d, err=%d", card_id, device_id, err);
            return err;
        }

        gplog(LOG_OP, "set pre reset success. card_id=%d, device_id=%d", card_id, device_id);
        return DCMI_OK;
    } else {
        gplog(LOG_OP, "device_type %d is not support.", device_type);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }
}

STATIC int dcmi_check_permission_by_channel_type(const enum dcmi_reset_channel channel_type)
{
    if (channel_type != INBAND_CHANNEL) {
        if (!(dcmi_board_chip_type_is_ascend_910_93() || dcmi_board_chip_type_is_ascend_950_pod() ||
              dcmi_board_chip_type_is_ascend_950_server()) ||
            !dcmi_is_in_privileged_docker_root()) {
            gplog(LOG_OP, "Operation not permitted, only inband mode is supported on virtual machine or container.");
            return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
        }
    }
    return DCMI_OK;
}

int dcmi_check_910b_card_vm_docker(void)
{
    if ((dcmi_board_type_is_card() == TRUE) && (dcmi_board_chip_type_is_ascend_910b()) &&
        (dcmi_check_run_in_docker() || dcmi_check_run_in_vm())) {
        gplog(LOG_ERR, "Operation not permitted, this device can't call this api on virtual machine or container.");
        return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
    }
    return DCMI_OK;
}

int dcmi_check_device_reset_permission(const enum dcmi_reset_channel channel_type)
{
    int ret;

    if (dcmi_check_run_not_root()) {
        gplog(LOG_OP, "Operation not permitted, only root user can call this api.");
        return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
    }

    if (!dcmi_is_in_phy_machine()) {
        ret = dcmi_check_permission_by_channel_type(channel_type);
        if (ret != DCMI_OK) {
            gplog(LOG_OP, "call dcmi_check_permission_by_channel_type failed. err is %d", ret);
            return ret;
        }

        if ((!dcmi_board_chip_type_is_ascend_310()) && (!dcmi_board_chip_type_is_ascend_310p()) &&
            (!dcmi_board_chip_type_is_ascend_910b()) && (!dcmi_board_chip_type_is_ascend_910()) &&
            (!dcmi_board_chip_type_is_ascend_910_93()) && (!dcmi_board_chip_type_is_ascend_950())) {
            gplog(LOG_OP, "Operation not permitted, this device can't call this api on virtual machine or container.");
            return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
        }
    }

    /* 910B标卡在容器和虚拟机场景不支持热复位 */
    ret = dcmi_check_910b_card_vm_docker();
    if (ret != DCMI_OK) {
        printf("This command cannot be executed on a VM or container.\n");
        return ret;
    }

    /* 910B 支持物理机 + 特权容器 */
    if (dcmi_check_run_in_docker() &&
        (dcmi_board_chip_type_is_ascend_910b() || dcmi_board_chip_type_is_ascend_910_93() ||
         dcmi_board_chip_type_is_ascend_950())) {
        ret = dcmi_check_a2_a3_a5_device_reset_docker_permission();
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_check_a2_a3_a5_device_reset_docker_permission failed. err is %d.", ret);
            return ret;
        }
    }

    return DCMI_OK;
}

STATIC bool dcmi_need_query_hccs_status()
{
    return dcmi_board_chip_type_is_ascend_910b(); // 当前只有910B需要查询hccs互联状态
}

int dcmi_check_device_reset_vnpu_mode(int card_id)
{
    int ret = 0;
    int hccs_status = HCCS_OFF;
    unsigned int env_flag;
    int vir_flag;

    if (dcmi_check_run_in_docker() || dcmi_check_run_in_vm()) {
        // 在虚拟机或容器里，通过chip name判断是否算力切分
        // 获取当前场景信息
        ret = dcmi_get_environment_flag(&env_flag);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "Failed to get dcmi_get_environment_flag.\n");
            return DCMI_ERR_CODE_INNER_ERR;
        }

        // 获取是否算力切分
        ret = dcmi_check_vnpu_chip_is_vir(card_id, 0, &vir_flag);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "Failed to get dcmi_check_vnpu_chip_is_vir.\n");
            return DCMI_ERR_CODE_INNER_ERR;
        }

        if ((env_flag == ENV_PHYSICAL_PLAIN_CONTAINER) && (vir_flag == 1)) {
            return DCMI_OK;
        }
    } else {
        if (dcmi_need_query_hccs_status()) {
            // 当前只有910B需要查询hccs互联状态
            ret = dcmi_get_hccs_status(card_id, 0, &hccs_status);
            if (ret != DCMI_OK) {
                gplog(LOG_ERR, "Failed to get dcmi_get_hccs_status.\n");
                return DCMI_ERR_CODE_INNER_ERR;
            }
        }

        if (hccs_status == HCCS_ON) {
            if (dcmi_check_card_is_split_phy(0xff) == TRUE) {
                return DCMI_OK;
            }
        } else {
            if (dcmi_check_card_is_split_phy(card_id) == TRUE) {
                return DCMI_OK;
            }
        }
    }

    return DCMI_ERR_CODE_INNER_ERR;
}

DCMIDLL_HIDDEN int execute_npu_reset(int card_id, int device_id, enum dcmi_reset_channel channel_type)
{
    int err;

    switch (channel_type) {
        case INBAND_CHANNEL:
            err = dcmi_set_npu_device_reset_inband(card_id, device_id);
            break;
        case OUTBAND_CHANNEL:
            err = dcmi_set_npu_device_reset_outband(card_id, device_id);
            break;
        default:
            gplog(LOG_ERR, "channel_type %d is error.", channel_type);
            return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    return err;
}

int dcmi_set_device_reset(int card_id, int device_id, enum dcmi_reset_channel channel_type)
{
    int err;
    enum dcmi_unit_type device_type = NPU_TYPE;

    err = dcmi_check_device_reset_permission(channel_type);
    if (err != DCMI_OK) {
        return err;
    }

    if (card_id == ALL_DEVICE_RESET_CARD_ID && channel_type != INBAND_CHANNEL) {
        gplog(LOG_ERR, "This card_id is not supported in this scenario.");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (card_id != ALL_DEVICE_RESET_CARD_ID || !dcmi_board_chip_type_is_ascend_910_93()) {
        if (dcmi_get_attribute_set()->dcmi_version == DCMI_V2) {
            err = dcmiv2_get_device_type(card_id, &device_type);
        } else {
            err = dcmi_get_device_type(card_id, device_id, &device_type);
        }
        if (err != DCMI_OK) {
            gplog(LOG_ERR, "dcmi_get_device_type failed. err is %d.", err);
            return err;
        }
    }

    // Atlas 300i-duo为smp模式，仅支持对device id0进行复位
    if ((dcmi_board_type_is_310p_duo_chips()) && (device_id != 0)) {
        gplog(LOG_OP, "device_id %d is not support.", device_id);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    if (device_type != NPU_TYPE) {
        gplog(LOG_OP, "device_type %d is not support.", device_type);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    err = execute_npu_reset(card_id, device_id, channel_type);
    if (err != DCMI_OK) {
        gplog(LOG_OP, "reset failed. card_id=%d, device_id=%d, channel_type=%d, err=%d", card_id, device_id,
              channel_type, err);
        return err;
    }

    gplog(LOG_OP, "reset success. card_id=%d, device_id=%d, channel_type=%d", card_id, device_id, channel_type);
    return DCMI_OK;
}

int dcmi_set_device_rescan(int card_id, int device_id)
{
    int err;
    enum dcmi_unit_type device_type = NPU_TYPE;
    unsigned int main_board_id = 0;

    // 支持物理机和A3特权容器场景和A5Pod,Server特权容器
    main_board_id = dcmi_get_maindboard_id_inner();
    if (!dcmi_is_in_phy_machine_root() &&
        !(dcmi_is_in_privileged_docker_root() && (dcmi_mainboard_is_arm_910_93(main_board_id)))) {
        gplog(LOG_OP, "Operation not permitted, only root user on physical machine can call this api.");
        return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
    }

    err = dcmi_get_device_type(card_id, device_id, &device_type);
    if (err != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_type failed. err is %d.", err);
        return err;
    }

    // Atlas 300i-duo为smp模式，仅支持对device id0进行复位;
    if ((dcmi_board_type_is_310p_duo_chips()) && (device_id != 0)) {
        gplog(LOG_OP, "device_id %d is not support.", device_id);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    if (device_type == NPU_TYPE) {
        err = dcmi_set_npu_device_rescan(card_id, device_id);
        if (err != DCMI_OK) {
            gplog(LOG_OP, "set device rescan failed. card_id=%d, device_id=%d, err=%d", card_id, device_id, err);
            return err;
        }

        gplog(LOG_OP, "set device rescan success. card_id=%d, device_id=%d", card_id, device_id);
        return DCMI_OK;
    } else {
        gplog(LOG_OP, "device_type %d is not support.", device_type);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }
}

int dcmi_get_npu_outband_reset_state(int card_id, int device_id, unsigned char *reset_state)
{
#ifdef _WIN32
    return DCMI_ERR_CODE_NOT_SUPPORT;
#else
    int ret, logic_id;
    int pcie_slot_id; /* pcie卡的槽位号 */

    if (dcmi_board_type_is_card() != TRUE) {
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    // 获取pcie卡的槽位号
    if (dcmi_get_attribute_set()->dcmi_version == DCMI_V2) {
        ret = dcmiv2_get_device_logic_id(&logic_id, card_id, device_id);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "dcmiv2_get_device_logic_id failed. (ret=%d)", ret);
            return ret;
        }

        ret = dcmiv2_get_slot_id_by_dev_id(logic_id, &pcie_slot_id);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "Call dcmiv2_get_slot_id_by_dev_id failed. (ret=%d)", ret);
            return ret;
        }
    } else {
        ret = dcmi_get_card_pcie_slot(card_id, &pcie_slot_id);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "Call dcmi_get_pcie_slot failed. (ret=%d)", ret);
            return ret;
        }
    }

    // 用该函数查询复位结果,用以判断通路状态共获取两次
    ret = dcmi_ipmi_get_npu_reset_state(pcie_slot_id, device_id, reset_state);
    if (ret != DCMI_OK) {
        sleep(1); // 延迟1s
        ret = dcmi_ipmi_get_npu_reset_state(pcie_slot_id, device_id, reset_state);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "Call dcmi_ipmi_get_npu_reset_state failed. err is %d.", ret);
            return ret;
        }
    }

    return DCMI_OK;
#endif
}

int dcmi_get_device_outband_channel_state(int card_id, int device_id, int *channel_state)
{
    enum dcmi_unit_type device_type = NPU_TYPE;
    int ret;
    unsigned int main_board_id = 0;

    // 支持物理机和A3、A5 Pod及Server特权容器场景
    main_board_id = dcmi_get_maindboard_id_inner();
    if (dcmi_get_attribute_set()->dcmi_version == DCMI_V2) {
        gplog(LOG_OP, "This product does not support this api.");
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    if (!dcmi_is_in_phy_machine_root() &&
        !(dcmi_is_in_privileged_docker_root() && dcmi_mainboard_is_arm_910_93(main_board_id))) {
        gplog(LOG_ERR, "Operation not permitted, only root user on physical machine can call this api.");
        return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
    }

    if (channel_state == NULL) {
        gplog(LOG_ERR, "channel state is invalid.");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    ret = dcmi_get_device_type(card_id, device_id, &device_type);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_get_device_type failed.%d.", ret);
        return ret;
    }

    // 310p双芯片卡为smp模式，仅支持对device id 0进行预复位
    if ((device_type == NPU_TYPE) && ((dcmi_board_type_is_310p_duo_chips() != TRUE) || (device_id == 0))) {
        ret = dcmi_get_device_npu_outband_channel_state(card_id, device_id, channel_state);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_get_device_npu_outband_channel_state failed, card_id=%d, device_id=%d. err is %d",
                  card_id, device_id, ret);
            return ret;
        }
    } else {
        gplog(LOG_ERR, "device_type %d is error.", device_type);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    return DCMI_OK;
}

int dcmi_get_upstream_port_offset(int board_id, unsigned int *upstream_port_offset)
{
    if (board_id == DCMI_310_CARD_DMPC_MCU_BOARD_ID) {
        *upstream_port_offset = ASM_PCIE_UPSTREAM_BUS_ADDR;
        return DCMI_OK;
    } else {
#ifdef X86
        if (dcmi_board_chip_type_is_ascend_310()) {
            *upstream_port_offset = NPU_310_PCIE_UPSTREAM_BUS_ADDR;
        } else if (dcmi_board_chip_type_is_ascend_310p()) {
            *upstream_port_offset = NPU_310P_PCIE_UPSTREAM_BUS_ADDR;
        } else if (dcmi_board_chip_type_is_ascend_910()) {
            *upstream_port_offset = NPU_910_PCIE_UPSTREAM_BUS_ADDR;
        } else {
            gplog(LOG_ERR, "call dcmi_get_upstream_port_offset chip type (%d) is invalid.", dcmi_get_board_chip_type());
            return DCMI_ERR_CODE_INNER_ERR;
        }
        return DCMI_OK;
#else
        *upstream_port_offset = PCIE_UPSTREAM_BUS_ADDR;
        return DCMI_OK;
#endif
    }
}

int dcmi_set_npu_device_close_pcie_upstream(int card_id, int device_id, struct dcmi_card_info *card_info)
{
    int ret, board_id = 0;
    unsigned int port_control_offset = 0;

    ret = dcmi_get_card_board_id(card_id, &board_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call get_card_board_id failed.err is %d.", ret);
        return ret;
    }

    ret = dcmi_get_upstream_port_offset(board_id, &port_control_offset);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_get_upstream_port_offset failed.err is %d.", ret);
        return ret;
    }

    ret = dcmi_pci_write_conf_byte(card_info->device_info[device_id].switch_pcieinfo, port_control_offset,
                                   CLOSE_PCIE_UPSTREAM);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call pcidr_write_conf_byte failed. err is %d.", ret);
    }
    return ret;
}

void dcmi_get_brother_card_id(int card_id, int *brother_card_id)
{
    *brother_card_id = g_brother_card_id[card_id];
}

int dcmi_check_device_cpld_version(int card_id)
{
    int ret = 0;
    unsigned char fru_id = 0;
    unsigned char cpld_version[CPLD_VERSION_SIZE] = {0};

    ret = dcmi_ipmi_get_npu_fru_id(card_id, &fru_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_ipmi_get_npu_fru_id failed, id=%d. err is %d.", card_id, ret);
        return ret;
    }

    ret = dcmi_ipmi_get_cpld_version(fru_id, cpld_version);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_ipmi_get_cpld_version failed, id=%d. err is %d.", card_id, ret);
        return ret;
    }

    if (strcmp((const char *)cpld_version, MIN_CPLD_VERSION) < 0) {
        gplog(LOG_ERR, "The CPLD firmware version (%s) on card %d does not meet the minimum requirement (%s).",
              cpld_version, card_id, MIN_CPLD_VERSION);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    return ret;
}

int dcmi_pre_reset_brother_card_set_flag(int master_logic_id, int slaver_logic_id, int brother_master_logic_id,
                                         int brother_slave_logic_id, int brother_card_id)
{
    int ret;
    ret = dsmi_hot_reset_atomic(master_logic_id, DSMI_SUBCMD_HOTRESET_SETFLAG);
    if (ret != DSMI_OK) {
        gplog(LOG_ERR, "call dsmi_hot_reset_atomic failed. err is %d.master_logic_id=%d", ret, master_logic_id);
        return dcmi_convert_error_code(ret);
    }
    ret = dsmi_hot_reset_atomic(slaver_logic_id, DSMI_SUBCMD_HOTRESET_SETFLAG);
    if (ret != DSMI_OK) {
        (void)dsmi_hot_reset_atomic(master_logic_id, DSMI_SUBCMD_HOTRESET_CLEARFLAG);
        gplog(LOG_ERR, "call dsmi_hot_reset_atomic failed. err is %d.slaver_logic_id=%d", ret, slaver_logic_id);
        return dcmi_convert_error_code(ret);
    }
    if (brother_card_id != -1) {
        ret = dsmi_hot_reset_atomic(brother_master_logic_id, DSMI_SUBCMD_HOTRESET_SETFLAG);
        if (ret != DSMI_OK) {
            (void)dsmi_hot_reset_atomic(master_logic_id, DSMI_SUBCMD_HOTRESET_CLEARFLAG);
            (void)dsmi_hot_reset_atomic(slaver_logic_id, DSMI_SUBCMD_HOTRESET_CLEARFLAG);
            gplog(LOG_ERR, "call dsmi_hot_reset_atomic failed. err is %d.brother_master_logic_id=%d", ret,
                  brother_master_logic_id);
            return dcmi_convert_error_code(ret);
        }
        ret = dsmi_hot_reset_atomic(brother_slave_logic_id, DSMI_SUBCMD_HOTRESET_SETFLAG);
        if (ret != DSMI_OK) {
            (void)dsmi_hot_reset_atomic(master_logic_id, DSMI_SUBCMD_HOTRESET_CLEARFLAG);
            (void)dsmi_hot_reset_atomic(slaver_logic_id, DSMI_SUBCMD_HOTRESET_CLEARFLAG);
            (void)dsmi_hot_reset_atomic(brother_master_logic_id, DSMI_SUBCMD_HOTRESET_CLEARFLAG);
            gplog(LOG_ERR, "call dsmi_hot_reset_atomic failed. err is %d.brother_slave_logic_id=%d", ret,
                  brother_slave_logic_id);
            return dcmi_convert_error_code(ret);
        }
    }
    return dcmi_convert_error_code(ret);
}

int dcmi_pre_reset_brother_card_outbind(int card_id, int brother_card_id)
{
    int ret;
    int master_logic_id, slaver_logic_id, brother_master_logic_id, brother_slave_logic_id;

    ret = dcmi_get_device_logic_id(&master_logic_id, card_id, 0);
    ret |= dcmi_get_device_logic_id(&slaver_logic_id, card_id, 1);
    if (brother_card_id != -1) {
        ret |= dcmi_get_device_logic_id(&brother_master_logic_id, brother_card_id, 0);
        ret |= dcmi_get_device_logic_id(&brother_slave_logic_id, brother_card_id, 1);
    }
    if (ret != 0) {
        gplog(LOG_ERR, "get_logicid failed. err is %d. card_id=%d, brother_card_id=%d", ret, card_id, brother_card_id);
        return DCMI_ERR_CODE_INNER_ERR;
    }

    /* 依次判断4个device是否可以复位 */
    ret = dcmi_pre_reset_brother_card_set_flag(master_logic_id, slaver_logic_id, brother_master_logic_id,
                                               brother_slave_logic_id, brother_card_id);
    if (ret != DCMI_OK) {
        return ret;
    }

    dcmi_npu_msn_env_clean(card_id);
    (void)dsmi_hot_reset_atomic(master_logic_id, DSMI_SUBCMD_HOTRESET_UNBIND);
    (void)dsmi_hot_reset_atomic(slaver_logic_id, DSMI_SUBCMD_HOTRESET_UNBIND);
    if (brother_card_id != -1) {
        dcmi_npu_msn_env_clean(brother_card_id);
        (void)dsmi_hot_reset_atomic(brother_master_logic_id, DSMI_SUBCMD_HOTRESET_UNBIND);
        (void)dsmi_hot_reset_atomic(brother_slave_logic_id, DSMI_SUBCMD_HOTRESET_UNBIND);
    }
    (void)dsmi_hot_reset_atomic(slaver_logic_id, DSMI_SUBCMD_HOTRESET_REMOVE);
    (void)dsmi_hot_reset_atomic(master_logic_id, DSMI_SUBCMD_HOTRESET_REMOVE);
    if (brother_card_id != -1) {
        (void)dsmi_hot_reset_atomic(brother_slave_logic_id, DSMI_SUBCMD_HOTRESET_REMOVE);
        (void)dsmi_hot_reset_atomic(brother_master_logic_id, DSMI_SUBCMD_HOTRESET_REMOVE);
    }
    return 0;
}

STATIC bool dcmi_need_clear_running_proc()
{
    return (dcmi_board_chip_type_is_ascend_910b() || dcmi_board_chip_type_is_ascend_910_93());
}

int dcmi_pre_reset_device(int card_id, int brother_card_id, int id)
{
    int ret;
    unsigned int main_board_id = 0;

#ifndef _WIN32
    main_board_id = dcmi_get_maindboard_id_inner();
    if (dcmi_mainboard_is_arm_910_93(main_board_id)) {
        // A3场景下判断cpld版本是否支持
        ret = dcmi_check_device_cpld_version(card_id);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_check_device_cpld_version failed, id=%d. err is %d.", card_id, ret);
            return ret;
        }
        if (brother_card_id != -1) {
            ret = dcmi_check_device_cpld_version(brother_card_id);
            if (ret != DCMI_OK) {
                gplog(LOG_ERR, "call dcmi_check_device_cpld_version failed, id=%d. err is %d.", brother_card_id, ret);
                return ret;
            }

            ret = dcmi_clear_running_proc();
            if (ret != DCMI_OK) {
                gplog(LOG_ERR, "call dcmi_clear_running_proc failed, id=%d. err is %d.", card_id, ret);
                return ret;
            }
        }
        ret = dcmi_pre_reset_brother_card_outbind(card_id, brother_card_id);
        return ret;
    }
    if (dcmi_need_clear_running_proc()) {
        ret = dcmi_clear_running_proc();
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_clear_running_proc failed, id=%d. err is %d.", card_id, ret);
            return ret;
        }
    }
    ret = dsmi_hot_reset_atomic(id, DSMI_SUBCMD_PRERESET_ASSEMBLE);
#else
    ret = dsmi_pre_reset_soc(id, 0);
#endif
    if (ret != DSMI_OK) {
        gplog(LOG_ERR, "pre reset soc failed, id=%d. err is %d.", id, ret);
        return dcmi_convert_error_code(ret);
    }

    return ret;
}

STATIC bool dcmi_support_npu_device_hot_reset()
{
    return (dcmi_board_chip_type_is_ascend_950_pod() || dcmi_board_chip_type_is_ascend_950_server());
}

STATIC bool dcmi_need_op_pcie_upstream()
{
    return !dcmi_board_chip_type_is_ascend_950(); // 950不需要打开上游端口
}

int dcmi_set_npu_device_pre_reset(int card_id, int device_id)
{
    unsigned int device_phy_id = 0, main_board_id = 0;
    struct dcmi_card_info *card_info = NULL;
    int brother_card_id = -1;

    main_board_id = dcmi_get_maindboard_id_inner();
    if (dcmi_board_type_is_card() != TRUE && !dcmi_mainboard_is_arm_910_93(main_board_id) &&
        !dcmi_support_npu_device_hot_reset()) {
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }
    // 获取卡的信息
    int ret = dcmi_get_card_info(card_id, &card_info);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_get_card_info failed, id=%d. err is %d.", card_id, ret);
        return ret;
    }
    // A3场景下获取网口互助卡的信息
    if (dcmi_mainboard_is_arm_910_93(main_board_id)) {
        ret = dcmi_get_netdev_brother_device(card_id, device_id, &brother_card_id);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_get_net_dev_brother_device failed. err is %d.", ret);
            return ret;
        }
        g_brother_card_id[card_id] = brother_card_id;
    }

    int device_logic_id = card_info->device_info[device_id].logic_id;
    ret = dsmi_get_phyid_from_logicid(device_logic_id, &device_phy_id);
    if (ret != DSMI_OK) {
        gplog(LOG_ERR, "call dsmi_get_phyid_from_logicid failed. err is %d.", ret);
        return dcmi_convert_error_code(ret);
    }

    int id = (dcmi_board_chip_type_is_ascend_310()) ? (int)device_phy_id : device_logic_id;
    ret = dcmi_pre_reset_device(card_id, brother_card_id, id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_pre_reset_device failed, id=%d. err is %d.", card_id, ret);
        return ret;
    }

    sleep(1);
#ifndef _WIN32
    // 关闭上游端口
    if (!dcmi_mainboard_is_arm_910_93(main_board_id) && dcmi_need_op_pcie_upstream()) {
        ret = dcmi_set_npu_device_close_pcie_upstream(card_id, device_id, card_info);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_set_npu_device_close_pcie_upstream failed, id=%d. err is %d.", card_id, ret);
            return ret;
        }
    }
#endif

    return ret;
}

int dcmi_set_npu_device_open_pcie_upstream(int card_id, int device_id, struct dcmi_card_info *card_info)
{
    int ret;
    int board_id = 0;
    unsigned int port_control_offset = 0;

    ret = dcmi_get_card_board_id(card_id, &board_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call get_card_board_id failed.err is %d.", ret);
        return ret;
    }

    ret = dcmi_get_upstream_port_offset(board_id, &port_control_offset);
    if (ret != DCMI_OK) {
        return ret;
    }

    ret = dcmi_pci_write_conf_byte(card_info->device_info[device_id].switch_pcieinfo, port_control_offset,
                                   OPEN_PCIE_UPSTREAM);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call pcidr_write_conf_byte failed.%d.\n", ret);
        return ret;
    }

    return DCMI_OK;
}

int dcmi_rescan_card(int card_id, int device_id, struct dcmi_card_info *card_info)
{
    int ret;
    int logic_id, sub_logic_id;
    logic_id = card_info->device_info[0].logic_id;
    sub_logic_id = card_info->device_info[1].logic_id;

    ret = dsmi_hot_reset_atomic(sub_logic_id, DSMI_SUBCMD_HOTRESET_RESCAN);
    if ((ret != DSMI_OK) && (ret != DSMI_ERR_NOT_SUPPORT)) {
        gplog(LOG_ERR, "call dsmi_hot_reset_atomic failed, id=%d. err is %d.", sub_logic_id, ret);
        return dcmi_convert_error_code(ret);
    }

    ret = dsmi_hot_reset_atomic(logic_id, DSMI_SUBCMD_HOTRESET_RESCAN);
    if ((ret != DSMI_OK) && (ret != DSMI_ERR_NOT_SUPPORT)) {
        gplog(LOG_ERR, "call dsmi_hot_reset_atomic failed, id=%d. err is %d.", logic_id, ret);
        return dcmi_convert_error_code(ret);
    }

    return DCMI_OK;
}

int dcmi_set_double_npu_device_rescan(int card_id, int device_id, struct dcmi_card_info *card_info)
{
    int ret, brother_card_id = -1;
    struct dcmi_card_info *bro_card_info = NULL;

    dcmi_get_brother_card_id(card_id, &brother_card_id);

    if (brother_card_id != -1) {
        ret = dcmi_get_card_info(brother_card_id, &bro_card_info);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_get_card_info failed, card_id=%d. err is %d.", brother_card_id, ret);
            return ret;
        }

        ret = dcmi_rescan_card(brother_card_id, device_id, bro_card_info);
        if (ret != 0) {
            gplog(LOG_ERR, "call dcmi_rescan_card brother failed, card_id=%d. err is %d.", brother_card_id, ret);
            return ret;
        }
        gplog(LOG_OP, "call dcmi_rescan_card succuss, card_id=%d.", brother_card_id);
    }

    ret = dcmi_rescan_card(card_id, device_id, card_info);
    if (ret != 0) {
        gplog(LOG_ERR, "call dcmi_rescan_card failed, card_id=%d. err is %d.", card_id, ret);
        return ret;
    }

    return DCMI_OK;
}

int dcmi_set_npu_device_rescan(int card_id, int device_id)
{
    int ret;
    int device_logic_id;
    unsigned int device_phy_id = 0;
    unsigned int main_board_id = 0;

    main_board_id = dcmi_get_maindboard_id_inner();
    struct dcmi_card_info *card_info = NULL;
    if (dcmi_board_type_is_card() != TRUE && !dcmi_mainboard_is_arm_910_93(main_board_id) &&
        !dcmi_support_npu_device_hot_reset()) {
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }
    // 获取卡的信息
    ret = dcmi_get_card_info(card_id, &card_info);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_get_card_info failed, card_id=%d. err is %d.", card_id, ret);
        return ret;
    }

#ifndef _WIN32
    if (dcmi_mainboard_is_arm_910_93(main_board_id)) { // 910A3不需要打开上游端口
        ret = dcmi_set_double_npu_device_rescan(card_id, device_id, card_info);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_set_double_npu_device_rescan failed.%d.\n", ret);
            return ret;
        }
        return ret;
    } else {
        if (dcmi_need_op_pcie_upstream()) {
            ret = dcmi_set_npu_device_open_pcie_upstream(card_id, device_id, card_info); // 打开上游端口
            if (ret != DCMI_OK) {
                gplog(LOG_ERR, "call dcmi_set_npu_device_open_pcie_upstream failed. err is %d.", ret);
                return ret;
            }
        }
    }
#endif
    sleep(1);

    device_logic_id = card_info->device_info[device_id].logic_id;
    ret = dsmi_get_phyid_from_logicid(device_logic_id, &device_phy_id);
    if (ret != DSMI_OK) {
        gplog(LOG_ERR, "call dsmi_get_phyid_from_logicid failed. err is %d.", ret);
        return dcmi_convert_error_code(ret);
    }

    int id = (dcmi_board_chip_type_is_ascend_310()) ? (int)device_phy_id : device_logic_id;

    ret = dsmi_hot_reset_atomic(id, DSMI_SUBCMD_HOTRESET_RESCAN);
    if ((ret != DSMI_OK) && (ret != DSMI_ERR_NOT_SUPPORT)) {
        gplog(LOG_ERR, "call dsmi_hot_reset_atomic failed, id=%d. err is %d.", id, ret);
    }

    return dcmi_convert_error_code(ret);
}

// 910的SMP架构时为dcmi_set_npu_smp_hot_reset
int dcmi_set_all_npu_hot_reset()
{
    int ret;
    int device_id = dcmi_get_attribute_set()->reset_all_device_id;
    gplog(LOG_OP, "Reset all device. device_id is %d.", device_id);

    if (dcmi_need_clear_running_proc()) {
        ret = dcmi_clear_running_proc();
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_clear_running_proc failed, id=%d. err is %d.", device_id, ret);
            return ret;
        }
    }

#ifndef _WIN32
    // 0为flag，预留字段，当前无意义。
    ret = dsmi_hot_reset_atomic(device_id, DSMI_SUBCMD_HOTRESET_ASSEMBLE);
    if (ret != DSMI_OK) {
        gplog(LOG_ERR, "call dsmi_hot_reset_atomic failed. ret is %d.", ret);
    }
#else
    ret = dsmi_hot_reset_soc(device_id);
    if (ret != DSMI_OK) {
        gplog(LOG_ERR, "call dsmi_hot_reset_soc failed. ret is %d.", ret);
    }
#endif
    else {
        gplog(LOG_OP, "Resetting all npu successfully.");
    }

    return dcmi_convert_error_code(ret);
}

#define MAX_LINE_LENGTH 256
void dcmi_npu_msn_env_clean(int cardId)
{
    int ret, logicId = 0;
    char clean_cmd[MAX_LINE_LENGTH] = {0};
    if (cardId == -1) {
        // kill 所有 msn日志传输进程
        ret = sprintf_s(clean_cmd, MAX_LINE_LENGTH,
                        "kill -9 $(ps -ef | awk '/msnpureport report --permanent -d/&&!/awk/{print $2}')"
                        " > /dev/null 2>&1");
    } else {
        // kill 一个 msn日志传输进程
        // 仅使用die0去拉起msn日志传输进程，故只清除die0相关进程
        ret = dcmi_get_common_device_logic_id(&logicId, cardId, 0);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_get_common_device_logic_id failed. err is %d.", ret);
            return;
        }
        ret = sprintf_s(clean_cmd, MAX_LINE_LENGTH,
                        "kill -9 $(ps -ef | awk '/msnpureport report --permanent -d %d /&&!/awk/{print $2}')"
                        " > /dev/null 2>&1",
                        logicId);
    }

    if (ret < 0) {
        gplog(LOG_ERR, "Call sprintf_s failed. ret=%d", ret);
        return;
    }

    ret = system(clean_cmd);
    if (ret == -1) {
        gplog(LOG_ERR, "Run clean_cmd failed.");
        return;
    }
    return;
}

STATIC void dcmi_remove_all_whitespace(char *buffer, int buffer_len)
{
    char *src = buffer; // 读取指针
    char *dst = buffer; // 写入指针（原地修改）

    if (buffer == NULL || buffer_len <= 0) {
        return;
    }

    while (*src) {
        // 如果当前字符不是空白字符，则保留
        if ((*src) != ' ') {
            *dst = *src;
            dst++;
        }
        src++;
    }
    // 结束字符串
    *dst = '\0';
}

int dcmi_check_pid_valid(char *token)
{
    int token_len;
    int i;

    token_len = strlen(token);
    for (i = 0; i < token_len; i++) {
        if (token[i] < '0' || token[i] > '9') {
            return DCMI_ERR_CODE_INVALID_PARAMETER;
        }
    }

    return DCMI_OK;
}

int dcmi_match_proc_info(char *proc_name, int proc_len, int pid, bool *found_flag)
{
    int ret;
    char *name_start = NULL;
    char *name_end = NULL;
    FILE *fp = NULL;
    char status_path[DCMI_BUFFER_SIZE] = {0};
    char line[LINE_MAX_LEN];

    ret = sprintf_s(status_path, DCMI_BUFFER_SIZE, "/proc/%d/status", pid);
    if (ret <= 0) {
        gplog(LOG_ERR, "sprintf_s failed.");
        return DCMI_ERR_CODE_SECURE_FUN_FAIL;
    }

    // 1.查看status_path是否存在
    if (access(status_path, F_OK) != 0) {
        gplog(LOG_INFO, "%s isn't exist!", status_path);
        return DCMI_OK; // 此处为进程不存在，不影响热复位功能使用
    }

    // 2. 打开 status 文件
    fp = fopen(status_path, "r");
    if (fp == NULL) {
        gplog(LOG_ERR, "open /proc/%d/status failed", pid);
        return DCMI_ERR_CODE_FILE_OPERATE_FAIL;
    }

    // 3. 逐行读取，查找 "Name:" 字段
    while (fgets(line, sizeof(line), fp) != NULL) {
        // 检查是否以 "Name:" 开头（忽略大小写）
        if (strncmp(line, "Name:", CMP_NAME_MAX_SIZE) == 0) {
            // 提取进程名（去掉开头的 "Name:" 和空白）
            name_start = line + CMP_NAME_MAX_SIZE;
            // 跳过空白字符
            while (*name_start && isspace(*name_start)) {
                name_start++;
            }
            // 提取到行尾或下一个空格
            name_end = name_start;
            while (*name_end && !isspace(*name_end)) {
                name_end++;
            }
            *name_end = '\0'; // 截断

            if (strcmp(name_start, proc_name) == 0) {
                *found_flag = TRUE;
                break;
            }
            break;
        }
    }

    ret = fclose(fp);
    if (ret != 0) {
        gplog(LOG_ERR, "close /proc/%d/status failed", pid);
        return DCMI_ERR_CODE_FILE_OPERATE_FAIL;
    }

    return DCMI_OK;
}

int dcmi_get_pid_and_proc_name(char *buffer, char *process_name, int *pid, int *copy_len, bool *valid_flag)
{
    int ret;
    int para_index = 0;
    int tmp_copy_len = 0;
    int token_len = 0;
    char *token = NULL;
    char *context = NULL;
    char target_string[WHITE_PROC_TARGET_MAX_SIZE] = "AllowKilledWhenResetNPU";

    token = strtok_s(buffer, ":", &context);
    while (token != NULL) {
        token_len = strlen(token);
        if (para_index == 0) {
            ret = strcmp(token, target_string);
            if (ret != 0) {
                gplog(LOG_INFO, "call strcmp failed, err is %d.", ret);
                return DCMI_OK; // 格式内容不匹配，不影响功能使用
            }
        } else if (para_index == WHITE_PROC_NAME_OFFSET) {
            tmp_copy_len = (token_len < NAME_MAX_SIZE) ? token_len : NAME_MAX_SIZE;
            ret = memcpy_s(process_name, sizeof(char) * tmp_copy_len, token, sizeof(char) * tmp_copy_len);
            if (ret != 0) {
                gplog(LOG_ERR, "call memcpy_s failed, err is %d.", ret);
                return DCMI_ERR_CODE_MEM_OPERATE_FAIL;
            }
            process_name[tmp_copy_len] = '\0';
        } else if (para_index == WHITE_PROC_PID_OFFSET) {
            ret = dcmi_check_pid_valid(token);
            if (ret != DCMI_OK) {
                // 由于对于非法pid的处理是选择跳过，不会影响功能使用，所以此处不记录错误日志
                gplog(LOG_INFO, "pid is invalid. pid = %s.", token);
                return DCMI_OK;
            }
            *pid = (int)strtol(token, NULL, BASE_TEN_NUMERAL_SYSTEM);
        }
        token = strtok_s(NULL, ":", &context);
        para_index++;
    }

    if (para_index != WHITE_PROC_MAX_OFFSET) {
        gplog(LOG_INFO, "para_index is incorrect!");
        return DCMI_OK; // 由于此处是文件格式内容不匹配，不影响功能使用，所以此处返回DCMI_OK
    }

    *copy_len = tmp_copy_len;
    *valid_flag = TRUE;
    return DCMI_OK;
}

STATIC int dcmi_check_is_valid_string(char *buffer, int *pid, int buffer_size, bool *flag)
{
    int ret;
    int tmp_pid = 0;
    int copy_len = 0;
    bool found_flag = FALSE;
    bool valid_flag = FALSE;
    char process_name[WHITE_PROC_NAME_MAX_SIZE];

    ret = dcmi_get_pid_and_proc_name(buffer, process_name, &tmp_pid, &copy_len, &valid_flag);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_get_pid_and_proc_name failed, err is %d.", ret);
        return ret;
    }
    if (!valid_flag) {
        gplog(LOG_INFO, "This string is invalid");
        return DCMI_OK;
    }

    // 根据pid和name来做匹配
    ret = dcmi_match_proc_info(process_name, copy_len, tmp_pid, &found_flag);
    if (ret != DCMI_OK) {
        gplog(LOG_INFO, "call dcmi_match_proc_info fail!");
        return ret;
    }
    if (!found_flag) {
        gplog(LOG_INFO, "Can't match this pid %d and process_name", tmp_pid);
        return DCMI_OK;
    }

    *flag = TRUE;
    *pid = tmp_pid;
    gplog(LOG_INFO, "pid %d and name %s are matched!", *pid, process_name);
    return DCMI_OK;
}

int dcmi_check_if_occupy_proc_exist(OCCUPIED_PROC_INFO *info, bool *need_kill)
{
    int i;
    int ret;
    bool tmp_flag = false;

    for (i = 0; i < info->pid_cnt; i++) {
        if (info->state[i] == PROC_STATE_DEAD) {
            continue;
        }
        ret = kill(info->pid[i], 0);
        if (ret == -1) {
            info->state[i] = PROC_STATE_DEAD;
            gplog(LOG_INFO, "PID %d Has been successfully terminated", info->pid[i]);
            continue;
        } else if (ret == 0) {
            gplog(LOG_INFO, "PID %d is still alive", info->pid[i]);
            tmp_flag = true;
        } else {
            gplog(LOG_ERR, "Failed to send the zero signal to the process(%d)", info->pid[i]);
            return DCMI_ERR_CODE_INNER_ERR;
        }
    }

    *need_kill = tmp_flag;
    return DCMI_OK;
}

int dcmi_kill_all_occupy_npu_proc(OCCUPIED_PROC_INFO *info)
{
    int i;
    int try_cnt = 0;
    int ret;
    bool need_kill = true;
    while (try_cnt < KILL_MAX_TRY_CNT && need_kill) {
        for (i = 0; i < info->pid_cnt; i++) {
            if (info->state[i] == PROC_STATE_DEAD) {
                continue;
            }

            ret = kill(info->pid[i], 0);
            if (ret != 0) {
                info->state[i] = PROC_STATE_DEAD;
                gplog(LOG_INFO, "this process is dead! pid = %d", info->pid[i]);
                continue;
            }

            ret = kill(info->pid[i], SIGKILL);
            if (ret != 0) {
                gplog(LOG_INFO, "Failed to kill process(%d), try_cnt = %d", info->pid[i], try_cnt);
                return DCMI_ERR_CODE_INNER_ERR;
            }
        }

        sleep(WHITE_PROC_KILL_WAIT_TIME);

        ret = dcmi_check_if_occupy_proc_exist(info, &need_kill);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_check_if_occupy_proc_exist fail! ret = %d", ret);
            return ret;
        }

        try_cnt++;
    }
    return DCMI_OK;
}

int dcmi_get_white_proc_cfg_info(WHITE_PROC_INFO *proc_info, FILE *fp)
{
    int ret;
    int pid = -1;
    int proc_num = 0;
    int buff_len = 0;
    bool string_match_flag = FALSE;
    char buffer[WHITE_PROC_BUFFER_SIZE];

    // 逐行读取文本内容，抠出白名单进程信息
    while ((fgets(buffer, sizeof(buffer), fp) != NULL) && proc_num < WHITE_PROC_MAX_NUM) {
        string_match_flag = FALSE;
        proc_num++;
        buff_len = strlen(buffer);
        // 去除行末的换行符（如果存在）
        if (buff_len > 0 && buffer[buff_len - 1] == '\n') {
            buffer[buff_len - 1] = '\0';
        }
        // 删除buffer中的空格
        dcmi_remove_all_whitespace(buffer, WHITE_PROC_BUFFER_SIZE);
        // 检查是否匹配目标格式
        ret = dcmi_check_is_valid_string(buffer, &pid, WHITE_PROC_BUFFER_SIZE, &string_match_flag);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_check_is_valid_string fail. err = %d", ret);
            return ret;
        }
        if (!string_match_flag) {
            gplog(LOG_INFO, "Format mismatch, ignore: %s", buffer);
            continue;
        }

        // 判断进程是否存在
        ret = kill(pid, 0);
        if (ret == -1) {
            gplog(LOG_INFO, "The process does not exist, pid = %d", pid);
            continue;
        }

        // 满足条件将pid存到info结构体中
        proc_info->pid[proc_info->proc_num] = pid;
        proc_info->proc_num = proc_info->proc_num + 1;
    }

    return DCMI_OK;
}

STATIC int get_privileged_docker_env_file_path(char *filename, int name_len)
{
    int ret = DCMI_OK;
    char default_file_path[WHITE_PROC_CFG_FILE_NAME_LEN] = "/etc/custom_process.cfg";
    char dp_file_path[WHITE_PROC_CFG_FILE_NAME_LEN] = "/host-etc/custom_process.cfg";
    char node_agent_file_path[WHITE_PROC_CFG_FILE_NAME_LEN] = "/host/etc/custom_process.cfg";

    ret = access(dp_file_path, F_OK);
    if (ret == 0) {
        ret = sprintf_s(filename, name_len, "%s", dp_file_path);
        return ret;
    }

    ret = access(node_agent_file_path, F_OK);
    if (ret == 0) {
        ret = sprintf_s(filename, name_len, "%s", node_agent_file_path);
        return ret;
    }

    // 默认路径
    ret = sprintf_s(filename, name_len, "%s", default_file_path);
    return ret;
}

int dcmi_get_white_process_info(WHITE_PROC_INFO *proc_info)
{
    int ret;
    FILE *fp = NULL;
    char *result;
    char filename[WHITE_PROC_CFG_FILE_NAME_LEN];
    char resolved_path[PATH_MAX];
    char host_file_path[WHITE_PROC_CFG_FILE_NAME_LEN] = "/etc/custom_process.cfg";

    if (dcmi_check_run_in_privileged_docker()) {
        ret = get_privileged_docker_env_file_path(filename, WHITE_PROC_CFG_FILE_NAME_LEN);
    } else {
        ret = sprintf_s(filename, WHITE_PROC_CFG_FILE_NAME_LEN, "%s", host_file_path);
    }

    if (ret < 0) {
        gplog(LOG_ERR, "sprintf_s failed, ret = %d", ret);
        return DCMI_ERR_CODE_SECURE_FUN_FAIL;
    }

    result = realpath(filename, resolved_path);
    if (result == NULL) {
        gplog(LOG_ERR, "Error resolving path.errno is %d", errno);
        return DCMI_OK;
    }
    gplog(LOG_INFO, "resolved_path = %s", resolved_path);
    // 打开文件，路劲为/etc/custom_process.cfg
    fp = fopen(resolved_path, "r+"); // 文件默认创建，如果打开失败，则记录
    if (fp == NULL) {
        gplog(LOG_ERR, "open custom_process.cfg failed.");
        return DCMI_ERR_CODE_FILE_OPERATE_FAIL;
    }

    ret = dcmi_get_white_proc_cfg_info(proc_info, fp);
    if (ret != DCMI_OK) {
        (void)fclose(fp);
        gplog(LOG_ERR, "call dcmi_get_white_proc_cfg_info fail.");
        return ret;
    }

    ret = fclose(fp);
    if (ret != 0) {
        gplog(LOG_ERR, "fclose failed, err is %d.", ret);
        return DCMI_ERR_CODE_FILE_OPERATE_FAIL;
    }

    return DCMI_OK;
}

bool dcmi_check_is_in_white_proc(WHITE_PROC_INFO proc_info, int pid)
{
    int i;

    for (i = 0; i < proc_info.proc_num; i++) {
        if (pid == proc_info.pid[i]) {
            gplog(LOG_INFO, "The process is in the whitelist, pid = %d", pid);
            return TRUE;
        }
    }
    return FALSE;
}

int dcmi_get_current_device_proc(WHITE_PROC_INFO proc_info, int card_id, int device_id, OCCUPIED_PROC_INFO *info)
{
    int ret;
    int pid = -1;
    int proc_index;
    int proc_num = 0;
    bool is_white_proc_flag = FALSE;
    enum dcmi_unit_type device_type = NPU_TYPE;
    struct dcmi_proc_mem_info chip_proc_info[MAX_PROC_NUM_IN_DEVICE] = {0};

    ret = dcmi_get_device_type(card_id, device_id, &device_type);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_type failed. err is %d.", ret);
        return ret;
    }

    if (device_type != NPU_TYPE) { // 由于此处仅支持npu设备，所以其他类型设备直接返回成功
        return DCMI_OK;
    }

    ret = dcmi_get_npu_proc_mem_info(card_id, device_id, chip_proc_info, &proc_num);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_npu_proc_mem_info failed. err is %d.", ret);
        return ret;
    }

    if (proc_num == 0) {
        gplog(LOG_INFO, "this device is not occupying. card_id = %d, device_id = %d", card_id, device_id);
    }

    for (proc_index = 0; proc_index < proc_num; proc_index++) {
        pid = chip_proc_info[proc_index].proc_id;
        gplog(LOG_INFO, "this process is occupying npu. pid = %d", pid);
        is_white_proc_flag = dcmi_check_is_in_white_proc(proc_info, pid);
        if (is_white_proc_flag == TRUE) {
            info->pid[info->pid_cnt] = pid;
            info->state[info->pid_cnt] = PROC_STATE_ALIVE;
            info->pid_cnt++;
        }
    }

    return DCMI_OK;
}

int dcmi_get_current_card_proc(WHITE_PROC_INFO proc_info, int card_id, int chip_count, OCCUPIED_PROC_INFO *info)
{
    int ret;
    int chip_index;

    for (chip_index = 0; chip_index < chip_count; chip_index++) {
        ret = dcmi_get_current_device_proc(proc_info, card_id, chip_index, info);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "dcmi_get_current_device_proc failed. err is %d", ret);
            return ret;
        }
    }

    return DCMI_OK;
}

int dcmi_kill_occupy_npu_proc(WHITE_PROC_INFO proc_info)
{
    int ret;
    int card_id;
    int chip_count = 0;
    int mcu_id;
    int cpu_id;
    int card_index;
    int card_num;
    int card_id_list[MAX_CARD_NUM] = {0};
    OCCUPIED_PROC_INFO info = {0};
    // 获取当前所有卡的信息和die数量
    ret = dcmi_get_card_list(&card_num, card_id_list, MAX_CARD_NUM);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_get_card_list failed, err is %d.", ret);
        return ret;
    }

    for (card_index = 0; card_index < card_num; card_index++) {
        card_id = card_id_list[card_index];
        ret = dcmi_get_device_id_in_card(card_id, &chip_count, &mcu_id, &cpu_id);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "dcmi_get_device_id_in_card failed. err is %d", ret);
            return ret;
        }
        ret = dcmi_get_current_card_proc(proc_info, card_id, chip_count, &info);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "dcmi_get_current_card_proc failed. err is %d", ret);
            return ret;
        }
    }

    if (info.pid_cnt == 0) {
        gplog(LOG_INFO, "no process need kill");
    }

    ret = dcmi_kill_all_occupy_npu_proc(&info);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_kill_all_occupy_npu_proc failed. err is %d", ret);
        return ret;
    }

    return DCMI_OK;
}

int dcmi_clear_running_proc()
{
    int ret;
    WHITE_PROC_INFO proc_info = {0};

    ret = dcmi_get_white_process_info(&proc_info);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_get_white_process_info failed. ret = %d.", ret);
        return ret;
    }

    ret = dcmi_kill_occupy_npu_proc(proc_info);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_kill_occupy_npu_proc failed. ret = %d.", ret);
        return ret;
    }
    return DCMI_OK;
}

int dcmi_reset_brother_card(int card_id, int brother_card_id)
{
    int ret;
    int master_logic_id, slaver_logic_id, brother_master_logic_id, brother_slave_logic_id;

    ret = dcmi_get_device_logic_id(&master_logic_id, card_id, 0);
    ret |= dcmi_get_device_logic_id(&slaver_logic_id, card_id, 1);
    if (brother_card_id != -1) {
        ret |= dcmi_get_device_logic_id(&brother_master_logic_id, brother_card_id, 0);
        ret |= dcmi_get_device_logic_id(&brother_slave_logic_id, brother_card_id, 1);
    }
    if (ret != 0) {
        gplog(LOG_ERR, "get_logicid failed. err is %d. card_id=%d, brother_card_id=%d", ret, card_id, brother_card_id);
        return DCMI_ERR_CODE_INNER_ERR;
    }

    /* 依次判断4个device是否可以复位 */
    ret = dcmi_pre_reset_brother_card_set_flag(master_logic_id, slaver_logic_id, brother_master_logic_id,
                                               brother_slave_logic_id, brother_card_id);
    if (ret != DCMI_OK) {
        return ret;
    }

    dcmi_npu_msn_env_clean(card_id);
    (void)dsmi_hot_reset_atomic(master_logic_id, DSMI_SUBCMD_HOTRESET_UNBIND);
    (void)dsmi_hot_reset_atomic(slaver_logic_id, DSMI_SUBCMD_HOTRESET_UNBIND);
    if (brother_card_id != -1) {
        dcmi_npu_msn_env_clean(brother_card_id);
        (void)dsmi_hot_reset_atomic(brother_master_logic_id, DSMI_SUBCMD_HOTRESET_UNBIND);
        (void)dsmi_hot_reset_atomic(brother_slave_logic_id, DSMI_SUBCMD_HOTRESET_UNBIND);
    }
    (void)dsmi_hot_reset_atomic(slaver_logic_id, DSMI_SUBCMD_HOTRESET_REMOVE);
    if (brother_card_id != -1) {
        (void)dsmi_hot_reset_atomic(brother_slave_logic_id, DSMI_SUBCMD_HOTRESET_REMOVE);
    }
    (void)dsmi_hot_reset_atomic(master_logic_id, DSMI_SUBCMD_HOTRESET_RESET);

    if (brother_card_id != -1) {
        (void)dsmi_hot_reset_atomic(brother_master_logic_id, DSMI_SUBCMD_HOTRESET_RESET);
    }
    /* 兄弟卡复位多增加2秒 */
    sleep(2);
    (void)dsmi_hot_reset_atomic(master_logic_id, DSMI_SUBCMD_HOTRESET_REMOVE);
    if (brother_card_id != -1) {
        (void)dsmi_hot_reset_atomic(brother_master_logic_id, DSMI_SUBCMD_HOTRESET_REMOVE);
    }

    (void)dsmi_hot_reset_atomic(slaver_logic_id, DSMI_SUBCMD_HOTRESET_RESCAN);
    (void)dsmi_hot_reset_atomic(master_logic_id, DSMI_SUBCMD_HOTRESET_RESCAN);
    if (brother_card_id != -1) {
        (void)dsmi_hot_reset_atomic(brother_slave_logic_id, DSMI_SUBCMD_HOTRESET_RESCAN);
        (void)dsmi_hot_reset_atomic(brother_master_logic_id, DSMI_SUBCMD_HOTRESET_RESCAN);
    }
    return 0;
}

STATIC int hccs_reset_all()
{
    int ret;
    // -1表示 关闭所有msn日志传输进程
    dcmi_npu_msn_env_clean(-1);
    ret = dcmi_set_all_npu_hot_reset();
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Reset all device failed. err is %d.", ret);
        return ret;
    }
    return DCMI_OK;
}

STATIC int dcmi_get_hccs_status_inband(int card_id, int device_id, int *hccs_status)
{
    int ret;

    if (hccs_status == NULL) {
        gplog(LOG_ERR, "Input para error.");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (card_id == ALL_DEVICE_RESET_CARD_ID) {
        if (device_id < 0 || device_id > DCMI_DEVICE_MAX_NUM) {
            gplog(LOG_ERR, "This device_id is not supported in this scenario.");
            return DCMI_ERR_CODE_INVALID_PARAMETER;
        }

        if (!(dcmi_get_support_feature_map()->supports_hccs_inband &&
              (dcmi_is_in_phy_machine_root() || dcmi_check_run_in_privileged_docker()))) {
            gplog(LOG_ERR, "This card_id is not supported in this scenario.");
            return DCMI_ERR_CODE_INVALID_PARAMETER;
        }
        *hccs_status = HCCS_ON;
        return DCMI_OK;
    }

    if (dcmi_board_chip_type_is_ascend_910b()) {
        ret = dcmi_get_hccs_status(card_id, device_id, hccs_status);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "Get hccs status fail. err is %d.", ret);
            return ret;
        }
    } else if (dcmi_board_chip_type_is_ascend_910_93()) {
        // 910_93不支持虚拟机内热复位
        if (!dcmi_is_in_phy_machine() && !dcmi_check_run_in_privileged_docker()) {
            gplog(LOG_OP, "VMs or dockers users are not support in-band reset.");
            return DCMI_ERR_CODE_NOT_SUPPORT;
        }
        *hccs_status = HCCS_OFF;
    }

    return DCMI_OK;
}

int dcmi_set_npu_device_reset_inband(int card_id, int device_id)
{
    int ret, device_logic_id = 0, brother_card_id = 0, hccs_status = HCCS_OFF;

    if (dcmi_board_type_is_card() != TRUE && dcmi_board_type_is_server() != TRUE &&
        dcmi_board_type_is_model() != TRUE) {
        gplog(LOG_OP, "The device does not support in-band reset. card_id=%d device_id=%d", card_id, device_id);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    ret = dcmi_get_hccs_status_inband(card_id, device_id, &hccs_status);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_get_hccs_status_inband failed. err is %d.", ret);
        return ret;
    }

    if (card_id != ALL_DEVICE_RESET_CARD_ID) {
        ret = dcmi_get_common_device_logic_id(&device_logic_id, card_id, device_id);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_get_common_device_logic_id failed. (ret=%d)", ret);
            return ret;
        }
    }

    /* hccs互联，走全片复位 */
    if (hccs_status == HCCS_ON) {
        return hccs_reset_all();
    }

    if (dcmi_need_clear_running_proc()) {
        ret = dcmi_clear_running_proc();
        if (ret != 0) {
            gplog(LOG_ERR, "call dcmi_clear_running_proc failed, card_id=%d. err is %d.", card_id, ret);
            return ret;
        }
    }

    if (dcmi_board_chip_type_is_ascend_910_93()) {
        ret = dcmi_get_netdev_brother_device(card_id, device_id, &brother_card_id);
        if (ret != 0) {
            gplog(LOG_ERR, "get_net_dev_brother_device failed. err is %d.", ret);
            return ret;
        }
        return dcmi_reset_brother_card(card_id, brother_card_id);
    }
    dcmi_npu_msn_env_clean(card_id);

    ret = dcmi_call_dsmi_hot_reset(device_logic_id);
    if (ret == DCMI_OK) {
        gplog(LOG_OP, "Resetting npu successfully by inband. card_id=%d, device_id=%d.", card_id, device_id);
    }

    return ret;
}

int dcmi_get_npu_device_outband_id(int card_id, int device_id, int *outband_id)
{
    int chip_slot = 0;
    int ret;
    int dmpa_outband_id_table[MAX_DEVICE_IN_ALL_TYPE_CAR] = {0, 2, 1, 3, 0};
    int dmpb_outband_id_table[MAX_DEVICE_IN_ALL_TYPE_CAR] = {3, 2, 1, 0, 0};

    switch (dcmi_get_board_id_inner()) {
        case DCMI_310_CARD_B_BOARD_ID:
        case DCMI_310_CARD_C_BOARD_ID:
        case DCMI_310_CARD_D_BOARD_ID:
            ret = dcmi_get_device_chip_slot(card_id, device_id, &chip_slot);
            if (ret != DCMI_OK) {
                gplog(LOG_ERR, "call dcmi_get_chip_slot failed. err is %d.", ret);
                return ret;
            }

            if ((chip_slot < 0) || (chip_slot >= MAX_DEVICE_NUM_IN_CARD)) {
                gplog(LOG_ERR, "card(%d) device(%d) get invalid slot id(%d).", card_id, device_id, chip_slot);
                return DCMI_ERR_CODE_INNER_ERR;
            }

            *outband_id = dmpa_outband_id_table[chip_slot];
            break;
        case DCMI_310_CARD_DMPB_BOARD_ID:
            ret = dcmi_get_device_chip_slot(card_id, device_id, &chip_slot);
            if (ret != DCMI_OK) {
                gplog(LOG_ERR, "call dcmi_get_chip_slot failed. err is %d.", ret);
                return ret;
            }

            if (chip_slot >= MAX_DEVICE_NUM_IN_CARD) {
                gplog(LOG_ERR, "card(%d) device(%d) get invalid slot id(%d).", card_id, device_id, chip_slot);
                return DCMI_ERR_CODE_INNER_ERR;
            }

            *outband_id = dmpb_outband_id_table[chip_slot];
            break;

        default:
            /* 其他默认的保持device id，但是后续新单板建议在带外MCU侧就使用slot ID */
            *outband_id = device_id;
            break;
    }

    return DCMI_OK;
}

static int dcmi_set_npu_device_reset(int card_id, int device_id, int outband_id, int pcie_slot_id)
{
    unsigned char reset_state = 0x01; /* 默认是复位失败 */
    int retry_times;
    int set_ret;
    int get_ret = 0;
    unsigned int device_phy_id = 0;
    struct dcmi_card_info *card_info = NULL;
    int ret;

    if (dcmi_board_chip_type_is_ascend_950_pod() || dcmi_board_chip_type_is_ascend_950_server()) {
        ret = dcmi_get_card_info(card_id, &card_info);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_get_card_info failed, id=%d. err is %d.", card_id, ret);
            return ret;
        }
        ret = dsmi_get_phyid_from_logicid(card_info->device_info[device_id].logic_id, &device_phy_id);
        if (ret != DSMI_OK) {
            gplog(LOG_ERR, "call dsmi_get_phyid_from_logicid failed. err is %d.", ret);
            return dcmi_convert_error_code(ret);
        }
    }

    for (retry_times = 0; retry_times < MAX_RETRY_CNT; retry_times++) {
        if (dcmi_board_chip_type_is_ascend_950()) {
            // A5仅支持查询复位请求的发送结果，不支持查询复位状态
            set_ret = dcmi_ipmi_reset_npu_950(device_phy_id);
        } else {
            set_ret = dcmi_ipmi_reset_npu(pcie_slot_id, outband_id);
        }

        if (set_ret == DCMI_OK && dcmi_board_chip_type_is_ascend_950()) {
            get_ret = DCMI_OK;
            break;
        }

        if (set_ret == DCMI_OK && !dcmi_board_chip_type_is_ascend_950()) {
            get_ret = dcmi_ipmi_get_npu_reset_state(pcie_slot_id, outband_id, &reset_state);
            if (get_ret == DCMI_OK && reset_state == BMC_RESET_CHIP_SUCCESS) {
                break;
            }
        }

        gplog(LOG_INFO, "ipmi reset retry. card_id=%d, device_id=%d, set_ret=%d, get_ret=%d, reset_state=%u", card_id,
              device_id, set_ret, get_ret, reset_state);
        sleep(DCMI_RESET_MIN_DELAY); // 频繁复位会导致概率丢芯片
    }

    if (retry_times == MAX_RETRY_CNT) {
        gplog(LOG_ERR, "ipmi reset failed. card_id=%d, device_id=%d, set_ret=%d, get_ret=%d, reset_state=%d", card_id,
              device_id, set_ret, get_ret, reset_state);
        return DCMI_ERR_CODE_INNER_ERR;
    }
    return DCMI_OK;
}

int dcmi_set_npu_device_reset_910_93(int card_id)
{
    unsigned char reset_state = 0x01; /* 默认是复位失败 */
    int retry_times;
    int set_ret;
    for (retry_times = 0; retry_times < MAX_RETRY_CNT; retry_times++) {
        set_ret = dcmi_ipmi_reset_npu_910_93(card_id);
        if (set_ret == DCMI_OK) {
            break;
        }

        gplog(LOG_ERR, "ipmi reset failed. card_id=%d, set_ret=%d, reset_state=%d", card_id, set_ret, reset_state);
        sleep(DCMI_RESET_MIN_DELAY); // 频繁复位会导致概率丢芯片
    }

    if (retry_times == MAX_RETRY_CNT) {
        gplog(LOG_ERR, "ipmi reset failed. card_id=%d, set_ret=%d, reset_state=%d", card_id, set_ret, reset_state);
        return DCMI_ERR_CODE_INNER_ERR;
    }
    return DCMI_OK;
}

int dcmi_set_double_npu_device_reset(int card_id)
{
    int brother_card_id = -1;
    int ret;

    dcmi_npu_msn_env_clean(card_id);
    ret = dcmi_set_npu_device_reset_910_93(card_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_set_npu_device_reset_910_93 failed, card_id=%d. err is %d.", card_id, ret);
        return ret;
    }

    dcmi_get_brother_card_id(card_id, &brother_card_id);

    if (brother_card_id != -1) {
        dcmi_npu_msn_env_clean(brother_card_id);
        ret = dcmi_set_npu_device_reset_910_93(brother_card_id);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_set_npu_device_reset_910_93 failed, card_id=%d. err is %d.", brother_card_id,
                  ret);
            return ret;
        }
        gplog(LOG_OP, "call dcmi_set_npu_device_reset_910_93 success, card_id=%d.", brother_card_id);
    }

    if (ret == DCMI_OK) {
        sleep(RESET_WAIT_SECOND); // 带外热复位后需等待npu建链
    }

    return ret;
}

STATIC bool dcmi_support_outband_reset(unsigned int main_board_id)
{
    if ((dcmi_board_type_is_card() != TRUE || dcmi_board_chip_type_is_ascend_950() == TRUE) &&
        !dcmi_mainboard_is_arm_910_93(main_board_id) && !dcmi_board_chip_type_is_ascend_950_pod() &&
        !dcmi_board_chip_type_is_ascend_950_server()) {
        return FALSE;
    }
    return TRUE;
}

int dcmi_set_npu_device_reset_outband(int card_id, int device_id)
{
#ifdef _WIN32
    return DCMI_ERR_CODE_NOT_SUPPORT;
#else
    int ret, pcie_slot_id;
    int outband_id = device_id;
    unsigned int main_board_id = 0;

    main_board_id = dcmi_get_maindboard_id_inner();
    /* 临时新增拦截A5标卡带外复位不支持 */
    if (!dcmi_support_outband_reset(main_board_id)) {
        gplog(LOG_OP, "The device does not support outband reset. card_id=%d, device_id=%d, main_board_id=%u", card_id,
              device_id, main_board_id);
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    // 复位芯片,这里返回值只是表示BMC收到命令，并不代表动作执行成功
    if (dcmi_mainboard_is_arm_910_93(main_board_id)) {
        ret = dcmi_set_double_npu_device_reset(card_id);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "Call dcmi_set_double_npu_device_reset failed. err is %d.", ret);
            return ret;
        }
        return ret;
    }

    if (dcmi_board_chip_type_is_ascend_310()) {
        ret = dcmi_get_npu_device_outband_id(card_id, device_id, &outband_id);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "Call dcmi_get_device_outband_id failed. err is %d.", ret);
            return ret;
        }
    }
    // 获取pcie卡的槽位号
    ret = dcmi_get_pcie_slot(card_id, &pcie_slot_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Call dcmi_get_pcie_slot failed. err is %d.", ret);
        return ret;
    }

    dcmi_npu_msn_env_clean(card_id);
    ret = dcmi_set_npu_device_reset(card_id, device_id, outband_id, pcie_slot_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Call dcmi_set_npu_device_reset failed. err is %d.", ret);
        return ret;
    }

    gplog(LOG_INFO, "call dcmi_reset_device OK.card=%d chip=%d.", card_id, device_id);
    return DCMI_OK;
#endif
}