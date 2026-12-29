/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <unistd.h>
#include "ds_net.h"
#include "securec.h"
#include "user_log.h"
#include "dms_user_interface.h"
#include "ascend_hal.h"
#include "hccn_comm.h"
#include "tool.h"

// mode的值已在tool层中校验过
int dsmi_set_optical_loopback(int logic_id, int port_id, int mode, int is_write)
{
    struct ds_trans_data trans_data = {0};
    int ret;
    unsigned int size_out = 0;
    int cmd = mode;

    if ((logic_id > DS_MAX_LOGIC_ID) || (logic_id < 0) || (port_id > MAX_PORT_ID) || (port_id < 0)) {
        roce_err("Logic id or port id is invalid. (logic_id=%d; port_id=%d)", logic_id, port_id);
        return -EINVAL;
    }

    cmd += (is_write ? 0x100 : 0); // cmd的第九位标记读写

    // 权限校验
    ret = hccn_check_usr_identify();
    if (ret) {
        roce_err("Check usr identify failed. (ret=%d; logic_id=%d)", ret, logic_id);
        return ret;
    }

    DSMI_SET_TRANS_DATA(trans_data, DS_SET_OPTICAL_LOOPBACK, (char *)&cmd, sizeof(cmd), NULL, &size_out);
    ret = dsmi_network_transmission_channel(logic_id, &trans_data);
    if (ret) {
        roce_err("Dsmi set optical loopback mode %d failed. (ret=%d; logic_id=%d)", mode, ret, logic_id);
        return ret;
    }

    if ((trans_data.result != 0) && (trans_data.result != DSMI_OPTICAL_LOOPBACK_RUNNING)) {
        roce_err("Dsmi set optical loopback mode %d failed. (result=%d; logic_id=%d)", mode, trans_data.result,
                 logic_id);
    }

    return trans_data.result;
}

int dsmi_get_mac_type(int logic_id, int port_id, unsigned int *mac_type)
{
    unsigned int size_out = sizeof(struct ds_mac_type);
    struct ds_mac_type mac_type_data = {0};
    struct ds_trans_data trans_data = {0};
    int ret;

    if (logic_id > DS_MAX_LOGIC_ID || logic_id < 0) {
        roce_err("Logic id is invalid! expect [0]-[%d]. (logic_id=%d)", DS_MAX_LOGIC_ID, logic_id);
        return -EINVAL;
    }
    if (port_id < 0 || port_id > MAX_PORT_ID) {
        roce_err("Port id is invalid! expect [0]-[%d]. (port_id=%d)", MAX_PORT_ID, port_id);
        return -EINVAL;
    }

    DSMI_CHECK_PTR_VALID_RETURN_VAL(mac_type, -EINVAL);

    DSMI_SET_TRANS_DATA(trans_data, DS_GET_MAC_TYPE, NULL, 0, (char *)&mac_type_data, &size_out);
    ret = dsmi_network_transmission_channel(logic_id, &trans_data);
    if (ret) {
        roce_err("Dsmi get mac type fail. (ret=%d; logic_id=%d; port_id=%d)", ret, logic_id, port_id);
        return ret;
    }

    if (trans_data.result != 0) {
        roce_err("Dsmi get mac type fail (result=%d; logic_id=%d; port_id=%d)", trans_data.result, logic_id, port_id);
    } else {
        *mac_type = mac_type_data.mac_type;
    }

    return trans_data.result;
}

int dsmi_set_tls_machine_type(int logic_id, struct tls_enable_info *enable_info)
{
    long int val;
    int ret;

    ret = halGetDeviceInfo(logic_id, MODULE_TYPE_SYSTEM, INFO_TYPE_RUN_MACH, &val);
    if (ret != 0) {
        roce_err("HalGetDeviceInfo failed. (ret=%d; logic_id=%d)", ret, logic_id);
        return ret;
    }
    enable_info->machine_type = (int)val;
    return 0;
}

bool is_ATLAS_900_A3_SUPERPOD(unsigned int mainboard_id)
{
    if (mainboard_id == ATLAS_900_A3_MAINBOARD_ID_1 || mainboard_id == ATLAS_900_A3_MAINBOARD_ID_2 ||
        mainboard_id == ATLAS_900_A3_MAINBOARD_A_X || mainboard_id == ATLAS_900_A3_MAINBOARD_A_K) {
        roce_info("Detect Atlas_900_a3_superpod success.(mainboard_id=%u)", mainboard_id);
        return true;
    }
    return false;
}

bool is_ATLAS_9000_A3_SUPERPOD(unsigned int mainboard_id)
{
    if (mainboard_id == ATLAS_9000_A3_MAINBOARD_ID || mainboard_id == ATLAS_9000_A3_MAINBOARD_ID_2) {
        roce_info("Detect Atlas_9000_a3_superpod success.(mainboard_id=%u)", mainboard_id);
        return true;
    }
    return false;
}

int dsmi_get_tls_ca_cfg(int logic_id, int port_id, struct tls_ca_new_certs *ca_cert_info, unsigned int num)
{
    int ret;
    struct ds_trans_data trans_data = {0};
    unsigned int size;

    if ((logic_id > DS_MAX_LOGIC_ID) || (logic_id < 0) || (port_id > MAX_PORT_ID) || (port_id < 0)) {
        roce_err("GET tls ca, param is invalid. (logic_id=%d, port_id=%d)", logic_id, port_id);
        return -EINVAL;
    }

    size = sizeof(struct tls_ca_new_certs) * num;
    DSMI_SET_TRANS_DATA(trans_data, DS_GET_TLS_CA_CFG, NULL, 0, (char *)ca_cert_info, &size);

    ret = dsmi_network_transmission_channel(logic_id, &trans_data);
    if (ret != 0) {
        roce_err("dsmi get tls ca cfg fail. (ret=%d, logic_id=%d)", ret, logic_id);
        return ret;
    }

    if (trans_data.result != 0 && trans_data.result != (-ENOENT)) {
        roce_err("dsmi get tls ca cfg failed. (result=%d, logic_id=%d, port=%d)", trans_data.result, logic_id, port_id);
    }

    return trans_data.result;
}

int dsmi_set_tls_ca_cfg(int logic_id, int port_id, struct tls_ca_new_certs *ca_cert_info, unsigned int num)
{
    int ret;
    struct ds_trans_data trans_data = {0};
    unsigned int size;

    if ((logic_id > DS_MAX_LOGIC_ID) || (logic_id < 0) || (port_id > MAX_PORT_ID) || (port_id < 0)) {
        roce_err("SET tls ca, param is invalid. (logic_id=%d, port_id=%d)", logic_id, port_id);
        return -EINVAL;
    }

    size = 0;
    DSMI_SET_TRANS_DATA(trans_data, DS_SET_TLS_CA_CFG, (char *)ca_cert_info, sizeof(struct tls_ca_new_certs) * num,
                        NULL, &size);

    ret = dsmi_network_transmission_channel(logic_id, &trans_data);
    if (ret != 0) {
        roce_err("dsmi set tls ca cfg fail. (ret=%d, logic_id=%d)", ret, logic_id);
        return ret;
    }

    if (trans_data.result != 0 && trans_data.result != (-ENOENT)) {
        roce_err("dsmi set tls ca cfg failed. (result=%d, logic_id=%d, port=%d)", trans_data.result, logic_id, port_id);
    }

    return trans_data.result;
}

int dsmi_clear_tls_ca_cfg(int logic_id, unsigned int save_mode)
{
    int ret;
    struct ds_trans_data trans_data = {0};
    unsigned int size;

    if ((logic_id > DS_MAX_LOGIC_ID) || (logic_id < 0)) {
        roce_err("Logic id is invalid. (logic_id=%d)", logic_id);
        return -EINVAL;
    }

    size = 0;
    DSMI_SET_TRANS_DATA(trans_data, DS_CLEAR_TLS_CA_CFG, (char *)&save_mode, sizeof(unsigned int), NULL, &size);

    ret = dsmi_network_transmission_channel(logic_id, &trans_data);
    if (ret != 0) {
        roce_err("dsmi clear tls ca cfg fail. (ret=%d, logic_id=%d)", ret, logic_id);
        return ret;
    }

    if (trans_data.result != 0 && trans_data.result != (-ENOENT)) {
        roce_err("dsmi clear tls ca cfg failed. (result=%d, logic_id=%d)", trans_data.result, logic_id);
    }

    return trans_data.result;
}

int dsmi_get_port_shaping(int logic_id, unsigned int port_id, struct dsmi_shaping_info *shaping_info)
{
    int ret;
    struct ds_trans_data trans_data = {0};
    unsigned int size;

    if ((logic_id > DS_MAX_LOGIC_ID) || (logic_id < 0) || (port_id > MAX_PORT_ID) || (port_id < 0)) {
        roce_err("Logic id or port id is invalid. (logic_id:%d; port_id:%d)", logic_id, port_id);
        return -EINVAL;
    }
    DSMI_CHECK_PTR_VALID_RETURN_VAL(shaping_info, -EINVAL);

    size = sizeof(struct dsmi_shaping_info);
    DSMI_SET_TRANS_DATA(trans_data, DS_GET_TM_SHAPING_PORT, (char *)&port_id, sizeof(port_id), (char *)shaping_info,
                        &size);

    ret = dsmi_network_transmission_channel(logic_id, &trans_data);
    if (ret) {
        roce_err("dsmi shaping port get fail fail ret[%d] logic_id[%d] port_id[%u]", ret, logic_id, port_id);
        return ret;
    }

    if (trans_data.result != 0) {
        roce_err("dsmi shaping port get fail result[%d] logic_id[%d] port_id[%u]", trans_data.result, logic_id,
                 port_id);
    }

    return trans_data.result;
}
