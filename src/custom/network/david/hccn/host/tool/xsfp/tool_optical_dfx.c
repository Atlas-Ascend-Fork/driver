/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "comm_channel.h"
#include "comm_channel_ext.h"
#include "hccn_err.h"

#include "tool_param.h"
#include "tool_cmd_err.h"
#include "tool_cmd_parse.h"
#include "tool_product.h"
#include "ds_data.h"
#include "tool_lib.h"
#include "ascend_hal.h"
#include "dsmi_common_product.h"
#include "dsmi_common_interface.h"
#include "tool_optical.h"
#include "dsmi_optical.h"
#include "tool_table.h"

#define TOOL_LOG_DIR "/var/log/hccn_tool"
#define TOOL_SILK_NUM_LEN 16
#define TOOL_DATE_STR_LEN 32

#define ESD_RESULT_ROW_NUM 1

struct optical_id_silk_screen_num_map g_optical_id_silk_screen_num_map_0_8[CHIP_NUM][OPTICAL_NUM] = {
    {
        {"Optical_9", 0, "800G", "UB"},
        {"Optical_11", 1, "800G", "UB"},
        {"Optical_13", 2, "800G", "UB"},
        {"Optical_15", 3, "800G", "UB"},
        {"FLEX1_Optical_1", 4, "400G", "UBOE"},
    },
    {
        {"Optical_10", 0, "800G", "UB"},
        {"Optical_12", 1, "800G", "UB"},
        {"Optical_14", 2, "800G", "UB"},
        {"Optical_16", 3, "800G", "UB"},
        {"FLEX1_Optical_2", 4, "400G", "UBOE"},
    },
    {
        {"Optical_1", 0, "800G", "UB"},
        {"Optical_3", 1, "800G", "UB"},
        {"Optical_5", 2, "800G", "UB"},
        {"Optical_7", 3, "800G", "UB"},
        {"FLEX2_Optical_1", 4, "400G", "UBOE"},
    },
    {
        {"Optical_2", 0, "800G", "UB"},
        {"Optical_4", 1, "800G", "UB"},
        {"Optical_6", 2, "800G", "UB"},
        {"Optical_8", 3, "800G", "UB"},
        {"FLEX2_Optical_2", 4, "400G", "UBOE"},
    },
};

struct optical_id_silk_screen_num_map g_optical_id_silk_screen_num_map_0_0[CHIP_NUM][OPTICAL_NUM] = {
    {
        {"FLEX1_Optical_1", 0, "400G", "UBOE"},
        {"", 0, "", ""}, // 占位
        {"", 0, "", ""},
        {"", 0, "", ""},
        {"", 0, "", ""},
    },
    {
        {"FLEX1_Optical_2", 0, "400G", "UBOE"},
        {"", 0, "", ""}, // 占位
        {"", 0, "", ""},
        {"", 0, "", ""},
        {"", 0, "", ""},
    },
    {
        {"FLEX2_Optical_1", 0, "400G", "UBOE"},
        {"", 0, "", ""}, // 占位
        {"", 0, "", ""},
        {"", 0, "", ""},
        {"", 0, "", ""},
    },
    {
        {"FLEX2_Optical_2", 0, "400G", "UBOE"},
        {"", 0, "", ""}, // 占位
        {"", 0, "", ""},
        {"", 0, "", ""},
        {"", 0, "", ""},
    },
};

// 0~3为下层抽屉，4~7位上层抽屉，对应关系一致
struct portid_optical_lane_id_map g_portid_lane_id_map_table[DEV_NUM_PER_LEVEL][PER_DEV_USE_OPTICAL_2_4] = {
    //     dev_id  udie_id  port_id                        optical_id / optical_lane_id(index为lane_id)
    {
        {0x0, 0x0, 0x4, {{0x6, 0x5}, {0x6, 0x7}, {0x5, 0x5}, {0x5, 0x7}}},
        {0x0, 0x0, 0x7, {{0x6, 0x4}, {0x6, 0x6}, {0x5, 0x4}, {0x5, 0x6}}},
        {0x0, 0x0, 0x5, {{0xa, 0x5}, {0xa, 0x7}, {0x9, 0x5}, {0x9, 0x7}}},
        {0x0, 0x0, 0x6, {{0xa, 0x4}, {0xa, 0x6}, {0x9, 0x4}, {0x9, 0x6}}},
        {0x0, 0x1, 0x5, {{0x4, 0x5}, {0x4, 0x7}, {0x3, 0x5}, {0x3, 0x7}}},
        {0x0, 0x1, 0x6, {{0x4, 0x4}, {0x4, 0x6}, {0x3, 0x4}, {0x3, 0x6}}},
    },
    {
        {0x1, 0x0, 0x4, {{0x6, 0x1}, {0x6, 0x3}, {0x5, 0x1}, {0x5, 0x3}}},
        {0x1, 0x0, 0x7, {{0x6, 0x0}, {0x6, 0x2}, {0x5, 0x0}, {0x5, 0x2}}},
        {0x1, 0x0, 0x5, {{0xa, 0x1}, {0xa, 0x3}, {0x9, 0x1}, {0x9, 0x3}}},
        {0x1, 0x0, 0x6, {{0xa, 0x0}, {0xa, 0x2}, {0x9, 0x0}, {0x9, 0x2}}},
        {0x1, 0x1, 0x5, {{0x4, 0x1}, {0x4, 0x3}, {0x3, 0x1}, {0x3, 0x3}}},
        {0x1, 0x1, 0x6, {{0x4, 0x0}, {0x4, 0x2}, {0x3, 0x0}, {0x3, 0x2}}},
    },
    {
        {0x2, 0x0, 0x4, {{0x8, 0x1}, {0x8, 0x3}, {0x7, 0x1}, {0x7, 0x3}}},
        {0x2, 0x0, 0x7, {{0x8, 0x0}, {0x8, 0x2}, {0x7, 0x0}, {0x7, 0x2}}},
        {0x2, 0x0, 0x5, {{0x2, 0x1}, {0x2, 0x3}, {0x1, 0x1}, {0x1, 0x3}}},
        {0x2, 0x0, 0x6, {{0x2, 0x0}, {0x2, 0x2}, {0x1, 0x0}, {0x1, 0x2}}},
        {0x2, 0x1, 0x5, {{0xc, 0x1}, {0xc, 0x3}, {0xb, 0x1}, {0xb, 0x3}}},
        {0x2, 0x1, 0x6, {{0xc, 0x0}, {0xc, 0x2}, {0xb, 0x0}, {0xb, 0x2}}},
    },
    {
        {0x3, 0x0, 0x4, {{0x8, 0x5}, {0x8, 0x7}, {0x7, 0x5}, {0x7, 0x7}}},
        {0x3, 0x0, 0x7, {{0x8, 0x4}, {0x8, 0x6}, {0x7, 0x4}, {0x7, 0x6}}},
        {0x3, 0x0, 0x5, {{0x2, 0x5}, {0x2, 0x7}, {0x1, 0x5}, {0x1, 0x7}}},
        {0x3, 0x0, 0x6, {{0x2, 0x4}, {0x2, 0x6}, {0x1, 0x4}, {0x1, 0x6}}},
        {0x3, 0x1, 0x5, {{0xc, 0x5}, {0xc, 0x7}, {0xb, 0x5}, {0xb, 0x7}}},
        {0x3, 0x1, 0x6, {{0xc, 0x4}, {0xc, 0x6}, {0xb, 0x4}, {0xb, 0x6}}},
    },
};

// port口视角展开 uboe
struct optical_id_macro_laneid_map_uboe
    g_opticalid_macro_lane_id_map_table_uboe_0_8[DEV_NUM_PER_LEVEL][PER_NPU_PORT_UBOE] = {
        // chip_id 0
        {
            // {光模块丝印编码，光模块逻辑id，主控该光模块的模组槽位号，port口的lane对应光模块的lane}
            {{{0x1, 0x4, 0x0, 0x0}, {0x1, 0x4, 0x0, 0x1}}}, // macro 8
            {{{0x2, 0x4, 0x1, 0x0}, {0x2, 0x4, 0x1, 0x1}}}  // macro 9
        },
        // chip_id 1
        {{{{0x1, 0x4, 0x0, 0x2}, {0x1, 0x4, 0x0, 0x3}}}, {{{0x2, 0x4, 0x1, 0x2}, {0x2, 0x4, 0x1, 0x3}}}},
        // chip_id 2
        {{{{0x1, 0x4, 0x2, 0x0}, {0x1, 0x4, 0x2, 0x1}}}, {{{0x2, 0x4, 0x3, 0x0}, {0x2, 0x4, 0x3, 0x1}}}},
        // chip_id 3
        {{{{0x1, 0x4, 0x2, 0x2}, {0x1, 0x4, 0x2, 0x3}}}, {{{0x2, 0x4, 0x3, 0x2}, {0x2, 0x4, 0x3, 0x3}}}}};

struct optical_id_macro_laneid_map_uboe
    g_opticalid_macro_lane_id_map_table_uboe_0_0[DEV_NUM_PER_LEVEL][PER_NPU_PORT_UBOE] = {
        // chip_id 0
        {
            // {光模块丝印编码，光模块逻辑id，主控该光模块的模组槽位号，port口的lane对应光模块的lane}
            {{{0x1, 0x0, 0x0, 0x0}, {0x1, 0x0, 0x0, 0x1}}}, // macro 8
            {{{0x2, 0x0, 0x1, 0x0}, {0x2, 0x0, 0x1, 0x1}}}  // macro 9
        },
        // chip_id 1
        {{{{0x1, 0x0, 0x0, 0x2}, {0x1, 0x0, 0x0, 0x3}}}, {{{0x2, 0x0, 0x1, 0x2}, {0x2, 0x0, 0x1, 0x3}}}},
        // chip_id 2
        {{{{0x1, 0x0, 0x2, 0x0}, {0x1, 0x0, 0x2, 0x1}}}, {{{0x2, 0x0, 0x3, 0x0}, {0x2, 0x0, 0x3, 0x1}}}},
        // chip_id 3
        {{{{0x1, 0x0, 0x2, 0x2}, {0x1, 0x0, 0x2, 0x3}}}, {{{0x2, 0x0, 0x3, 0x2}, {0x2, 0x0, 0x3, 0x3}}}}};

int tool_optical_show_page_info(struct optical_test_t *info, unsigned char *reg_buf)
{
    int ret;
    int byte_no;
    int page_len;
    int i, j, cur_len;
    char row_buf[XSFP_REG_BUF_LEN];

    byte_no = (info->dump_page_id == 0) ? 0 : XSFP_PAGE_REG_LENGTH;
    page_len = (info->dump_page_id == 0) ? XSFP_PAGE_REG_MAX_LENGTH : XSFP_PAGE_REG_LENGTH;

    TOOL_PRINT_INFO("Dump Optical Register: Page %02xh", info->dump_page_id);

    for (i = 0; i < page_len; i += XSFP_REG_NUM_ONE_ROW) {
        if (info->dump_page_id == 0 && i == 0) {
            TOOL_PRINT_INFO("Page 00h Low Memory : 0 - 127");
        } else if (info->dump_page_id == 0 && i == XSFP_PAGE_REG_LENGTH) {
            TOOL_PRINT_INFO("Page 00h High Memory : 128 - 255");
        } else if (info->dump_page_id != 0 && i == 0) {
            TOOL_PRINT_INFO("Page %02xh : 128 - 255", info->dump_page_id);
        }

        ret = sprintf_s(row_buf, XSFP_REG_BUF_LEN, "[%03d]:", byte_no);
        if (ret < 0) {
            hccn_err("sprintf_s cmd fail. ret[%d]", ret);
            return ret;
        }

        for (j = 0; j < XSFP_REG_NUM_ONE_ROW; j++) {
            cur_len = sprintf_s(row_buf + ret, XSFP_REG_BUF_LEN - ret, " %02x", reg_buf[i + j]);
            if (cur_len < 0) {
                hccn_err("sprintf_s cmd fail. ret[%d]", cur_len);
                return cur_len;
            }
            ret += cur_len;
            if (ret >= XSFP_REG_BUF_LEN) {
                hccn_err("row_buf overflow. ret[%d]", ret);
                return ret;
            }
        }
        row_buf[ret] = '\0'; // 确保截断
        TOOL_PRINT_INFO("%s", row_buf);
        byte_no += XSFP_REG_NUM_ONE_ROW;
    }

    return 0;
}

int optical_confirm_required(const struct optical_test_t *info)
{
    if (info->test_mode == CMD_OPTICAL_OPERATE_LOOPBACK || info->cmd == OPTICAL_HIGH_POWER_DISABLE ||
        info->test_mode == CMD_OPTICAL_RESET || info->cmd == OPTICAL_TX_SIGNAL_DISABLE ||
        info->test_mode == CMD_OPTICAL_ESD_TEST || info->test_mode == CMD_OPTICAL_ESD_RESET) {
        /* 回环测试：影响 co-groups + 其他程序 */
        return tool_double_check("[WARNING]This optical module set mode will influence co-groups.\n"
                                 "[WARNING]Running this command may cause errors to other programs "
                                 "that are using the network port. Please ensure that all other programs "
                                 "are stopped before proceeding with this command.\n"
                                 "Are you sure you want to continue?");
    }

    /* 默认情况：仅影响 co-groups */
    return tool_double_check("[WARNING]This optical module set mode will influence co-groups.\n"
                             "Are you sure you want to continue?");
}

static int tool_optical_reset_print_result(optical_reset_result_e result)
{
    static struct {
        optical_reset_result_e result;
        int err_code;
    } optical_reset_result_err_map[] = {
        {OPTICAL_RESET_OK, TOOL_EXE_SUCCESS},     {OPTICAL_RDFX_ERR_IDX, TOOL_PUBLIC_ARGS_OPTICAL_ERR},
        {OPTICAL_RDFX_ERR_START, TOOL_INNER_ERR}, {OPTICAL_RDFX_ERR_STATUS, TOOL_INNER_ERR},
        {OPTICAL_RDFX_TIMEOUT, TOOL_TIMEOUT_ERR}, {OPTICAL_NOT_PRESENT, TOOL_XSFP_UNPRESENT_ERR},
    };

    for (int i = 0; i < (int)ARRAY_SIZE(optical_reset_result_err_map); i++) {
        if (result == optical_reset_result_err_map[i].result) {
            int err = optical_reset_result_err_map[i].err_code;
            if (err == TOOL_EXE_SUCCESS) {
                TOOL_PRINT_INFO("optical reset success");
                return TOOL_EXE_SUCCESS;
            }
            return err;
        }
    }
    return TOOL_INNER_ERR;
}

static void tool_optical_esd_malloc_table(void)
{
    malloc_table_advance("IO", ESD_RESULT_ROW_NUM, TOOL_TABLE_COL_8, "Lane0", TYPE_STR, "Lane1", TYPE_STR, "Lane2",
                         TYPE_STR, "Lane3", TYPE_STR, "Lane4", TYPE_STR, "Lane5", TYPE_STR, "Lane6", TYPE_STR, "Lane7",
                         TYPE_STR);
}

static int tool_optical_esd_print_result(struct optical_esd_result_t *esd_result, int npu_id, int optical_id)
{
    int ret = 0;
    static const char *lane_status_str[] = {"Normal", "Abnormal", "NA"};
    char lane_str[ESD_MAX_LANES][16] = {0};
    int i = 0;

    /* Build lane status strings */
    for (i = 0; i < ESD_MAX_LANES; i++) {
        if (esd_result->lanes_valid & (1u << i)) {
            sprintf_s(lane_str[i], sizeof(lane_str[i]), "%-10s", lane_status_str[esd_result->result_per_lane[i]]);
        } else {
            sprintf_s(lane_str[i], sizeof(lane_str[i]), "%-10s", lane_status_str[ESD_LANE_NA]);
        }
    }

    tool_optical_esd_malloc_table();
    ret += SET_ENTIRE_ROW(
        ESD_RESULT_ROW_NUM - 1, npu_id, optical_id, lane_str[TOOL_TABLE_ROW_1 - 1], lane_str[TOOL_TABLE_ROW_2 - 1],
        lane_str[TOOL_TABLE_ROW_3 - 1], lane_str[TOOL_TABLE_ROW_4 - 1], lane_str[TOOL_TABLE_ROW_5 - 1],
        lane_str[TOOL_TABLE_ROW_6 - 1], lane_str[TOOL_TABLE_ROW_7 - 1], lane_str[TOOL_TABLE_ROW_8 - 1]);
    if (ret) {
        hccn_err("failed to make esd optical info table. (ret=%d)", ret);
        clean_table();
        return TOOL_TABLE_ERROR;
    }
    print_table();
    clean_table();

    return 0;
}

static int tool_port_and_lane_ctrl(struct command_context *ctx, struct command_context *peer_ctx,
                                   struct optical_test_t *info, struct product_channel_msg *msg, int cmd)
{
    int ret = 0;

    info->cmd = cmd;
    info->opt = IMP_ESD_MASTER_FLAG;
    info->optical_index = ctx->optical_id;
    ret = product_host_device_channel(ctx, CMD_OPTICAL_ESD_PORT_LANE_CTRL, msg);
    info->optical_index = ctx->optical_id;
    if (ret != 0) {
        hccn_err("Operate %s port and lane failed. (ret=%d)", cmd == OPTICAL_PORT_LANE_DOWN ? "down" : "up", ret);
        if (ret == EBUSY) {
            TOOL_PRINT_ERR("The target object is busy. Please try again later.");
        }
        return ret;
    }

    info->cmd = cmd;
    info->opt = 0;
    info->optical_index = ctx->optical_id;
    ret = product_host_device_channel(peer_ctx, CMD_OPTICAL_ESD_PORT_LANE_CTRL, msg);
    info->optical_index = ctx->optical_id;
    if (ret != 0) {
        hccn_err("Operate %s peer NPU port and lane failed. (ret=%d)", cmd == OPTICAL_PORT_LANE_DOWN ? "down" : "up",
                 ret);
        if (ret == EBUSY) {
            TOOL_PRINT_ERR("The target object peer is busy. Please try again later.");
        }
        return ret;
    }
    return ret;
}

static int get_peer_chip_id(unsigned char chip_id)
{
    return (chip_id % TWO_VALUE == 0) ? (chip_id + 1) : (chip_id - 1);
}

static int esd_recover_optical(struct command_context *ctx, struct command_context *peer_ctx,
                               struct product_channel_msg *msg, int port_lane_ctrl)
{
    struct optical_test_t *info = (struct optical_test_t *)ctx->cmd_args;
    int ret = 0;

    // 复位光模块的RDFX流程已经持有了锁
    info->cmd = OPTICAL_RESET_HARD;
    info->optical_index = ctx->optical_id;
    ret = product_host_device_channel(ctx, CMD_OPTICAL_RESET, msg);
    info->optical_index = ctx->optical_id;
    if (ret == TOOL_TARGET_OBJECT_BUSY) {
        TOOL_PRINT_INFO("Other optical dfx task is already running, try hard reset this optical!");
        return ret;
    } else {
        CHK_PRT_RETURN(ret != 0, hccn_err("Recover optical failed. (ret=%d)", ret), ret);
    }

    if (port_lane_ctrl != 0) {
        ret = tool_port_and_lane_ctrl(ctx, peer_ctx, info, msg, OPTICAL_PORT_LANE_UP);
        if (ret) {
            return ret;
        }
    }
    hccn_info("ESD reset optical success!");

    return 0;
}

static int tool_optical_esd_support_check(struct command_context *ctx)
{
    int ret = 0;
    int esd_supported = 0;
    struct optical_test_t *info = (struct optical_test_t *)ctx->cmd_args;
    struct product_channel_msg msg = {0};

    if (!(tool_is_ascend950_A_K_0_8(ctx) || tool_is_ascend950_pc16(ctx) || tool_is_ascend950_A_K_0_0(ctx))) {
        hccn_err("This product not support.");
        return TOOL_UNSUPPORT_BOARD;
    }

    info->optical_index = ctx->optical_id;
    SET_PRODUCT_MSG(msg, info, sizeof(struct optical_test_t), &esd_supported, sizeof(esd_supported));
    ret = product_host_device_channel(ctx, CMD_OPTICAL_ESD_SUPPORT_CHECK, &msg);
    info->optical_index = ctx->optical_id;
    CHK_PRT_RETURN(ret != 0, hccn_err("Check ESD support failed. (ret=%d)", ret), ret);

    if (esd_supported == ESD_ERR_XSFP_EMPTY || esd_supported == ESD_ERR_XSFP_UNAVAILABLE) {
        hccn_err("Optical unpresent. (optical_id=%d)", ctx->optical_id);
        return TOOL_XSFP_UNPRESENT_ERR;
    }

    if (esd_supported == ESD_ERR_NOT_SUPPORTED) {
        hccn_err("Optical does not support ESD. (optical_id=%d)", ctx->optical_id);
        return TOOL_UNSUPPORT_XSFP;
    }

    if (esd_supported == ESD_ERR_XSTP_NOT_INIT) {
        hccn_err("Optical not init. (optical_id=%d)", ctx->optical_id);
        return TOOL_TARGET_OBJECT_UNINIT;
    }

    return 0;
}

static int tool_optical_dfx_lock_oper(struct command_context *ctx, struct optical_test_t *info,
                                      struct product_channel_msg *msg, int cmd)
{
    int ret = 0;
    info->cmd = cmd;
    info->optical_index = ctx->optical_id;
    ret = product_host_device_channel(ctx, CMD_OPTICAL_DFX_LOCK_OPER, msg);
    info->optical_index = ctx->optical_id;
    CHK_PRT_RETURN(ret != 0, hccn_err("ESD optical lock oper %d failed. (ret=%d)", cmd, ret), ret);
    return ret;
}

static int tool_optical_esd_test(struct command_context *ctx)
{
    int ret = 0;
    int ret_lock = 0;
    int ret_recover = 0;
    struct optical_test_t *info = (struct optical_test_t *)ctx->cmd_args;
    struct optical_esd_result_t esd_result = {0};
    struct product_channel_msg msg = {0};
    struct product_channel_msg msg_esd_test = {0};
    int peer_dev_id = get_peer_chip_id(ctx->dev_id);
    struct command_context peer_ctx = {0};
    optical_reset_result_e reset_result = OPTICAL_RESET_ERR;

    // root权限确认
    ret = hccn_check_usr_identify();
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d", ret, ctx->npu_info.logic_id),
        TOOL_PUBLIC_ROOT_UNSUPPORT);

    info->optical_index = ctx->optical_id;
    SET_PRODUCT_MSG(msg, info, sizeof(struct optical_test_t), &reset_result, sizeof(reset_result));

    (void)memcpy_s(&peer_ctx, sizeof(peer_ctx), ctx, sizeof(struct command_context));
    peer_ctx.npu_info.logic_id = peer_dev_id;

    // 提前检查ESD支持性：不支持时不失能端口，直接中止
    ret = tool_optical_esd_support_check(ctx);
    CHK_PRT_RETURN(ret != 0, hccn_err("ESD support check failed. (ret=%d)", ret), ret);

    // 确保peer device没有在进行测试，忽略UNINIT外的其他报错
    ret = tool_optical_esd_support_check(&peer_ctx);
    CHK_PRT_RETURN(ret == TOOL_TARGET_OBJECT_UNINIT, hccn_err("Peer ESD support check failed. (ret=%d)", ret),
                   TOOL_XSFP_PEER_UNINIT_ERR);

    // 获取锁，获取不到直接退出
    ret = tool_optical_dfx_lock_oper(ctx, info, &msg, OPTICAL_DFX_LOCK_GET);
    CHK_PRT_RETURN(ret == TOOL_PUBLIC_ENV_UNSUPPORT, hccn_err("ESD optical lock get failed. (ret=%d)", ret), ret);
    CHK_PRT_RETURN(ret != 0, hccn_err("ESD optical lock get failed. (ret=%d)", ret), TOOL_XSFP_LOCK_OP_ERR);

    // 失能端口，断lane电信号，两个NPU都需要
    ret = tool_port_and_lane_ctrl(ctx, &peer_ctx, info, &msg, OPTICAL_PORT_LANE_DOWN);
    if (ret != 0) {
        goto esd_recover;
    }

    // 使用独立msg_esd_test，避免复位光模块覆盖out_buf
    SET_PRODUCT_MSG(msg_esd_test, info, sizeof(struct optical_test_t), &esd_result, sizeof(esd_result));
    ret = product_host_device_channel(ctx, CMD_OPTICAL_ESD_TEST, &msg_esd_test);
    if (ret != 0) {
        hccn_err("ESD detection failed. (ret=%d)", ret);
        goto esd_recover;
    }
esd_recover:
    ret_lock = tool_optical_dfx_lock_oper(ctx, info, &msg, OPTICAL_DFX_LOCK_RELEASE);
    if (ret_lock != 0) {
        ret_lock = TOOL_XSFP_LOCK_OP_ERR;
    }
    ret_recover = esd_recover_optical(ctx, &peer_ctx, &msg, 0);
    if (ret_recover != 0) {
        hccn_err("ESD recover failed. (ret=%d)", ret_recover);
    }
    if (ret == 0 && ret_lock == 0 && ret_recover == 0) {
        (void)tool_optical_esd_print_result(&esd_result, ctx->npu_info.logic_id, ctx->optical_id);
    }
    return (ret != 0) ? ret : (ret_lock != 0 ? ret_lock : ret_recover);
}

static int tool_optical_esd_reset(struct command_context *ctx)
{
    int ret = 0, ret_lock = 0;
    struct optical_test_t *info = (struct optical_test_t *)ctx->cmd_args;
    struct product_channel_msg msg = {0};
    struct command_context peer_ctx = {0};
    int peer_dev_id = get_peer_chip_id(ctx->dev_id);
    optical_reset_result_e reset_result = OPTICAL_RESET_ERR;

    ret = memcpy_s(&peer_ctx, sizeof(peer_ctx), ctx, sizeof(struct command_context));
    CHK_PRT_RETURN(ret != 0, hccn_err("memcpy peer_ctx failed. (ret=%d)", ret), ret);
    peer_ctx.npu_info.logic_id = peer_dev_id;

    info->optical_index = ctx->optical_id;
    SET_PRODUCT_MSG(msg, info, sizeof(struct optical_test_t), &reset_result, sizeof(reset_result));

    // root权限确认
    ret = hccn_check_usr_identify();
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d", ret, ctx->npu_info.logic_id),
        TOOL_PUBLIC_ROOT_UNSUPPORT);

    // 检查光模块状态
    ret = tool_optical_esd_support_check(ctx);
    CHK_PRT_RETURN(ret != 0, hccn_err("ESD support check failed. (ret=%d)", ret), ret);

    // 确保peer device没有在进行测试，忽略UNINIT外的其他报错
    ret = tool_optical_esd_support_check(&peer_ctx);
    CHK_PRT_RETURN(ret == TOOL_TARGET_OBJECT_UNINIT, hccn_err("Peer ESD support check failed. (ret=%d)", ret),
                   TOOL_XSFP_PEER_UNINIT_ERR);

    // 先获取锁, 不允许空释放锁
    ret = tool_optical_dfx_lock_oper(ctx, info, &msg, OPTICAL_DFX_LOCK_GET);
    CHK_PRT_RETURN(ret == TOOL_PUBLIC_ENV_UNSUPPORT, hccn_err("ESD reset optical lock get failed. (ret=%d)", ret), ret);
    // 无论获取锁成功或失败都释放锁，避免锁无法释放卡死
    ret_lock = tool_optical_dfx_lock_oper(ctx, info, &msg, OPTICAL_DFX_LOCK_RELEASE);
    if (ret_lock != 0) {
        ret_lock = TOOL_XSFP_LOCK_OP_ERR;
    }

    ret = esd_recover_optical(ctx, &peer_ctx, &msg, 1);
    if (ret != 0) {
        hccn_err("ESD recover failed. (ret=%d)", ret);
    }
    return ret_lock != 0 ? ret_lock : ret;
}

static int tool_optical_reset(struct command_context *ctx)
{
    int ret = 0;
    struct optical_test_t *info = (struct optical_test_t *)ctx->cmd_args;
    optical_reset_result_e reset_result = OPTICAL_RESET_ERR;
    struct product_channel_msg msg = {0};
    const char *reset_type_msg = info->cmd == OPTICAL_RESET_SOFT ? "soft" : "hard";

    // root权限确认
    ret = hccn_check_usr_identify();
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d", ret, ctx->npu_info.logic_id),
        TOOL_PUBLIC_ROOT_UNSUPPORT);

    CHK_PRT_RETURN(ret != 0, hccn_info("User aborts command"), ret);

    info->optical_index = ctx->optical_id;
    SET_PRODUCT_MSG(msg, info, sizeof(struct optical_test_t), &reset_result, sizeof(reset_result));
    ret = product_host_device_channel(ctx, info->test_mode, &msg);
    if (ret != 0) {
        hccn_err("failed to reset optical. (type=%s, ret=%d)", reset_type_msg, ret);
    } else {
        hccn_info("reset optical result returned. (type=%s)", reset_type_msg);
        ret = tool_optical_reset_print_result(reset_result);
    }
    return ret;
}

static int tool_print_optical_info(struct command_context *ctx, optical_power_result_t *power_result)
{
    enum optical_test_result_e task_status = power_result->task_status;
    char *cur_power_status = "unknown";
    if (power_result->power_status == OPTICAL_HIGH_POWER) {
        cur_power_status = "high power";
    } else if (power_result->power_status == OPTICAL_LOW_POWER) {
        cur_power_status = "low power";
    }

    if (task_status == OPTICAL_TEST_SUCC) {
        TOOL_PRINT_INFO("optical set power mode success, current power mod is %s.\n", cur_power_status);
        return TOOL_EXE_SUCCESS;
    } else if (task_status == OPTICAL_TEST_FAIL) {
        hccn_err("optical set power mode failed.");
        return TOOL_INNER_ERR;
    } else if (task_status == OPTICAL_TEST_TIMEOUT) {
        hccn_err("optical set power mode task timeout.");
        return TOOL_INNER_ERR;
    } else {
        hccn_err("optical set power mode unknown error.");
        return TOOL_INNER_ERR;
    }
}

static int tool_optical_power_mode(struct command_context *ctx)
{
    int ret = 0;
    struct product_channel_msg msg = {0};
    struct optical_test_t *info = (struct optical_test_t *)ctx->cmd_args;
    info->optical_index = ctx->optical_id;

    optical_power_result_t power_result = {0};
    SET_PRODUCT_MSG(msg, info, sizeof(struct optical_test_t), &power_result, sizeof(optical_power_result_t));
    ret = product_host_device_channel(ctx, CMD_OPTICAL_SET_POWER_MODE, &msg);
    if (ret != 0) {
        hccn_err("product_host_device_channel failed. (ret=%d)", ret);
        return ret;
    }
    ret = tool_print_optical_info(ctx, &power_result);
    if (ret != 0) {
        hccn_err("tool_print_optical_info failed. (ret=%d)", ret);
        return ret;
    }
    return ret;
}

static int tool_optical_dump_reg(struct command_context *ctx)
{
    int ret = 0;
    struct product_channel_msg msg = {0};
    struct optical_test_t *info = (struct optical_test_t *)ctx->cmd_args;
    info->optical_index = ctx->optical_id;

    unsigned char reg_buf[XSFP_PAGE_REG_MAX_LENGTH] = {0};
    if (info->dump_page_id != 0xFFFFFFFF) {
        SET_PRODUCT_MSG(msg, info, sizeof(struct optical_test_t), reg_buf, sizeof(reg_buf));
    } else {
        SET_PRODUCT_MSG(msg, info, sizeof(struct optical_test_t), NULL, 0);
    }
    ret = product_host_device_channel(ctx, CMD_OPTICAL_OPERATE_DUMP_REG, &msg);
    if (ret == 0 && info->dump_page_id != 0xFFFFFFFF) {
        ret = tool_optical_show_page_info(info, reg_buf);
    }
    return ret;
}

static int optical_assign_tx_signal(struct optical_test_t *info, value_union *type_val)
{
    info->test_mode = CMD_OPTICAL_TX_SIGNAL;
    if (strcmp(type_val->str_val, "enable") == 0) {
        info->cmd = OPTICAL_TX_SIGNAL_ENABLE;
    } else if (strcmp(type_val->str_val, "disable") == 0) {
        info->cmd = OPTICAL_TX_SIGNAL_DISABLE;
    } else {
        hccn_err("Invalid operation.");
        return TOOL_PRIVATE_ARGS_VALUE_ERR;
    }
    return 0;
}

static int optical_assign_dump_page(struct optical_test_t *info, value_union *type_val)
{
    const char *page_str = type_val->str_val;
    if (!info || !page_str) {
        hccn_err("Invalid input: info or page_str is null.");
        return TOOL_INNER_ERR;
    }

    // 1. 设置测试模式
    info->test_mode = CMD_OPTICAL_OPERATE_DUMP_REG;

    // 2. 处理 "all" 情况
    if (strcmp(page_str, "all") == 0) {
        info->cmd = OPTICAL_DUMP_REG_ALL;
        info->dump_page_id = 0xFFFFFFFF;
        return 0;
    }

    // 3. 处理十六进制页号 (0x00 - 0xFF)
    char *p_end_str = NULL;
    unsigned long page_id = strtoul(page_str, &p_end_str, NUMBER_HEX);
    // 校验：
    // - p_end_str 必须指向字符串结束符，说明整个字符串都被解析了
    // - 值必须在 0x00 到 0xFF 之间
    if (*p_end_str != '\0' || page_id > 0xFF) {
        hccn_err("Invalid page id: '%s'. Must be 0x00-0xFF or 'all'.", page_str);
        return TOOL_INNER_ERR;
    }

    // 4. 正常设置
    info->cmd = OPTICAL_DUMP_REG_SPECIFIED;
    info->dump_page_id = (unsigned int)page_id;

    return 0;
}

static int optical_assign_loopback(struct optical_test_t *info, value_union *type_val)
{
    info->test_mode = CMD_OPTICAL_OPERATE_LOOPBACK;
    info->loopback_mode = type_val->int_val;
    return 0;
}

static int optical_assign_reset(struct optical_test_t *info, value_union *type_val)
{
    info->test_mode = CMD_OPTICAL_RESET;
    if (strcmp(type_val->str_val, "soft_reset") == 0) {
        info->cmd = OPTICAL_RESET_SOFT;
    } else if (strcmp(type_val->str_val, "hard_reset") == 0) {
        info->cmd = OPTICAL_RESET_HARD;
    } else {
        hccn_err("Invalid operation.");
        return TOOL_PRIVATE_ARGS_VALUE_ERR;
    }
    return 0;
}

static int optical_assign_power(struct optical_test_t *info, value_union *type_val)
{
    info->test_mode = CMD_OPTICAL_SET_POWER_MODE;
    if (strcmp(type_val->str_val, "enable") == 0) {
        info->cmd = OPTICAL_HIGH_POWER_ENABLE;
    } else if (strcmp(type_val->str_val, "disable") == 0) {
        info->cmd = OPTICAL_HIGH_POWER_DISABLE;
    } else {
        hccn_err("Invalid operation.");
        return TOOL_PRIVATE_ARGS_VALUE_ERR;
    }
    return 0;
}

int optical_assign_esd(struct optical_test_t *info, value_union *type_val)
{
    if (strcmp(type_val->str_val, "test") == 0) {
        info->test_mode = CMD_OPTICAL_ESD_TEST;
    } else if (strcmp(type_val->str_val, "reset") == 0) {
        info->test_mode = CMD_OPTICAL_ESD_RESET;
    } else {
        return TOOL_PRIVATE_ARGS_VALUE_ERR;
    }
    return 0;
}

static int optical_assign_log_mode(struct optical_test_t *info, value_union *type_val)
{
    info->test_mode = CMD_DUMP_XSFP_LOG;
    if (strcmp(type_val->str_val, "log_dump") == 0) {
        info->cmd = OPTICAL_LOG_DUMP;
    } else {
        hccn_err("Invalid log mode: %s. Use log_dump.", type_val->str_val);
        return TOOL_PRIVATE_ARGS_VALUE_ERR;
    }
    return 0;
}

static int optical_assign_log_stop(struct optical_test_t *info, value_union *type_val)
{
    (void)type_val;
    info->test_mode = CMD_DUMP_XSFP_LOG;
    info->cmd = OPTICAL_LOG_STOP;
    return 0;
}

static struct {
    char *arg_opt;
    int (*func)(struct optical_test_t *info, value_union *type_val);
} g_optical_test_parser[] = {
    {"-tx_signal", optical_assign_tx_signal},
    {"-dump_page", optical_assign_dump_page},
    {"-loopback_mode", optical_assign_loopback},
    {"-reset_mode", optical_assign_reset},
    {"-high_power", optical_assign_power},
    {"-esd", optical_assign_esd},
    {"-m", optical_assign_log_mode},
    {"-stop", optical_assign_log_stop},
};

int optical_assign_test(struct optical_test_t *info, struct sub_option_entry *opt, value_union *type_val)
{
    // 后面用于处理Test命令行，只支持同时执行一个命令
    // 如果已经指定了其他命令，则返回错误
    if (info->test_mode != 0) {
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }

    for (int i = 0; i < (int)ARRAY_SIZE(g_optical_test_parser); i++) {
        if (strcmp(opt->name, g_optical_test_parser[i].arg_opt) == 0) {
            return g_optical_test_parser[i].func(info, type_val);
        }
    }

    hccn_err("Invalid operation.");
    return TOOL_INNER_ERR;
}

int parse_dump_page(struct optical_test_t *info, const char *page_str)
{
    if (!info || !page_str) {
        hccn_err("Invalid input: info or page_str is null.");
        return TOOL_INNER_ERR;
    }

    // 1. 设置测试模式
    info->test_mode = CMD_OPTICAL_OPERATE_DUMP_REG;

    // 2. 处理 "all" 情况
    if (strcmp(page_str, "all") == 0) {
        info->cmd = OPTICAL_DUMP_REG_ALL;
        info->dump_page_id = 0xFFFFFFFF;
        return 0;
    }

    // 3. 处理十六进制页号 (0x00 - 0xFF)
    char *p_end_str = NULL;
    unsigned long page_id = strtoul(page_str, &p_end_str, NUMBER_HEX);
    // 校验：
    // - p_end_str 必须指向字符串结束符，说明整个字符串都被解析了
    // - 值必须在 0x00 到 0xFF 之间
    if (*p_end_str != '\0' || page_id > 0xFF) {
        hccn_err("Invalid page id: '%s'. Must be 0x00-0xFF or 'all'.", page_str);
        return TOOL_INNER_ERR;
    }

    // 4. 正常设置
    info->cmd = OPTICAL_DUMP_REG_SPECIFIED;
    info->dump_page_id = (unsigned int)page_id;

    return 0;
}

int change_ctx_master_logicid(struct command_context *ctx)
{
    int ret;
    int temp_phy_id;
    unsigned int temp_logic_id = 0;
    if (ctx->dev_id % MUTUAL_AID_DEV_NUM == 0) {
        temp_phy_id = ctx->dev_id + 1;
        ret = dsmi_get_logicid_from_phyid(temp_phy_id, &temp_logic_id);
        ctx->npu_info.logic_id = (int)temp_logic_id;
        if (ret != 0) {
            hccn_err("Failed to get logicid from phyid. (phy_id=%d; ret=%d)", temp_phy_id, ret);
            return ret;
        }
    } else {
        temp_phy_id = ctx->dev_id - 1;
        ret = dsmi_get_logicid_from_phyid(temp_phy_id, &temp_logic_id);
        ctx->npu_info.logic_id = (int)temp_logic_id;
        if (ret != 0) {
            hccn_err("Failed to get logicid from phyid. (phy_id=%d; ret=%d)", temp_phy_id, ret);
            return ret;
        }
    }
    return 0;
}

static int tool_optical_loopback(struct command_context *ctx)
{
    int ret = 0;
    struct product_channel_msg msg = {0};
    struct optical_test_t *info = (struct optical_test_t *)ctx->cmd_args;
    int org_dev_id = ctx->npu_info.logic_id;
    info->optical_index = ctx->optical_id;
    SET_PRODUCT_MSG(msg, info, sizeof(struct optical_test_t), NULL, 0);
    ret = product_host_device_channel(ctx, CMD_OPTICAL_OPERATE_LOOPBACK, &msg);
    if (ret != 0) {
        hccn_err("set optical loopback failed. (ret=%d)", ret);
        return ret;
    }

    // 下发主控NPU的DLPHY LOOPBACK
    ret = product_host_device_channel(ctx, CMD_SET_DLPHY_LOOPBACK_MODE, &msg);
    if (ret != 0) {
        hccn_err("set dlphy loopback failed. (npu_logic_id=%d, ret=%d)", ctx->npu_info.logic_id, ret);
        return ret;
    }

    // 下发从控NPU的DLPHY LOOPBACK 需修改传入id
    ret = change_ctx_master_logicid(ctx);
    if (ret != 0) {
        hccn_err("change ctx master logicid failed. (ret=%d)", ret);
        ctx->npu_info.logic_id = org_dev_id;
        return 0;
    }

    ret = product_host_device_channel(ctx, CMD_SET_DLPHY_LOOPBACK_MODE, &msg);
    if (ret != 0) {
        hccn_err("set dlphy loopback failed. (npu_logic_id=%d, ret=%d)", ctx->npu_info.logic_id, ret);
        ctx->npu_info.logic_id = org_dev_id;
        return ret;
    }

    // 恢复原本ctx的传入id
    ctx->npu_info.logic_id = org_dev_id;
    return ret;
}

static int tool_get_optical_silk_num(struct command_context *ctx, char *out, size_t out_size)
{
    int slot_idx;
    int slot_num;
    struct optical_id_silk_screen_num_map(*silk_map)[OPTICAL_NUM];

    if (ctx == NULL || out == NULL || out_size == 0) {
        return TOOL_USER_INPUT_PARAM_ERR;
    }

    if (tool_is_ascend950_pc16(ctx) == true) {
        silk_map = g_optical_id_silk_screen_num_map_pc16;
        slot_idx = ctx->slot_id % DEV_NUM_PER_LEVEL_PC16;
        slot_num = DEV_NUM_PER_LEVEL_PC16;
    } else {
        silk_map = tool_is_ascend950_A_K_0_0(ctx) ? g_optical_id_silk_screen_num_map_0_0 :
                                                    g_optical_id_silk_screen_num_map_0_8;
        slot_idx = ctx->slot_id % DEV_NUM_PER_LEVEL;
        slot_num = CHIP_NUM;
    }

    if (slot_idx < 0 || slot_idx >= slot_num) {
        hccn_err("get optical silk num: invalid slot_id. (slot_id=%d)", ctx->slot_id);
        return TOOL_USER_INPUT_PARAM_ERR;
    }

    for (int i = 0; i < OPTICAL_NUM; i++) {
        if (silk_map[slot_idx][i].optical_id == (unsigned int)ctx->optical_id &&
            silk_map[slot_idx][i].screen_num[0] != '\0') {
            if (snprintf_s(out, out_size, out_size, "%s", silk_map[slot_idx][i].screen_num) < 0) {
                return TOOL_USER_INPUT_PARAM_ERR;
            }
            return 0;
        }
    }

    hccn_err("get optical silk num: no mapping found. (optical_id=%d, slot_id=%d)", ctx->optical_id, ctx->slot_id);
    return TOOL_USER_INPUT_PARAM_ERR;
}

static int tool_get_current_date_str(char *out, size_t out_size)
{
    time_t now;
    struct tm tm_now;

    now = time(NULL);
    if (now == (time_t)(-1) || localtime_r(&now, &tm_now) == NULL) {
        return TOOL_USER_INPUT_PARAM_ERR;
    }
    if (strftime(out, out_size, "%Y%m%d%H%M", &tm_now) == 0) {
        return TOOL_USER_INPUT_PARAM_ERR;
    }
    return 0;
}

static int tool_poll_rdfx_until_complete(struct command_context *ctx, xsfp_log_dump_state_e *state,
                                         unsigned int max_poll_count, unsigned int poll_interval_ms)
{
#define MS_PER_US 1000
    int ret;
    unsigned int poll_count = 0;
    unsigned char rdfx_state;
    unsigned int total_size;

    while (poll_count < max_poll_count) {
        ret = dsmi_get_rdfx_log_dump_progress(ctx, (unsigned int)ctx->optical_id, &rdfx_state, &total_size);
        if (ret != 0) {
            return ret;
        }
        if (rdfx_state == RDFX_LOG_DUMP_COMPLETE) {
            *state = XSFP_LOG_DUMP_COMPLETE;
            return 0;
        }
        if (rdfx_state == RDFX_LOG_DUMP_FAILED) {
            *state = XSFP_LOG_DUMP_FAILED;
            return TOOL_INNER_ERR;
        }
        if (rdfx_state == RDFX_LOG_DUMP_ABORTED) {
            *state = XSFP_LOG_DUMP_ABORTED;
            return 0;
        }
        *state = XSFP_LOG_DUMP_IN_PROGRESS;
        poll_count++;
        usleep(poll_interval_ms * MS_PER_US);
    }
    return TOOL_TIMEOUT_ERR;
}

static int tool_start_log_dump_and_poll(struct command_context *ctx, unsigned char file_type,
                                        xsfp_log_dump_state_e *state)
{
#define TOOL_MAX_POLL_COUNT 1200
#define TOOL_POLL_INTERVAL_MS 1000
    int ret;

    ret = dsmi_xsfp_log_dump(ctx, (unsigned int)ctx->optical_id, file_type, state);
    if (ret != 0) {
        hccn_err("dsmi_xsfp_log_dump failed. (optical_id=%d, ret=%d)\n", ctx->optical_id, ret);
        return ret;
    }

    ret = tool_poll_rdfx_until_complete(ctx, state, TOOL_MAX_POLL_COUNT, TOOL_POLL_INTERVAL_MS);
    return ret;
}

static int tool_write_packet_to_file(struct command_context *ctx, FILE *fp, xsfp_log_dump_rsp *rsp,
                                     unsigned int packet_index, unsigned int *total_written)
{
    size_t write_ret = fwrite(rsp->log_data, 1, rsp->current_size, fp);
    if (write_ret != rsp->current_size) {
        hccn_err("write log data failed. (expected=%u, written=%zu, packet=%u)\n", rsp->current_size, write_ret,
                 packet_index);
        return TOOL_INNER_ERR;
    }
    *total_written += (unsigned int)write_ret;
    return 0;
}

static int tool_read_one_packet(struct command_context *ctx, char *log_buf, size_t buf_size, unsigned int packet_index)
{
    int ret;
    unsigned int data_size = 0;

    (void)memset_s(log_buf, buf_size, 0, buf_size);
    ret = dsmi_get_xsfp_log_dump_data(ctx, (unsigned int)ctx->optical_id, log_buf, buf_size, &data_size);
    if (ret != 0) {
        hccn_err("read log data failed. (optical_id=%d, ret=%d, packet=%u)\n", ctx->optical_id, ret, packet_index);
    }
    return ret;
}

static int tool_read_and_save_packets(struct command_context *ctx, FILE *fp, unsigned int *total_written)
{
    int ret;
    char *log_buf = NULL;
    unsigned int packet_index = 0;

    log_buf = malloc(sizeof(xsfp_log_dump_rsp) + XSFP_LOG_ONE_PACKET_SIZE);
    if (log_buf == NULL) {
        hccn_err("tool_read_and_save_packets: malloc failed.\n");
        return TOOL_ENOMEM;
    }

    while (1) {
        ret = tool_read_one_packet(ctx, log_buf, sizeof(xsfp_log_dump_rsp) + XSFP_LOG_ONE_PACKET_SIZE, packet_index);
        if (ret != 0) {
            goto free_buf;
        }

        xsfp_log_dump_rsp *rsp = (xsfp_log_dump_rsp *)log_buf;
        if (rsp->current_size > 0) {
            ret = tool_write_packet_to_file(ctx, fp, rsp, packet_index, total_written);
            if (ret != 0) {
                goto free_buf;
            }
        }

        if (!rsp->has_more) {
            break;
        }
        packet_index++;
    }

free_buf:
    free(log_buf);
    return ret;
}

static int tool_optical_log_dump_one_type(struct command_context *ctx, unsigned char file_type, char *save_path)
{
    int ret;
    xsfp_log_dump_state_e state = XSFP_LOG_DUMP_IDLE;
    FILE *fp = NULL;
    unsigned int total_written = 0;

    ret = tool_start_log_dump_and_poll(ctx, file_type, &state);
    if (ret != 0) {
        return ret;
    }

    if (state == XSFP_LOG_DUMP_ABORTED) {
        TOOL_PRINT_INFO("Optical module log dump type 0x%02X aborted. (optical_id=%d)", file_type, ctx->optical_id);
        return TOOL_EXE_USER_ABORT_CMD_ERR;
    }

    fp = fopen(save_path, "wb");
    if (fp == NULL) {
        hccn_err("tool_optical_log_dump_one_type: open save file failed.(path=%s, errno=%d)\n", save_path, errno);
        return TOOL_ENOMEM;
    }
    ret = tool_read_and_save_packets(ctx, fp, &total_written);
    (void)fclose(fp);

    if (ret == 0) {
        hccn_info("tool_optical_log_dump_one_type: complete. "
                  "(optical_id=%d, save_path=%s, total_written=%u bytes)\n",
                  ctx->optical_id, save_path, total_written);
    }

    return ret;
}

static int tool_optical_log_make_save_path(struct command_context *ctx, const char *tag, char *save_path,
                                           size_t path_size)
{
    int ret;
    char silk_num[TOOL_SILK_NUM_LEN] = {0};
    char date_str[TOOL_DATE_STR_LEN] = {0};

    if (ctx == NULL || tag == NULL || save_path == NULL || path_size == 0) {
        return TOOL_USER_INPUT_PARAM_ERR;
    }

    ret = tool_get_optical_silk_num(ctx, silk_num, sizeof(silk_num));
    if (ret != 0) {
        hccn_err("get optical silk num failed. (ret=%d)", ret);
        return ret;
    }

    ret = tool_get_current_date_str(date_str, sizeof(date_str));
    if (ret != 0) {
        hccn_err("get current date failed. (ret=%d)", ret);
        return ret;
    }

    ret = snprintf_s(save_path, path_size, path_size, "%s/%s_from_npu_%d_%s_%s.log", TOOL_LOG_DIR, silk_num,
                     ctx->slot_id, date_str, tag);
    if (ret <= 0) {
        hccn_err("optical make save path failed.\n");
        return TOOL_INNER_ERR;
    }
    return 0;
}

static int check_xsfp_valid(int optical_id, xsfp_module_info *xsfp_info)
{
    char vendor[VENDOR_NAME_LEN + 1] = {0};
    (void)memcpy_s(vendor, VENDOR_NAME_LEN + 1, xsfp_info->manufacture_data.vendor_name, VENDOR_NAME_LEN);
    vendor[VENDOR_NAME_LEN] = '\0';

    if (xsfp_info->config_data.master_xsfp_present != 1) {
        hccn_info("xsfp not present. (optical_id=%d)", optical_id);
        return TOOL_XSFP_UNPRESENT_ERR;
    }
    if (xsfp_info->base_data.optical_type == XSFP_PRODUCT_OSFP_ACC) {
        hccn_info("acc not support.(optical_id=%d, type=%d)", optical_id, xsfp_info->base_data.optical_type);
        return TOOL_UNSUPPORT_XSFP;
    }
    if (strncmp(vendor, "HUAWEI", strlen("HUAWEI")) != 0) {
        hccn_info("xsfp not support. (optical_id=%d, vendor_name=%s)", optical_id, vendor);
        return TOOL_UNSUPPORT_XSFP;
    }
    return 0;
}

static int tool_optical_log_dump(struct command_context *ctx)
{
    int ret = 0;
    char type_tag[FILE_TYPE_TAG_LEN] = {0};
    char save_path[FILE_MAX_PATH_LEN] = {0};
    bool is_lpo = false;
    xsfp_module_info xsfp_info = {0};
    unsigned char file_type = 0;
    unsigned char file_type_array[XSFP_LOG_FILE_TYPE_COUNT] = {XSFP_LOG_FILE_TYPE_07, XSFP_LOG_FILE_TYPE_19,
                                                               XSFP_LOG_FILE_TYPE_0D, XSFP_LOG_FILE_TYPE_0C};

    ret = tool_get_optical_info_by_logic_id(ctx, ctx->optical_id, &xsfp_info);
    if (ret != 0) {
        hccn_err("get optical info failed. (optical_id=%d, ret=%d)", ctx->optical_id, ret);
        return ret;
    }
    is_lpo = (xsfp_info.base_data.optical_type == XSFP_PRODUCT_LPO);
    ret = check_xsfp_valid(ctx->optical_id, &xsfp_info);
    if (ret != 0) {
        return ret;
    }
    for (int i = 0; i < XSFP_LOG_FILE_TYPE_COUNT; i++) {
        file_type = file_type_array[i];
        if (is_lpo && (file_type == XSFP_LOG_FILE_TYPE_0D || file_type == XSFP_LOG_FILE_TYPE_0C)) {
            hccn_info("skip file type 0x%02X for LPO module.(optical_id=%d)\n", file_type, ctx->optical_id);
            continue;
        }
        ret = snprintf_s(type_tag, FILE_TYPE_TAG_LEN, sizeof(type_tag), "%02X", file_type);
        if (ret < 0) {
            hccn_err("sprintf_s cmd failed. (ret=%d).\n", ret);
            return ret;
        }
        ret = tool_optical_log_make_save_path(ctx, type_tag, save_path, sizeof(save_path));
        if (ret != 0) {
            return ret;
        }
        TOOL_PRINT_INFO("Dumping log file type 0x%02X to %s...", file_type, save_path);
        ret = tool_optical_log_dump_one_type(ctx, file_type, save_path);
        if (ret != 0 && ret != TOOL_EXE_USER_ABORT_CMD_ERR) {
            hccn_err("dump log file type 0x%02X failed. (ret=%d)", file_type, ret);
            return ret;
        }
        if (ret == TOOL_EXE_USER_ABORT_CMD_ERR) {
            TOOL_PRINT_INFO("Log dump interrupted by stop command.");
            return 0;
        }
        TOOL_PRINT_INFO("Log file type 0x%02X dumped successfully to %s", file_type, save_path);
    }
    TOOL_PRINT_INFO("All log files dumped successfully");
    return 0;
}

static int tool_optical_log_stop(struct command_context *ctx)
{
    int ret;

    ret = dsmi_stop_xsfp_log_dump(ctx, (unsigned int)ctx->optical_id);
    if (ret != 0) {
        hccn_err("stop log dump failed. (optical_id=%d, ret=%d)", ctx->optical_id, ret);
        return ret;
    }
    TOOL_PRINT_INFO("Stop log dump success.");
    return 0;
}

int tool_optical_log_dump_exec(struct command_context *ctx)
{
    struct optical_param_t *param = (struct optical_param_t *)ctx->cmd_args;
    if (param == NULL) {
        hccn_err("get invalid param.\n");
        return TOOL_PRIVATE_ARGS_NUM_ERR;
    }
    if (!(tool_is_ascend950_A_K_0_8(ctx) || tool_is_ascend950_pc16(ctx) || tool_is_ascend950_A_K_0_0(ctx))) {
        hccn_err("This product not support.\n");
        return TOOL_UNSUPPORT_BOARD;
    }

    switch (param->info.cmd) {
        case OPTICAL_LOG_DUMP:
            return tool_optical_log_dump(ctx);
        case OPTICAL_LOG_STOP:
            return tool_optical_log_stop(ctx);
        default:
            return TOOL_USER_INPUT_PARAM_ERR;
    }
}

static int tool_optical_exec_by_mode(struct optical_test_t *info, struct command_context *ctx,
                                     struct product_channel_msg *msg)
{
    int ret = 0;

    switch (info->test_mode) {
        case CMD_OPTICAL_TX_SIGNAL:
            SET_PRODUCT_MSG(*msg, info, sizeof(struct optical_test_t), NULL, 0);
            ret = product_host_device_channel(ctx, CMD_OPTICAL_TX_SIGNAL, msg);
            break;
        case CMD_OPTICAL_OPERATE_DUMP_REG:
            ret = tool_optical_dump_reg(ctx);
            break;
        case CMD_OPTICAL_OPERATE_LOOPBACK:
            ret = tool_optical_loopback(ctx);
            break;
        case CMD_OPTICAL_RESET:
            ret = tool_optical_reset(ctx);
            break;
        case CMD_OPTICAL_SET_POWER_MODE:
            ret = tool_optical_power_mode(ctx);
            break;
        case CMD_OPTICAL_ESD_TEST:
            ret = tool_optical_esd_test(ctx);
            break;
        case CMD_OPTICAL_ESD_RESET:
            ret = tool_optical_esd_reset(ctx);
            break;
#ifndef ENABLE_EQUIPMENT
        case CMD_DUMP_XSFP_LOG:
            ret = tool_optical_log_dump_exec(ctx);
            break;
#endif
        default:
            return TOOL_INNER_ERR;
    }

    return ret;
}

int tool_test_optical_exec(struct command_context *ctx)
{
    int ret = 0;
    struct product_channel_msg msg = {0};
    struct optical_param_t *param = (struct optical_param_t *)ctx->cmd_args;
    struct optical_test_t *info = NULL;

    CHK_PRT_RETURN(param == NULL, hccn_err("get invalid param.\n"), TOOL_PRIVATE_ARGS_NUM_ERR);
    info = &param->info;

    if (info->test_mode != CMD_OPTICAL_OPERATE_DUMP_REG) {
        ret = optical_confirm_required(info);
    }
    if (ret != 0) {
        hccn_err("hccn tool command aborts by user. (set optical mode)");
        return ret;
    }

    info->optical_index = ctx->optical_id;
    ret = tool_optical_exec_by_mode(info, ctx, &msg);
    if (ret != 0) {
        hccn_err("optical send channel message failed. (ret=%d)", ret);
    }

    return ret;
}
