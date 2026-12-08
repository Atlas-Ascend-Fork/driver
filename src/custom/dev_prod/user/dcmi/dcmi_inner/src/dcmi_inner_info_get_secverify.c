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
#include <stddef.h>
#include <stdbool.h>
#include "securec.h"
#include "dsmi_common_interface.h"
#include "dcmi_fault_manage_intf.h"
#include "dcmi_log.h"
#include "dcmi_common.h"
#include "dcmi_product_judge.h"
#include "dcmi_environment_judge.h"
#include "dcmi_basic_info_intf.h"
#include "dcmi_inner_info_get.h"
#include "dcmi_support_feature_map.h"
#include "dcmi_attribute_set.h"

int dcmi_get_custom_op_secverify_enable(int card_id, int device_id, unsigned char *enable)
{
    int ret;
    int device_logic_id = card_id;
    enum dcmi_unit_type device_type = NPU_TYPE;
    // 仅支持物理机root + 虚机的root + 特权容器root
    if (!(dcmi_is_in_phy_machine_root() || dcmi_is_in_vm_root() || dcmi_is_in_privileged_docker_root())) {
        return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
    }

    if (card_id < 0) {
        gplog(LOG_ERR, "input para is invalid. card_id=%d\n", card_id);
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (enable == NULL) {
        gplog(LOG_ERR, "enable pointer is NULL.\n");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (!dcmi_get_support_feature_map()->supports_custom_op_secverify) {
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    if (dcmi_get_attribute_set()->dcmi_version == DCMI_V2) {
        ret = dcmiv2_get_device_type(device_logic_id, &device_type);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmiv2_get_device_type failed. err is %d.", ret);
            return ret;
        }
    } else {
        ret = dcmi_get_device_logic_id_and_type(card_id, device_id, &device_type, &device_logic_id);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_get_device_logic_id_and_type failed, err is %d.", ret);
            return ret;
        }
    }

    // chip为mcu时不涉及查询enable
    if (device_type != NPU_TYPE) {
        *enable = 0;
        return DCMI_OK;
    }

    ret = dsmi_get_user_config(device_logic_id, "sign_auth_enable", sizeof(unsigned char), enable);
    if (ret != DSMI_OK) {
        gplog(LOG_ERR, "call dsmi_get_custom_op_secverify_enable failed. err is %d\n", ret);
        return dcmi_convert_error_code(ret);
    }

    return DCMI_OK;
}

int dcmi_get_custom_op_secverify_cert(int card_id, int device_id, void *buf, unsigned int *size)
{
    int ret;
    int device_logic_id = 0;
    unsigned int certs_size = CUSTOM_OP_SECVERIFY_CERT_CHAIN_SIZE_MAX;
    char *certs_chain_data = NULL;
    char *cert_head = NULL;

    if (buf == NULL || size == NULL) {
        gplog(LOG_ERR, "input para buf is NULL or para size is NULL.");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    ret = dcmi_get_device_logic_id(&device_logic_id, card_id, device_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_get_device_logic_id failed. err is %d.", ret);
        return ret;
    }

    certs_chain_data = (char *)calloc(CUSTOM_OP_SECVERIFY_CERT_CHAIN_SIZE_MAX, sizeof(char));
    if (certs_chain_data == NULL) {
        gplog(LOG_ERR, "The certs_chain_data calloc failed.");
        return DCMI_ERR_CODE_MEM_OPERATE_FAIL;
    }

    ret = dsmi_get_device_info(device_logic_id, DSMI_MAIN_CMD_SEC, DSMI_SEC_SUB_CMD_CUST_SIGN_USER_CERT,
                               certs_chain_data, &certs_size);
    if (ret != DSMI_OK) {
        gplog(LOG_ERR, "call dsmi_get_device_info failed. err is %d.", ret);
        goto OUT;
    }

    cert_head = certs_chain_data;
    while ((cert_head = strstr(cert_head, CERT_SPLIT_NAME))) {
        (*size) += sizeof(struct cert_show_info);
        cert_head += 1;
    }
    ret = dsmi_get_custom_op_secverify_cert_show_info(device_logic_id, certs_chain_data, certs_size, buf, *size);
    if (ret != DSMI_OK) {
        gplog(LOG_ERR, "dsmi_get_custom_op_secverify_cert_show_info failed. err is %d.", ret);
        goto OUT;
    }
OUT:
    free(certs_chain_data);
    return dcmi_convert_error_code(ret);
}

int dcmi_get_custom_op_secverify_mode(int card_id, int device_id, unsigned int *mode)
{
    int ret;
    int device_logic_id = card_id;
    unsigned int mode_size = sizeof(unsigned int);

    // 不支持算力切分场景
    if (dcmi_check_vnpu_in_docker_or_virtual(card_id)) {
        gplog(LOG_OP, "This environment does not support get custom op secverify enable info.");
        return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
    }

    if (card_id < 0) {
        gplog(LOG_ERR, "input para is invalid. card_id=%d\n", card_id);
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (mode == NULL) {
        gplog(LOG_ERR, "mode pointer is NULL.\n");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (!dcmi_get_support_feature_map()->supports_custom_op_secverify) {
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }

    if (dcmi_get_attribute_set()->dcmi_version == DCMI_V2) {
        device_logic_id = card_id;
    } else {
        ret = dcmi_get_device_logic_id(&device_logic_id, card_id, device_id);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "call dcmi_get_device_logic_id failed. err is %d.", ret);
            return ret;
        }
    }

    ret = dsmi_get_device_info(device_logic_id, (DSMI_MAIN_CMD)DCMI_MAIN_CMD_SEC, DCMI_SEC_SUB_CMD_CUST_SIGN_FLAG, mode,
                               &mode_size);
    if (ret != DSMI_OK) {
        gplog(LOG_ERR, "call dsmi_get_device_info failed. err is %d\n", ret);
        return dcmi_convert_error_code(ret);
    }

    return DCMI_OK;
}
