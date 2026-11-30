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
#include <time.h>
#include <stdbool.h>
#include <errno.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#ifndef _WIN32
#include <unistd.h>
#include <sys/mman.h>
#endif
#include "securec.h"
#include "dsmi_common_interface.h"
#include "dsmi_common_interface_custom.h"

#ifndef _WIN32
#include "ascend_hal.h"
#endif
#include "dcmi_fault_manage_intf.h"
#include "dcmi_log.h"
#include "dcmi_inner_info_get.h"
#include "dcmi_mcu_intf.h"
#include "dcmi_init_basic.h"
#include "dcmi_environment_judge.h"
#include "dcmi_npu_link_intf.h"
#include "dcmi_virtual_intf.h"
#include "dcmi_basic_info_intf.h"
#include "dcmi_attribute_set.h"
#include "dcmi_symbol_control.h"
#include "dcmi_product_judge.h"

/*
 * NPU SERDES A5 主板白名单
 * 定义在 .c 文件中，避免头文件中的 multiple definition 问题
 */
const unsigned int g_serdes_a5_mainboard_whitelist[WHITELIST_MAX] = {
    DCMI_A_X_950_UBX_MAIN_BOARD_ID, DCMI_A_X_950_TX_MAIN_BOARD_ID, DCMI_A_X_950_DY_MAIN_BOARD_ID,
    DCMI_A_K_950_PC16_1825_EXP_MAIN_BOARD_ID, DCMI_A_K_950_PC16_NON_1825_EXP_MAIN_BOARD_ID};

/*
 * NPU SERDES 端口状态表 - 用board_id直接索引
 * 定义在 .c 文件中，避免头文件中的 multiple definition 问题
 */
const unsigned char g_npu_serdes_status_table[SERDES_STATUS_TABLE_SIZE][NPU_SERDES_PORT_NUM] = {
    [DCMI_A_X_950_UBX_MAIN_BOARD_ID] =
        {/* UBX */
         /* U-die 0 */
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_INVALID, NPU_SERDES_STATUS_INVALID,
         NPU_SERDES_STATUS_INVALID, NPU_SERDES_STATUS_INVALID, NPU_SERDES_STATUS_INVALID, NPU_SERDES_STATUS_INVALID,
         NPU_SERDES_STATUS_VALID,
         /* U-die 1 */
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_INVALID,
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_INVALID},
    [DCMI_A_X_950_TX_MAIN_BOARD_ID] =
        {/* 银河 */
         /* U-die 0 */
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_INVALID, NPU_SERDES_STATUS_INVALID, NPU_SERDES_STATUS_INVALID, NPU_SERDES_STATUS_INVALID,
         NPU_SERDES_STATUS_VALID,
         /* U-die 1 */
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_INVALID},
    [DCMI_A_X_950_DY_MAIN_BOARD_ID] =
        {/* 大禹 */
         /* U-die 0 */
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_INVALID,
         /* U-die 1 */
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_VALID},
    [DCMI_A_K_950_PC16_1825_EXP_MAIN_BOARD_ID] =
        {/* PC16 */
         /* U-die 0 */
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_VALID,
         /* U-die 1 */
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_INVALID},
    [DCMI_A_K_950_PC16_NON_1825_EXP_MAIN_BOARD_ID] =
        {/* PC16 */
         /* U-die 0 */
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_VALID,
         /* U-die 1 */
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID, NPU_SERDES_STATUS_VALID,
         NPU_SERDES_STATUS_INVALID}
    /* 可在此处添加更多型号的端口状态记录 */
};

const unsigned int g_mainboard_topo_table[][3] = {
    {DCMI_A_K_950_PC16_1825_EXP_MAIN_BOARD_ID, 8, 2},
    {DCMI_A5_POD_1D_MAIN_BOARD_ID, 2, 4},
    {DCMI_A5_POD_1D_MAIN_BOARD_ID, 4, 2},
    {DCMI_A_K_950_0_8_MAIN_BOARD_ID, 4, 2},
    {DCMI_A_K_950_0_0_MAIN_BOARD_ID, 4, 2},
};
const unsigned int g_mainboard_topo_table_size = sizeof(g_mainboard_topo_table) / sizeof(g_mainboard_topo_table[0]);

int dcmi_board_type_is_card(void)
{
    return (dcmi_get_board_type() == DCMI_BOARD_TYPE_CARD) ? TRUE : FALSE;
}

int dcmi_board_type_is_station(void)
{
    return (dcmi_get_board_type() == DCMI_BOARD_TYPE_MODEL) && (dcmi_get_sub_board_type() == DCMI_BOARD_TYPE_MODEL_SEI);
}

int dcmi_board_type_is_hilens(void)
{
    return (dcmi_get_board_type() == DCMI_BOARD_TYPE_MODEL) &&
           (dcmi_get_sub_board_type() == DCMI_BOARD_TYPE_MODEL_HILENS);
}

int dcmi_board_type_is_server(void)
{
    return (dcmi_get_board_type() == DCMI_BOARD_TYPE_SERVER) && (dcmi_get_sub_board_type() == DCMI_BOARD_TYPE_SERVER);
}

int dcmi_board_type_is_model(void)
{
    if ((dcmi_get_board_type() == DCMI_BOARD_TYPE_MODEL) && (dcmi_get_sub_board_type() == DCMI_BOARD_TYPE_MODEL)) {
        return TRUE;
    }
    return FALSE;
}

int dcmi_board_type_is_soc(void)
{
    if ((dcmi_get_board_type() == DCMI_BOARD_TYPE_SOC) && (dcmi_get_sub_board_type() == DCMI_BOARD_TYPE_SOC_BASE)) {
        return TRUE;
    }
    return FALSE;
}

int dcmi_board_type_is_soc_develop(void)
{
    if ((dcmi_get_board_type() == DCMI_BOARD_TYPE_SOC) && (dcmi_get_sub_board_type() == DCMI_BOARD_TYPE_SOC_DEVELOP)) {
        return TRUE;
    }
    return FALSE;
}

int dcmi_board_chip_type_is_ascend_310(void)
{
    return (dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D310) ? TRUE : FALSE;
}

int dcmi_board_chip_type_is_ascend_310p(void)
{
    return (dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D310P) ? TRUE : FALSE;
}

int dcmi_board_chip_type_is_ascend_310p_200i_pro(void)
{
    return ((dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D310P) &&
            (dcmi_get_board_id_inner() == DCMI_310P_1P_XP_BOARD_ID)) ?
               TRUE :
               FALSE;
}

int dcmi_board_chip_type_is_ascend_310b(void)
{
    return (dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D310B) ? TRUE : FALSE;
}

int dcmi_board_chip_type_is_ascend_910(void)
{
    return (dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D910) ? TRUE : FALSE;
}

int dcmi_board_chip_type_is_ascend_910b(void)
{
    return (dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D910B) ? TRUE : FALSE;
}

int dcmi_board_chip_type_is_ascend_910_93(void)
{
    return (dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D910_93) ? TRUE : FALSE;
}

int dcmi_board_chip_type_is_ascend_950(void)
{
    return (dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D950) ? TRUE : FALSE;
}

int dcmi_board_chip_type_is_ascend_950_card(void)
{
    return ((dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D950) && (dcmi_get_board_type() == DCMI_BOARD_TYPE_CARD)) ?
               TRUE :
               FALSE;
}

int dcmi_board_chip_type_is_ascend_950_pod(void)
{
    return ((dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D950) &&
            ((g_mainboard_info.mainboard_id >> DCMI_SHIFT_FIVE_BITS) & A5_MAINBOARD_ID_MASK) ==
                MAINBOARD_ID_HIGH_3BIT_POD) ?
               TRUE :
               FALSE;
}

// A+K
int dcmi_board_chip_type_is_ascend_950_server(void)
{
    unsigned int mainboard_id = dcmi_get_maindboard_id_inner();
    return ((dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D950) &&
            ((mainboard_id >> DCMI_SHIFT_FIVE_BITS) & A5_MAINBOARD_ID_MASK) == MAINBOARD_ID_HIGH_3BIT_A_K) ?
               TRUE :
               FALSE;
}

int dcmi_board_chip_type_is_ascend_950_a_x(void)
{
    unsigned int mainboard_id = dcmi_get_maindboard_id_inner();
    return ((dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D950) &&
            ((mainboard_id >> DCMI_SHIFT_FIVE_BITS) & A5_MAINBOARD_ID_MASK) == MAINBOARD_ID_HIGH_3BIT_A_X) ?
               TRUE :
               FALSE;
}

int dcmi_board_chip_type_is_ascend_910b_300i_a2(void)
{
    return ((dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D910B) &&
            ((dcmi_get_board_id_inner() == DCMI_A300I_A2_BIN2_BOARD_ID) ||
             (dcmi_get_board_id_inner() == DCMI_A300I_A2_BIN2_64G_BOARD_ID))) ?
               TRUE :
               FALSE;
}

int dcmi_board_chip_type_is_ascend_910b_200t_box_a2(void)
{
    return ((dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D910B) &&
            (dcmi_get_board_id_inner() >= DCMI_A200T_BOX_A1_BIN3_BOARD_ID) &&
            (dcmi_get_board_id_inner() <= DCMI_A200I_BOX_A1_BIN2X_1_BOARD_ID)) ?
               TRUE :
               FALSE;
}

int dcmi_board_chip_type_is_ascend_310p_300v(void)
{
    return ((dcmi_get_board_chip_type() == DCMI_CHIP_TYPE_D310P) &&
            (dcmi_get_board_id_inner() == DCMI_310P_1P_CARD_BOARD_ID_V3)) ?
               TRUE :
               FALSE;
}

int dcmi_board_type_is_a300i_duo(void)
{
    return (dcmi_get_product_type_inner() == DCMI_A300I_DUO) ? TRUE : FALSE;
}

int dcmi_board_type_is_310p_duo_chips(void)
{
    return (dcmi_get_product_type_inner() == DCMI_A300I_DUO || dcmi_get_product_type_inner() == DCMI_A300I_DUOA) ?
               TRUE :
               FALSE;
}

int dcmi_board_type_is_A500_A2(void)
{
    return (dcmi_get_product_type_inner() == DCMI_A500_A2) ? TRUE : FALSE;
}

int dcmi_310p_chip_is_ag(void)
{
    int i;
    enum dcmi_product_type ag_card_id_table[] = {
        DCMI_A300I_DUOA,
        DCMI_A800D_G1_CDLS,
        DCMI_A200I_SOC_A1,
    };

    for (i = 0; i < (int)(sizeof(ag_card_id_table) / sizeof(ag_card_id_table[0])); i++) {
        if (dcmi_get_product_type_inner() == ag_card_id_table[i]) {
            return TRUE;
        }
    }

    return FALSE;
}

// Atlas 300I DuoA卡从c83开始支持，因此不支持pkcs切换
DCMIDLL_HIDDEN int check_pkcs_support_product_type(void)
{
    switch (dcmi_get_product_type_inner()) {
        case DCMI_A300I_PRO:
        case DCMI_A300V_PRO:
        case DCMI_A300V:
        case DCMI_A300I_DUO:
            return TRUE;
        default:
            return FALSE;
    }
}

#ifdef ORIENT_CH
STATIC int dcmi_get_card_product_type_str(int card_id, int device_id, char *product_type_str, int max_len)
{
    struct dcmi_card_product_type_table card_product_type_table[] = {
        {DCMI_310P_1P_CARD_BOARD_ID, DCMI_A300I_PRO_MCU_BOARD_ID, "A300I Pro"},
        {DCMI_310P_1P_CARD_BOARD_ID_V2, DCMI_A300I_PRO_MCU_BOARD_ID, "A300I Pro"},
        {DCMI_310P_1P_CARD_BOARD_ID, DCMI_A300V_PRO_MCU_BOARD_ID, "A300V Pro"},
        {DCMI_310P_1P_CARD_BOARD_ID_V2, DCMI_A300V_PRO_MCU_BOARD_ID, "A300V Pro"},
        {DCMI_310P_1P_CARD_BOARD_ID_V3, DCMI_A300V_MCU_BOARD_ID, "A300V"},
        {DCMI_310P_2P_CARD_BOARD_ID, DCMI_A300I_DUO_MCU_BOARD_ID, "A300I Duo"},
        {DCMI_310P_2P_HP_CARD_BOARD_ID, DCMI_A300I_DUOA_MCU_BOARD_ID, "A300I DuoA"},
    };
    int ret;
    size_t index;
    size_t table_size;
    unsigned int mcu_board_id = 0;
    struct dcmi_board_info board_info = {0};
    ret = dcmi_get_device_board_info(card_id, device_id, &board_info);
    if ((ret != DCMI_OK) && (ret != DCMI_ERR_CODE_NOT_SUPPORT)) {
        gplog(LOG_ERR, "Failed to query board info of card %d.", card_id);
        return DCMI_ERR_CODE_INNER_ERR;
    }

    ret = dcmi_mcu_get_board_id(card_id, &mcu_board_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_mcu_get_board_id fail! ret = %d.", ret);
        return DCMI_ERR_CODE_INNER_ERR;
    }

    table_size = sizeof(card_product_type_table) / sizeof(card_product_type_table[0]);
    for (index = 0; index < table_size; index++) {
        if (board_info.board_id == card_product_type_table[index].npu_board_id &&
            mcu_board_id == card_product_type_table[index].mcu_board_id) {
            ret = strncpy_s(product_type_str, max_len, card_product_type_table[index].product_type_str,
                            strlen(card_product_type_table[index].product_type_str));
            if (ret != EOK) {
                return DCMI_ERR_CODE_SECURE_FUN_FAIL;
            }
            return DCMI_OK;
        }
    }
    return DCMI_ERR_CODE_INNER_ERR;
}
#else
STATIC int dcmi_get_card_product_type_str(int card_id, int device_id, char *product_type_str, int max_len)
{
    struct dcmi_card_product_type_table card_product_type_table[] = {
        {DCMI_310P_1P_CARD_BOARD_ID, DCMI_A300I_PRO_MCU_BOARD_ID, "Atlas 300I Pro"},
        {DCMI_310P_1P_CARD_BOARD_ID_V2, DCMI_A300I_PRO_MCU_BOARD_ID, "Atlas 300I Pro"},
        {DCMI_310P_1P_CARD_BOARD_ID, DCMI_A300V_PRO_MCU_BOARD_ID, "Atlas 300V Pro"},
        {DCMI_310P_1P_CARD_BOARD_ID_V2, DCMI_A300V_PRO_MCU_BOARD_ID, "Atlas 300V Pro"},
        {DCMI_310P_1P_CARD_BOARD_ID_V3, DCMI_A300V_MCU_BOARD_ID, "Atlas 300V"},
        {DCMI_310P_2P_CARD_BOARD_ID, DCMI_A300I_DUO_MCU_BOARD_ID, "Atlas 300I Duo"},
        {DCMI_310P_2P_HP_CARD_BOARD_ID, DCMI_A300I_DUOA_MCU_BOARD_ID, "Atlas 300I DuoA"},
    };
    int ret;
    size_t index;
    size_t table_size;
    unsigned int mcu_board_id = 0;
    struct dcmi_board_info board_info = {0};
    ret = dcmi_get_device_board_info(card_id, device_id, &board_info);
    if ((ret != DCMI_OK) && (ret != DCMI_ERR_CODE_NOT_SUPPORT)) {
        gplog(LOG_ERR, "Failed to query board info of card %d.", card_id);
        return DCMI_ERR_CODE_INNER_ERR;
    }

    ret = dcmi_mcu_get_board_id(card_id, &mcu_board_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_mcu_get_board_id fail! ret = %d.", ret);
        return DCMI_ERR_CODE_INNER_ERR;
    }

    table_size = sizeof(card_product_type_table) / sizeof(card_product_type_table[0]);
    for (index = 0; index < table_size; index++) {
        if (board_info.board_id == card_product_type_table[index].npu_board_id &&
            mcu_board_id == card_product_type_table[index].mcu_board_id) {
            ret = strncpy_s(product_type_str, max_len, card_product_type_table[index].product_type_str,
                            strlen(card_product_type_table[index].product_type_str));
            if (ret != EOK) {
                return DCMI_ERR_CODE_SECURE_FUN_FAIL;
            }
            return DCMI_OK;
        }
    }
    return DCMI_ERR_CODE_INNER_ERR;
}
#endif

#ifdef ORIENT_CH
int dcmi_get_product_type_str(int card_id, int device_id, char *product_type_str, int max_len)
{
    struct dcmi_product_type_table product_type_table[] = {
        {DCMI_A200_MODEL_3000, "A200 Model 3000"},
        {DCMI_A300I_MODEL_3000, "A300I Model 3000"},
        {DCMI_A300I_MODEL_3010, "A300I Model 3010"},
        {DCMI_A800D_G1, "A800D G1"},
        {DCMI_A800D_G1_CDLS, "A800D G1 CDLS"},
        {DCMI_A200I_SOC_A1, "A200I SoC A1"},
        {DCMI_A500_A2, "A500 A2"},
        {DCMI_A200_A2_MODEL, "A200I A2"},
        {DCMI_A900T_POD_A1, "A900T PoD A1"},
        {DCMI_A200T_BOX_A1, "A200T Box A1"},
        {DCMI_A300T_A1, "A300T A2"},
        {DCMI_A300I_A2, "A300I A2"},
        {DCMI_A900_A3_SUPERPOD, "A900 A3 SuperPoD"},
        {DCMI_A200I_PRO, "A200I Pro"},
    };
    int ret;
    size_t index, table_size;
    enum dcmi_product_type product_type = DCMI_PRODUCT_TYPE_INVALID;

    product_type = dcmi_get_product_type_inner();
    table_size = sizeof(product_type_table) / sizeof(product_type_table[0]);
    for (index = 0; index < table_size; index++) {
        if (product_type == product_type_table[index].product_type) {
            ret = strncpy_s(product_type_str, max_len, product_type_table[index].product_type_str,
                            strlen(product_type_table[index].product_type_str));
            if (ret != EOK) {
                return DCMI_ERR_CODE_SECURE_FUN_FAIL;
            }
            return DCMI_OK;
        }
    }
    return dcmi_get_card_product_type_str(card_id, device_id, product_type_str, max_len);
}
#else
int dcmi_get_product_type_str(int card_id, int device_id, char *product_type_str, int max_len)
{
    struct dcmi_product_type_table product_type_table[] = {
        {DCMI_A200_MODEL_3000, "Atlas 200 Model 3000"},
        {DCMI_A300I_MODEL_3000, "Atlas 300I Model 3000"},
        {DCMI_A300I_MODEL_3010, "Atlas 300I Model 3010"},
        {DCMI_A800D_G1, "Atlas 800D G1"},
        {DCMI_A800D_G1_CDLS, "Atlas 800D G1 CDLS"},
        {DCMI_A200I_SOC_A1, "Atlas 200I SoC A1"},
        {DCMI_A500_A2, "Atlas 500 A2"},
        {DCMI_A200_A2_MODEL, "Atlas 200I A2"},
        {DCMI_A900T_POD_A1, "Atlas A900T PoD A1"},
        {DCMI_A200T_BOX_A1, "Atlas A200T Box A1"},
        {DCMI_A300T_A1, "Atlas 300T A2"},
        {DCMI_A300I_A2, "Atlas 300I A2"},
        {DCMI_A900_A3_SUPERPOD, "Atlas 900 A3 SuperPoD"},
        {DCMI_A200I_PRO, "Atlas 200I Pro"},
    };
    int ret;
    size_t index, table_size;
    enum dcmi_product_type product_type = DCMI_PRODUCT_TYPE_INVALID;

    product_type = dcmi_get_product_type_inner();
    table_size = sizeof(product_type_table) / sizeof(product_type_table[0]);
    for (index = 0; index < table_size; index++) {
        if (product_type == product_type_table[index].product_type) {
            ret = strncpy_s(product_type_str, max_len, product_type_table[index].product_type_str,
                            strlen(product_type_table[index].product_type_str));
            if (ret != EOK) {
                return DCMI_ERR_CODE_SECURE_FUN_FAIL;
            }
            return DCMI_OK;
        }
    }
    return dcmi_get_card_product_type_str(card_id, device_id, product_type_str, max_len);
}
#endif

void dcmi_init_product_type_inner(int card_id, int device_id)
{
    int ret;
    struct dcmi_pcie_info_all pcie_info = {0};
    struct tag_pcie_idinfo_all tag_pcie_info = {0};
    struct dcmi_board_info board_info = {0};

    if (dcmi_get_attribute_set()->dcmi_version == DCMI_V2) {
        ret = dcmiv2_get_device_board_info(card_id, &board_info);
    } else {
        ret = dcmi_get_device_board_info(card_id, device_id, &board_info);
    }
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Failed to query board info of card %d.", card_id);
    }
    g_board_details.board_id = (int)board_info.board_id;

    if (dcmi_mainboard_is_a900_a5_ub(g_mainboard_info.mainboard_id)) {
        dcmi_init_chip_board_product_950((struct dsmi_board_info_stru *)&board_info);
    } else {
        if (dcmi_get_attribute_set()->dcmi_version == DCMI_V2) {
            ret = dcmiv2_get_device_pcie_info(card_id, &pcie_info);
        } else {
            ret = dcmi_get_device_pcie_info_v2(card_id, device_id, &pcie_info);
        }
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "dcmi_get_device_pcie_info_v2 failed. ret is %d", ret);
        }
        ret = memmove_s(&tag_pcie_info, sizeof(struct tag_pcie_idinfo_all), &pcie_info,
                        sizeof(struct dcmi_pcie_info_all));
        if (ret < 0) {
            gplog(LOG_ERR, "call memmove_s failed. ret is %d", ret);
        }
        ret = dcmi_init_chip_board_product_type(&tag_pcie_info);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "dcmi_init_chip_board_product_type failed. ret is %d", ret);
        }
    }
    return;
}

int dcmi_mainboard_is_910_93(unsigned int main_board_id)
{
    return (main_board_id == DCMI_A900_A3_SUPERPOD_MAIN_BOARD_ID1) ||
           (main_board_id == DCMI_A900_A3_SUPERPOD_MAIN_BOARD_ID2) ||
           (main_board_id == DCMI_A_X_910_93_MAIN_BOARD_ID) || (main_board_id == DCMI_A_K_910_93_MAIN_BOARD_ID);
}

int dcmi_mainboard_is_a9000_a3_superpod(unsigned int main_board_id)
{
    return (main_board_id == Atlas_9000_A3_SuperPoD_MAIN_BOARD_ID1) ||
           (main_board_id == Atlas_9000_A3_SuperPoD_MAIN_BOARD_ID2);
}

int dcmi_mainboard_is_arm_910_93(unsigned int main_board_id)
{
    return (main_board_id == DCMI_A900_A3_SUPERPOD_MAIN_BOARD_ID1) ||
           (main_board_id == DCMI_A900_A3_SUPERPOD_MAIN_BOARD_ID2) ||
           (main_board_id == Atlas_9000_A3_SuperPoD_MAIN_BOARD_ID1) ||
           (main_board_id == Atlas_9000_A3_SuperPoD_MAIN_BOARD_ID2) || (main_board_id == DCMI_A_K_910_93_MAIN_BOARD_ID);
}

int dcmi_mainboard_is_a900_a5_pcie(unsigned int main_board_id)
{
    unsigned int mode = 0;
    int form_bits = (main_board_id >> DCMI_SHIFT_FIVE_BITS) & A5_MAINBOARD_ID_MASK;
    // A+X、标卡、装备PCIE启动
    return ((g_board_details.chip_type == DCMI_CHIP_TYPE_D950) &&
            ((form_bits == MAINBOARD_ID_HIGH_3BIT_A_X ||
              ((form_bits == MAINBOARD_ID_HIGH_3BIT_CARD) && main_board_id != DCMI_950_EQUIP_CARD_UBOE_MAIN_BOARD_ID) ||
              ((form_bits == MAINBOARD_ID_HIGH_3BIT_EQU) && dcmi_get_rc_ep_mode(&mode) == DCMI_OK &&
               mode == DCMI_PCIE_EP_MODE))));
}

int dcmi_mainboard_is_a900_a5_ub(unsigned int main_board_id)
{
    unsigned int mode = 0;
    // pod、A+K、装备UBOE启动
    return ((g_board_details.chip_type == DCMI_CHIP_TYPE_D950) &&
            (((main_board_id >> DCMI_SHIFT_FIVE_BITS) & A5_MAINBOARD_ID_MASK) == MAINBOARD_ID_HIGH_3BIT_POD ||
             ((main_board_id >> DCMI_SHIFT_FIVE_BITS) & A5_MAINBOARD_ID_MASK) == MAINBOARD_ID_HIGH_3BIT_A_K ||
             ((((main_board_id >> DCMI_SHIFT_FIVE_BITS) & A5_MAINBOARD_ID_MASK) == MAINBOARD_ID_HIGH_3BIT_EQU) &&
              dcmi_get_rc_ep_mode(&mode) == DCMI_OK && mode == DCMI_PCIE_RC_MODE) ||
             (main_board_id == DCMI_950_EQUIP_CARD_UBOE_MAIN_BOARD_ID)));
}

int dcmi_mainboard_is_a900_a5_uboe(unsigned int main_board_id)
{
    return ((g_board_details.chip_type == DCMI_CHIP_TYPE_D950) &&
            ((main_board_id == DCMI_A_K_950_UBOE_MAIN_BOARD_ID) ||
             (main_board_id == DCMI_A_K_950_0_8_UBOE_MAIN_BOARD_ID) ||
             (main_board_id == DCMI_A_K_950_0_0_UBOE_MAIN_BOARD_ID)));
}

int dcmi_mainboard_is_a900_a5_ubx(unsigned int main_board_id)
{
    return ((g_board_details.chip_type == DCMI_CHIP_TYPE_D950) && (main_board_id == DCMI_A_X_950_UBX_MAIN_BOARD_ID));
}

int dcmi_mainboard_is_a_k_950_non_1825_exp_uboe(unsigned int main_board_id, int dev_id, int *is_uboe)
{
    // 根据super_pod_intercon_type判断UBG/UBOe
    struct dsmi_spod_info spod_info = {0};
    unsigned int spod_len = sizeof(struct dsmi_spod_info);
    int ret;

    if (is_uboe == NULL) {
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    ret = dcmiv2_get_device_info(dev_id, DCMI_MAIN_CMD_CHIP_INF, DCMI_CHIP_INF_SUB_CMD_SPOD_INFO, &spod_info,
                                 &spod_len);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Failed to get device info. (ret=%d)", ret);
        return ret;
    }

    // 不为0x4时，是UBoE口
    *is_uboe = ((spod_info.super_pod_intercon_type != 0x4) &&
                (main_board_id == DCMI_A_K_950_PC16_NON_1825_EXP_MAIN_BOARD_ID)) ?
                   1 :
                   0;

    return DCMI_OK;
}

int dcmi_mainboard_is_a5_uboe(unsigned int main_board_id, int dev_id, int *is_uboe)
{
    int err;

    if (is_uboe == NULL) {
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    // 非PC16机型
    if (main_board_id != DCMI_A_K_950_PC16_NON_1825_EXP_MAIN_BOARD_ID) {
        *is_uboe = dcmi_mainboard_is_a900_a5_uboe(main_board_id) ? 1 : 0;
        return DCMI_OK;
    }

    // A+K 16卡机型 0+8 SERVER DAVID NPU节点/port 8 判断UB/UBoE模式
    err = dcmi_mainboard_is_a_k_950_non_1825_exp_uboe(main_board_id, dev_id, is_uboe);
    if (err != DCMI_OK) {
        gplog(LOG_ERR, "Mainboard is a_k_950_non_1825_exp_uboe check failed. (ret=%d)", err);
        return err;
    }

    return DCMI_OK;
}

int dcmi_a900_a3_superpod_fp_card_id_convert(int card_id, int device_id)
{
    if (card_id < A900_A3_SUPERPOD_MAX_FRONT_CARD_NUM) {
        /* 前4张卡，device_id为1时为从die，映射的card_id需要加4 */
        return card_id + A900_A3_SUPERPOD_MAX_FRONT_CARD_NUM * (device_id % 0x2);
    } else {
        /* 后4张卡，device_id为0时为从die，映射的card_id需要减4 */
        return card_id - A900_A3_SUPERPOD_MAX_FRONT_CARD_NUM * ((device_id + 1) % 0x2);
    }
}

int dcmi_910_93_phy_id_convert(int phy_id)
{
    int parity_flag = 0, group_flag = 0, tmp_phy_id;

    if ((phy_id % EVEN_NUM) != 0) {
        parity_flag = 1; // 1 indicates odd device
    }
    if ((phy_id / MAX_FRONT_NPU_NUM) != 0) {
        group_flag = 1; // 1 indicates the rear 8P
    }

    if ((parity_flag == 1) && (group_flag == 0)) {
        tmp_phy_id = phy_id + MAX_FRONT_NPU_NUM;
    } else if ((parity_flag == 0) && (group_flag == 1)) {
        tmp_phy_id = phy_id - MAX_FRONT_NPU_NUM;
    } else {
        tmp_phy_id = phy_id;
    }
    return tmp_phy_id;
}

int dcmi_910_93_logic_id_convert(int phy_id)
{
    int ret;
    unsigned int logic_id = 0;
    int convert_phy_id;

    convert_phy_id = dcmi_910_93_phy_id_convert(phy_id);
    ret = dsmi_get_logicid_from_phyid(convert_phy_id, &logic_id);
    if (ret) {
        gplog(LOG_ERR, "DSMI get logicid from phyid fail. (ret=%d; phy_id=%d; convert_phy_id=%d)", ret, phy_id,
              convert_phy_id);
        return INVALID_LOGIC_ID;
    }

    return (int)logic_id;
}

int dcmi_check_card_id(int card_id)
{
    int num_id;
    struct dcmi_card_info *card_info = NULL;

    if (card_id < 0) {
        gplog(LOG_ERR, "card_id %d is invalid.", card_id);
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (dcmi_get_run_env_init_flag() != TRUE) {
        return DCMI_ERR_CODE_NOT_REDAY;
    }

    for (num_id = 0; num_id < g_board_details.card_count; num_id++) {
        card_info = &g_board_details.card_info[num_id];
        if (card_info->card_id == card_id) {
            return DCMI_OK;
        }
    }

    return DCMI_ERR_CODE_INVALID_PARAMETER;
}

int dcmi_is_has_pcieinfo(void)
{
    int board_type = dcmi_get_board_type();

    switch (board_type) {
        case DCMI_BOARD_TYPE_CARD:
        case DCMI_BOARD_TYPE_SERVER:
            if (dcmi_mainboard_is_a900_a5_ub(g_mainboard_info.mainboard_id)) {
                return FALSE;
            }
            return TRUE;
        case DCMI_BOARD_TYPE_MODEL:
            if ((dcmi_board_type_is_station()) || (dcmi_board_type_is_hilens())) {
                if (g_board_details.is_has_npu == FALSE) {
                    return FALSE;
                }
            }
            return TRUE;
        case DCMI_BOARD_TYPE_SOC:
            return FALSE;
        default:
            return FALSE;
    }
}

DCMIDLL_HIDDEN int check_mainboard_in_serdes_whitelist(unsigned int mainboard_id)
{
    for (int i = 0; i < WHITELIST_MAX; i++) {
        if (g_serdes_a5_mainboard_whitelist[i] == mainboard_id) {
            return DCMI_OK;
        }
    }
    return DCMI_ERR_CODE_INVALID_PARAMETER;
}

DCMIDLL_HIDDEN int check_macro_id_valid(int chip_type, int macro_id, int max_id)
{
    if (macro_id < MIN_MACRO_ID) {
        gplog(LOG_ERR, "macro_id is invalid. macro_id is %d", macro_id);
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    unsigned int mainboard_id = g_mainboard_info.mainboard_id;
    if (check_mainboard_in_serdes_whitelist(mainboard_id) == DCMI_OK) {
        if (macro_id > MAX_A_X_950_MACRO_ID) {
            gplog(LOG_ERR, "macro_id %d is out of range [0, %d].", macro_id, MAX_A_X_950_MACRO_ID);
            return DCMI_ERR_CODE_INVALID_PARAMETER;
        }

        if (g_npu_serdes_status_table[mainboard_id][macro_id] == NPU_SERDES_STATUS_INVALID) {
            gplog(LOG_ERR, "SERDES port %d is invalid for mainboard_id 0x%x.", macro_id, mainboard_id);
            return DCMI_ERR_CODE_INVALID_PARAMETER;
        }
        return DCMI_OK;
    }

    if (macro_id > max_id || (macro_id == RES_MACRO_ID && chip_type != DCMI_CHIP_TYPE_D950)) {
        gplog(LOG_ERR, "macro_id is invalid. macro_id is %d", macro_id);
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (chip_type == DCMI_CHIP_TYPE_D950 && max_id == MAX_950_2P_MACRO_ID && macro_id == RES_950_2P_MACRO_ID) {
        gplog(LOG_ERR, "macro_id is invalid. macro_id is %d", macro_id);
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    return DCMI_OK;
}

int dcmi_get_950_max_macro_id(int card_id, int device_id, int *max_id)
{
    int ret;
    unsigned int main_board_id;

    ret = dcmi_get_mainboard_id(card_id, device_id, &main_board_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Failed to query 950 main board id of card. err is %d", ret);
        return ret;
    }

    if (dcmi_mainboard_is_a900_a5_ub(main_board_id)) {
        *max_id = MAX_950_POD_MACRO_ID;
        return DCMI_OK;
    }

    switch (main_board_id) {
        case DCMI_950_1P_MAINBOARD_ID:
            *max_id = MAX_950_1P_MACRO_ID;
            break;
        case DCMI_950_2P_MAINBOARD_ID:
            *max_id = MAX_950_2P_MACRO_ID;
            break;
        case DCMI_950_4P_MAINBOARD_ID:
            *max_id = MAX_950_4P_MACRO_ID;
            break;
        default:
            gplog(LOG_OP, "This device does not support get max macro id.");
            return DCMI_ERR_CODE_NOT_SUPPORT;
    }
    return DCMI_OK;
}

int dcmi_get_max_macro_id(int card_id, int device_id, int chip_type, int *max_id)
{
    int ret;
    unsigned int main_board_id;

    switch (chip_type) {
        case DCMI_CHIP_TYPE_D910B:
            *max_id = MAX_MACRO_ID;
            ret = DCMI_OK;
            break;
        case DCMI_CHIP_TYPE_D310P:
            *max_id = MAX_310P_MACRO_ID;
            ret = DCMI_OK;
            break;
        case DCMI_CHIP_TYPE_D910_93:
            ret = dcmi_get_mainboard_id(card_id, device_id, &main_board_id);
            if (ret != DCMI_OK) {
                gplog(LOG_ERR, "Failed to query main board id of card. err is %d", ret);
                return ret;
            }
            *max_id = (main_board_id == DCMI_A_X_910_93_MAIN_BOARD_ID) ? MAX_A_X_MACRO_ID : MAX_H60_ID;
            break;
        case DCMI_CHIP_TYPE_D950:
            ret = dcmi_get_950_max_macro_id(card_id, device_id, max_id);
            if (ret != DCMI_OK && ret != DCMI_ERR_CODE_NOT_SUPPORT) {
                gplog(LOG_ERR, "dcmi_get_max_macro_id failed. card_id[%d], device_id[%d], err is %d", card_id,
                      device_id, ret);
                return ret;
            }
            break;
        default:
            gplog(LOG_OP, "This device does not support get eye info.");
            return DCMI_ERR_CODE_NOT_SUPPORT;
    }
    return ret;
}

DCMIDLL_HIDDEN int check_serdes_environment_is_invalid(int card_id, int device_id, int macro_id)
{
    int ret;
    int max_id;
    int chip_type = DCMI_CHIP_TYPE_INVALID;

    if (dcmi_check_chip_is_in_split_mode(card_id, device_id) == DCMI_ERR_CODE_OPER_NOT_PERMITTED) {
        gplog(LOG_OP, "In the vNPU scenario, this device does not support dcmi_get_serdes_quality_info.");
        return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
    }

    chip_type = dcmi_get_board_chip_type();
    ret = dcmi_get_max_macro_id(card_id, device_id, chip_type, &max_id);
    if (ret != DCMI_OK) {
        return ret;
    }
    return check_macro_id_valid(chip_type, macro_id, max_id);
}

int dcmiv2_get_950_max_macro_id(int dev_id, int *max_id)
{
    int ret;
    unsigned int main_board_id;

    ret = dcmiv2_get_mainboard_id(dev_id, &main_board_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Failed to query 950 main board id of card. err is %d", ret);
        return ret;
    }

    if (dcmi_mainboard_is_a900_a5_ub(main_board_id)) {
        *max_id = MAX_950_POD_MACRO_ID;
        return DCMI_OK;
    }

    switch (main_board_id) {
        case DCMI_950_1P_MAINBOARD_ID:
            *max_id = MAX_950_1P_MACRO_ID;
            break;
        case DCMI_950_2P_MAINBOARD_ID:
            *max_id = MAX_950_2P_MACRO_ID;
            break;
        case DCMI_950_4P_MAINBOARD_ID:
            *max_id = MAX_950_4P_MACRO_ID;
            break;
        case DCMI_A_X_950_UBX_MAIN_BOARD_ID:
            *max_id = MAX_A_X_950_UBX_MACRO_ID;
            break;
        case DCMI_A_X_950_TX_MAIN_BOARD_ID:
            *max_id = MAX_A_X_950_TX_MACRO_ID;
            break;
        case DCMI_A_X_950_DY_MAIN_BOARD_ID:
            *max_id = MAX_A_X_950_DY_MACRO_ID;
            break;
        default:
            gplog(LOG_OP, "This device does not support get max macro id.");
            return DCMI_ERR_CODE_NOT_SUPPORT;
    }
    return DCMI_OK;
}

int dcmiv2_get_max_macro_id(int dev_id, int chip_type, int *max_id)
{
    int ret;
    unsigned int main_board_id;

    switch (chip_type) {
        case DCMI_CHIP_TYPE_D910B:
            *max_id = MAX_MACRO_ID;
            ret = DCMI_OK;
            break;
        case DCMI_CHIP_TYPE_D310P:
            *max_id = MAX_310P_MACRO_ID;
            ret = DCMI_OK;
            break;
        case DCMI_CHIP_TYPE_D910_93:
            ret = dcmiv2_get_mainboard_id(dev_id, &main_board_id);
            if (ret != DCMI_OK) {
                gplog(LOG_ERR, "Failed to query main board id of card. (ret=%d)", ret);
                return ret;
            }
            *max_id = (main_board_id == DCMI_A_X_910_93_MAIN_BOARD_ID) ? MAX_A_X_MACRO_ID : MAX_H60_ID;
            break;
        case DCMI_CHIP_TYPE_D950:
            ret = dcmiv2_get_950_max_macro_id(dev_id, max_id);
            if (ret != DCMI_OK && ret != DCMI_ERR_CODE_NOT_SUPPORT) {
                gplog(LOG_ERR, "dcmi_get_max_macro_id failed. (dev_id=%d, ret=%d)", dev_id, ret);
                return ret;
            }
            break;
        default:
            gplog(LOG_OP, "This device does not support get eye info.");
            return DCMI_ERR_CODE_NOT_SUPPORT;
    }
    return ret;
}

int dcmi_check_950_0_0_server_macro_id(int dev_id, int macro_id)
{
    int ret;
    unsigned int main_board_id;

    ret = dcmiv2_get_mainboard_id(dev_id, &main_board_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Failed to query main board id of dev %d. err is %d", dev_id, ret);
        return ret;
    }
    if (main_board_id != DCMI_A_K_950_0_0_MAIN_BOARD_ID && main_board_id != DCMI_A_K_950_0_0_UBOE_MAIN_BOARD_ID) {
        return DCMI_OK;
    }
    if (macro_id <= MAX_INVALID_950_0_0_SERVER_MACRO_ID && macro_id >= MIN_INVALID_950_0_0_SERVER_MACRO_ID) {
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }
    return DCMI_OK;
}

DCMIDLL_HIDDEN int checkv2_serdes_environment_is_invalid(int dev_id, int macro_id)
{
    int ret;
    int max_id;
    int chip_type = DCMI_CHIP_TYPE_INVALID;
    unsigned int mainboard_id;

    if (dcmiv2_check_chip_is_in_split_mode(dev_id) == DCMI_ERR_CODE_OPER_NOT_PERMITTED) {
        gplog(LOG_OP, "In the vNPU scenario, this device does not support dcmi_get_serdes_quality_info.");
        return DCMI_ERR_CODE_OPER_NOT_PERMITTED;
    }

    ret = dcmiv2_get_mainboard_id(dev_id, &mainboard_id);
    if (ret != DCMI_OK) {
        return ret;
    }
    g_mainboard_info.mainboard_id = mainboard_id;

    ret = dcmi_check_950_0_0_server_macro_id(dev_id, macro_id);
    if (ret != DCMI_OK) {
        gplog(LOG_OP, "This device does not support query serdes info of macro_id %d.", macro_id);
        return ret;
    }

    chip_type = dcmi_get_board_chip_type();
    ret = dcmiv2_get_max_macro_id(dev_id, chip_type, &max_id);
    if (ret != DCMI_OK) {
        return ret;
    }
    return check_macro_id_valid(chip_type, macro_id, max_id);
}

int dcmi_determine_nic_count(int dev_id, unsigned int *nic_num)
{
    int ret = 0;

    if (nic_num == NULL) {
        gplog(LOG_ERR, "Invalid parameter: nic_num is NULL");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (g_board_details.chip_type != DCMI_CHIP_TYPE_D950) {
        gplog(LOG_OP, "This device does not have the 1825 module.");
        return DCMI_OK;
    }

    if (!dcmi_board_chip_type_is_ascend_950_pod() && !dcmi_board_chip_type_is_ascend_950_server()) {
        gplog(LOG_OP, "This device does not have the 1825 module.");
        return DCMI_OK;
    }

    if (dcmi_board_chip_type_is_ascend_950_pod()) {
        ret = dcmiv2_get_dpucount_info(dev_id, nic_num);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "Call dcmiv2_get_dpucount_info failed. (dev_id=%d, ret=%d)", dev_id, ret);
            return ret;
        }

        *nic_num /= A5_SUPERPOD_NODE_NUM;

        return ret;
    }

    for (unsigned int i = 0; i < g_mainboard_topo_table_size; i++) {
        if (g_mainboard_info.mainboard_id == g_mainboard_topo_table[i][0]) {
            *nic_num = g_mainboard_topo_table[i][MAINBOARD_TOPO_NIC_IDX];
            return ret;
        }
    }

    return ret;
}

int dcmi_get_slot_divisor_by_topo(unsigned int mainboard_id, unsigned int nic_num, unsigned int *slot_divisor)
{
    int ret = DCMI_ERR_CODE_INNER_ERR;

    if (slot_divisor == NULL) {
        gplog(LOG_ERR, "slot_divisor is NULL");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    for (unsigned int i = 0; i < g_mainboard_topo_table_size; i++) {
        if (mainboard_id == g_mainboard_topo_table[i][0] &&
            nic_num == g_mainboard_topo_table[i][MAINBOARD_TOPO_NIC_IDX]) {
            *slot_divisor = g_mainboard_topo_table[i][MAINBOARD_TOPO_DIVISOR_IDX];
            ret = DCMI_OK;
            break;
        }
    }

    if (ret != DCMI_OK) {
        gplog(LOG_ERR,
              "Unsupported combination of mainboard_id and nic_num for slot_divisor. "
              "(mainboard_id=0x%x, nic_num=%u)",
              mainboard_id, nic_num);
    }
    return ret;
}

const unsigned int g_topo_mainboard_whitelist[] = {
    DCMI_A_K_950_PC16_1825_EXP_MAIN_BOARD_ID,
    DCMI_A5_POD_1D_MAIN_BOARD_ID,
    DCMI_A_K_950_0_8_MAIN_BOARD_ID,
    DCMI_A_K_950_0_0_MAIN_BOARD_ID,
};

DCMIDLL_HIDDEN bool is_topo_mainboard_id(unsigned int mainboard_id)
{
    for (unsigned int i = 0; i < sizeof(g_topo_mainboard_whitelist) / sizeof(g_topo_mainboard_whitelist[0]); i++) {
        if (mainboard_id == g_topo_mainboard_whitelist[i]) {
            return true;
        }
    }
    return false;
}

int dcmi_get_slot_divisor(unsigned int mainboard_id, unsigned int *slot_divisor)
{
    int ret = DCMI_ERR_CODE_INNER_ERR;
    if (slot_divisor == NULL) {
        gplog(LOG_ERR, "slot_divisor is NULL");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    for (unsigned int i = 0; i < g_mainboard_topo_table_size; i++) {
        if (mainboard_id == g_mainboard_topo_table[i][0]) {
            *slot_divisor = g_mainboard_topo_table[i][MAINBOARD_TOPO_DIVISOR_IDX];
            ret = DCMI_OK;
            break;
        }
    }

    if (ret != DCMI_OK) {
        gplog(LOG_ERR,
              "Unsupported combination of mainboard_id for slot_divisor. "
              "(mainboard_id=0x%x)",
              mainboard_id);
    }
    return ret;
}

int dcmi_read_hex_value_by_path(const char *path, unsigned int *value)
{
    FILE *fp = fopen(path, "r");
    char *endptr = NULL;
    int base = DCMI_NIC_SLOT_ID_BASE;
    char buf[DCMI_NIC_HEX_READ_BUF_SIZE] = {0};
    if (fp == NULL) {
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (fgets(buf, sizeof(buf), fp) == NULL) {
        (void)fclose(fp);
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }
    (void)fclose(fp);

    if (strncmp(buf, "0x", DCMI_NIC_HEX_PREFIX_LEN) == 0 || strncmp(buf, "0X", DCMI_NIC_HEX_PREFIX_LEN) == 0) {
        base = DCMI_NIC_HEX_BASE;
    } else {
        char *p = buf;
        while (*p != '\0' && *p != '\n' && *p != '\r') {
            if (isalpha((unsigned char)*p)) {
                base = DCMI_NIC_HEX_BASE;
                break;
            }
            p++;
        }
    }
    *value = strtol(buf, &endptr, base);
    if (endptr == buf) {
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }
    return DCMI_OK;
}

STATIC int read_and_set_nic_value(const char *device_name, const char *attr_name, int *value)
{
    char path[DCMI_PATH_BUF_SIZE] = {0};
    unsigned int uint_value = 0;

    if (snprintf_s(path, sizeof(path), sizeof(path) - 1, SYS_CLASS_INFINIBAND_DIR "/%s/%s", device_name, attr_name) <
        0) {
        return DCMI_ERR_CODE_INNER_ERR;
    }
    if (dcmi_read_hex_value_by_path(path, &uint_value) != DCMI_OK) {
        *value = -1;
    } else {
        *value = (int)uint_value;
    }
    return DCMI_OK;
}

STATIC int add_nic_to_list(nic_info_t nic_list[], int count, const char *interface_name)
{
    if (count >= NIC_MAX_DEVICES) {
        return DCMI_ERR_CODE_INNER_ERR;
    }

    if (strncpy_s(nic_list[count].interface_name, sizeof(nic_list[count].interface_name), interface_name,
                  sizeof(nic_list[count].interface_name) - 1) != 0) {
        return DCMI_ERR_CODE_INNER_ERR;
    }

    if (read_and_set_nic_value(interface_name, "slot_id", &nic_list[count].slot_id) != DCMI_OK) {
        return DCMI_ERR_CODE_INNER_ERR;
    }

    if (read_and_set_nic_value(interface_name, "port_id", &nic_list[count].port_id) != DCMI_OK) {
        return DCMI_ERR_CODE_INNER_ERR;
    }

    return DCMI_OK;
}

STATIC bool is_dir_or_symlink(const char *base_dir, const char *name)
{
    char path[DCMI_PATH_BUF_SIZE] = {0};
    struct stat st = {0};

    if (base_dir == NULL || name == NULL) {
        return false;
    }

    if (snprintf_s(path, sizeof(path), sizeof(path) - 1, "%s/%s", base_dir, name) < 0) {
        return false;
    }

    if (lstat(path, &st) != 0) {
        return false;
    }

    return S_ISLNK(st.st_mode) || S_ISDIR(st.st_mode);
}

DCMIDLL_HIDDEN int get_nic_list_from_infiniband(nic_info_t nic_list[], int *nic_count)
{
    DIR *dir = NULL;
    struct dirent *entry = NULL;
    int count = 0;
    int saved_errno = 0;

    if (nic_list == NULL || nic_count == NULL) {
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    dir = opendir(SYS_CLASS_INFINIBAND_DIR);
    if (dir == NULL) {
        gplog(LOG_ERR, "opendir %s failed. errno is %d", SYS_CLASS_INFINIBAND_DIR, errno);
        return DCMI_ERR_CODE_FILE_OPERATE_FAIL;
    }

    /* POSIX：readdir 正常读尽时不改 errno、出错才置位，需在每次调用前重置，
       避免循环体内 lstat/fopen 残留 errno 导致误判 */
    while (1) {
        errno = 0;
        entry = readdir(dir);
        if (entry == NULL) {
            if (errno != 0) {
                /* 中途出错：先定格 errno，再打日志/关目录，防止后续调用覆盖 */
                saved_errno = errno;
                gplog(LOG_ERR, "readdir %s failed at entry %d. errno is %d", SYS_CLASS_INFINIBAND_DIR, count,
                      saved_errno);
                closedir(dir);
                return DCMI_ERR_CODE_FILE_OPERATE_FAIL;
            }
            break; /* 正常读尽 */
        }

        if (!is_dir_or_symlink(SYS_CLASS_INFINIBAND_DIR, entry->d_name)) {
            continue;
        }

        if (count >= NIC_MAX_DEVICES) {
            break;
        }

        if (add_nic_to_list(nic_list, count, entry->d_name) != DCMI_OK) {
            gplog(LOG_ERR, "add_nic_to_list failed. (interface=%s)", entry->d_name);
            continue;
        }

        count++;
    }

    closedir(dir);
    *nic_count = count;
    return DCMI_OK;
}

int dcmi_get_slot_id_and_port_id_by_nic_name(const char *interface_name, unsigned int *nic_slot_id,
                                             unsigned int *nic_port_id)
{
    if (interface_name == NULL || nic_slot_id == NULL || nic_port_id == NULL) {
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }
    char slot_path[DCMI_PATH_BUF_SIZE] = {0};
    char port_path[DCMI_PATH_BUF_SIZE] = {0};
    unsigned int slot_value = 0;
    unsigned int port_value = 0;

    if (snprintf_s(slot_path, sizeof(slot_path), sizeof(slot_path) - 1, "/sys/class/infiniband/%s/slot_id",
                   interface_name) < 0) {
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (snprintf_s(port_path, sizeof(port_path), sizeof(port_path) - 1, "/sys/class/infiniband/%s/port_id",
                   interface_name) < 0) {
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (dcmi_read_hex_value_by_path(slot_path, &slot_value) != DCMI_OK) {
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (dcmi_read_hex_value_by_path(port_path, &port_value) != DCMI_OK) {
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    *nic_slot_id = slot_value;
    *nic_port_id = port_value;
    return DCMI_OK;
}

int dcmiv2_get_topo_info_by_device_id_and_nic_name(int dev_id, const char *nic_name, int nic_name_len, int *topo_type)
{
    int ret = 0;
    unsigned int npu_slot_id = 0;
    unsigned int chip_id = 0;
    unsigned int nic_slot_id = 0;
    unsigned int nic_port_id = 0;
    unsigned int slot_divisor = 0;
    unsigned int main_board_id;
    if (topo_type == NULL || nic_name == NULL || (strlen(nic_name) != nic_name_len)) {
        gplog(LOG_ERR, "input topo_type or nic_name is invalid.");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }
    if (!(dcmi_board_chip_type_is_ascend_950_pod()) && !(dcmi_board_chip_type_is_ascend_950_server())) {
        gplog(LOG_OP, "This product does not support this api.");
        return DCMI_ERR_CODE_NOT_SUPPORT;
    }
    ret = dcmiv2_get_mainboard_id(dev_id, &main_board_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Failed to query main board id of card %d. err is %d", dev_id, ret);
        return ret;
    }
    ret = dcmiv2_get_slot_id_and_chip_id_by_dev_id(dev_id, &npu_slot_id, &chip_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Failed to get slot ID. (dev_id=%d, ret=%d)", dev_id, ret);
        return ret;
    }
    ret = dcmi_get_slot_id_and_port_id_by_nic_name(nic_name, &nic_slot_id, &nic_port_id);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Failed to get nic slot id or port id. (nic_name=%s, ret=%d)", nic_name, ret);
        return ret;
    }
    // 如果是pod，只要是nic_name合法，dev_id有效，就返回UB建联，因为pod是通过switch互联；
    if (dcmi_board_chip_type_is_ascend_950_pod()) {
        *topo_type = DCMI_TOPO_TYPE_UB;
        return DCMI_OK;
    }

    ret = dcmi_get_slot_divisor(main_board_id, &slot_divisor);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Failed to get slot divisor main board id is %d. err is %d", main_board_id, ret);
        return ret;
    }

    // 其他产品形态，按照物理slot号，是否对应来判断。以上逻辑都只是UB判断逻辑
    if ((npu_slot_id / slot_divisor) == (unsigned int)nic_slot_id) {
        *topo_type = DCMI_TOPO_TYPE_UB;
    } else {
        *topo_type = DCMI_TOPO_TYPE_BUTT;
    }

    return DCMI_OK;
}