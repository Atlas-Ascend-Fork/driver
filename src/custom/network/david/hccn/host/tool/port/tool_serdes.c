/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "ds_data.h"
#include "hccn_log.h"
#include "tool_cmd_parse.h"
#include "tool_lib.h"
#include "tool_comm.h"
#include "tool_cmd_err.h"
#include "comm_err.h"

#include "tool_table.h"
#include "serdes_com.h"
#include "tool_serdes.h"

#define SERDES_LOOPBACK_MODE_NAME_NONE "none"
#define SERDES_LOOPBACK_MODE_NAME_PARALLEL_IN "parallel_inner"

static struct sub_option_entry serdes_loopback_opts_param[] = {
    {"-loopback_mode", ARG_TYPE_STR, parse_str, MODE_SET, MODE_SET, true, .range.str_range = {MAX_STR_VAL_LEN}},
};

#define SERDES_LOOPBACK_MODE_OPT_INDEX 0

static int tool_get_serdes_loopback(struct command_context *ctx, const char **loopback_mode_string);

static int tool_serdes_info_common(struct command_context *ctx, unsigned int sds_type, void *info, size_t size)
{
    int ret;
    struct product_channel_msg msg = {0};

    (void)memset_s(info, size, 0, size);
    SET_PRODUCT_MSG(msg, &sds_type, sizeof(unsigned int), info, size);

    ret = product_host_device_channel(ctx, CMD_GET_SERDES, &msg);
    if (ret) {
        hccn_err("tool get serdes info failed. (sds_type=%u, ret=%d)", sds_type, ret);
    }
    return ret;
}

static int tool_get_serdes_snr(struct command_context *ctx, struct serdes_info_t *data, size_t size)
{
    return tool_serdes_info_common(ctx, SERDES_SNR_INFO, (void *)data, size);
}

static int tool_get_serdes_tx_fir(struct command_context *ctx, struct serdes_info_t *data, size_t size)
{
    return tool_serdes_info_common(ctx, SERDES_TX_FIR_INFO, (void *)data, size);
}
// clang-format off
/* 不支持环回的形态不建 Loopback 列 */
static int serdes_table_alloc(unsigned int count, bool show_loopback)
{
    if (show_loopback) {
        return malloc_table_advance("IUP", count, TOOL_TABLE_COL_8,
                                    "Lane",      TYPE_CHAR,
                                    "snr",       TYPE_UINT,
                                    "fir pre2",  TYPE_INT,
                                    "fir pre1",  TYPE_INT,
                                    "fir main",  TYPE_UINT,
                                    "fir post1", TYPE_INT,
                                    "fir post2", TYPE_INT,
                                    "Loopback",  TYPE_CHARS, TOOL_TABLE_CHARS_24);
    }
    return malloc_table_advance("IUP", count, TOOL_TABLE_COL_7,
                                "Lane",      TYPE_CHAR,
                                "snr",       TYPE_UINT,
                                "fir pre2",  TYPE_INT,
                                "fir pre1",  TYPE_INT,
                                "fir main",  TYPE_UINT,
                                "fir post1", TYPE_INT,
                                "fir post2", TYPE_INT);
}

static int serdes_table_fill_row(unsigned int row, struct command_context *ctx,
    const struct serdes_info_print_t *info, unsigned int lane, const char *loopback_mode_string)
{
    if (loopback_mode_string == NULL) {
        return SET_ENTIRE_ROW(row, ctx->npu_info.logic_id, ctx->udie_id, ctx->port_id, lane,
                              info->snr_info[row].snr,
                              info->tx_fir_info[row].tx_fir.fir_pre2,
                              info->tx_fir_info[row].tx_fir.fir_pre1,
                              info->tx_fir_info[row].tx_fir.fir_main,
                              info->tx_fir_info[row].tx_fir.fir_post1,
                              info->tx_fir_info[row].tx_fir.fir_post2);
    }
    return SET_ENTIRE_ROW(row, ctx->npu_info.logic_id, ctx->udie_id, ctx->port_id, lane,
                          info->snr_info[row].snr,
                          info->tx_fir_info[row].tx_fir.fir_pre2,
                          info->tx_fir_info[row].tx_fir.fir_pre1,
                          info->tx_fir_info[row].tx_fir.fir_main,
                          info->tx_fir_info[row].tx_fir.fir_post1,
                          info->tx_fir_info[row].tx_fir.fir_post2,
                          loopback_mode_string);
}

static int tool_print_serdes_info(struct command_context *ctx, struct serdes_info_print_t info,
    const char *loopback_mode_string)
{
    int ret;
    unsigned int i;
    unsigned int start = info.lane_start;
    unsigned int count = info.lane_cnt;

    ret = serdes_table_alloc(count, loopback_mode_string != NULL);
    if (ret) {
        hccn_err("alloc table show serdes failed.");
        return TOOL_TABLE_ERROR;
    }

    for (i = 0; (i < count) && (start + i) < PORT_LANE_CNT; i++) {
        ret += serdes_table_fill_row(i, ctx, &info, start + i, loopback_mode_string);
    }
    if (ret) {
        hccn_err("write table show serdes failed.");
        clean_table();
        return TOOL_TABLE_ERROR;
    }

    print_table();
    clean_table();
    return 0;
}

int tool_serdes_exec(struct command_context *ctx)
{
    int ret;
    struct serdes_info_t data = {0};
    struct serdes_info_print_t all = {0};
    const char *loopback_mode_string = "-";
    bool show_loopback = tool_is_ascend950_pc16(ctx);
    unsigned int port_type;

    /* -loopback_mode 为 SET 专属，GET 下出现即为参数错误 */
    if (ctx->mode == MODE_GET && (ctx->sub_opt_mask & HCCN_BIT(SERDES_LOOPBACK_MODE_OPT_INDEX)) != 0) {
        hccn_err("Invalid input: Option -loopback_mode is only allowed in set mode.");
        return TOOL_PRIVATE_ARGS_MISMATCH_MODE_ERR;
    }

    if (ctx->mode == MODE_SET) {
        /* serdes 环回能力仅开放给 PC16 形态，其他形态按未知命令处理 */
        CHK_PRT_RETURN(show_loopback != true,
            hccn_err("invalid main_cmd:%s", ctx->match_cmd->name), TOOL_PUBLIC_CMD_TYPE_ERR);
        return tool_serdes_loopback_exec(ctx);
    }

    /* serdes 环回能力仅开放给 PC16 形态，其他形态不查询环回状态 */
    if (show_loopback) {
        /* H2D/D2 1825 口不支持环回，不查询环回状态，回显 "-" */
        port_type = tool_get_port_type(ctx);
        if (port_type != NPU_PORT_INVALID && port_type != NPU_PORT_H2D && port_type != NPU_PORT_1825) {
            /* IMP 校准中环回查询会失败，降级为 "-" 继续读取 snr/tx_fir */
            ret = tool_get_serdes_loopback(ctx, &loopback_mode_string);
            if (ret) {
                hccn_warn("Get serdes loopback failed, skip it. (dev_id=%d; udie_id=%d; port_id=%d; ret=%d)",
                    ctx->dev_id, ctx->udie_id, ctx->port_id, ret);
            }
        }
    }

    ret = tool_get_serdes_snr(ctx, &data, sizeof(struct serdes_info_t));
    if (ret) {
        return ret;
    }
    memcpy_s(all.snr_info, sizeof(all.snr_info), data.info.snr_info, sizeof(all.snr_info));

    ret = tool_get_serdes_tx_fir(ctx, &data, sizeof(struct serdes_info_t));
    if (ret) {
        return ret;
    }
    memcpy_s(all.tx_fir_info, sizeof(all.tx_fir_info), data.info.tx_fir_info, sizeof(all.tx_fir_info));

    all.lane_start = data.lane_start;
    all.lane_cnt = data.lane_cnt;

    return tool_print_serdes_info(ctx, all, show_loopback ? loopback_mode_string : NULL);
}

void tool_serdes_help(struct command_context *ctx, unsigned int mode)
{
    /* 环回（-s）帮助信息仅 PC16 形态展示 */
    bool show_loopback_help = tool_is_ascend950_pc16(ctx);

    switch (mode) {
        case MODE_ALL:
            tool_serdes_help(ctx, MODE_GET);
            if (show_loopback_help) {
                tool_serdes_loopback_help(ctx, MODE_SET);
            }
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-serdes", "get serdes info");
            tool_print_npu_info(DEV_PORT_TYPE);
            break;
        case MODE_SET:
            if (show_loopback_help) {
                tool_serdes_loopback_help(ctx, MODE_SET);
            }
            break;
        default:
            break;
    }
}

void tool_get_serdes_loopback_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = serdes_loopback_opts_param;
    *count = ARRAY_SIZE_COMPUTE(serdes_loopback_opts_param);
}

void *alloc_serdes_loopback_args_init(void)
{
    return calloc(1, sizeof(struct serdes_loopback_cmd_args));
}

int serdes_loopback_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct serdes_loopback_cmd_args *loopback_arguments = (struct serdes_loopback_cmd_args *)args;

    if (strcmp(opt->name, "-loopback_mode") == 0) {
        if (strcmp(type_val->str_val, SERDES_LOOPBACK_MODE_NAME_NONE) == 0) {
            loopback_arguments->loopback_mode = SERDES_LOOPBACK_MODE_NONE;
        } else if (strcmp(type_val->str_val, SERDES_LOOPBACK_MODE_NAME_PARALLEL_IN) == 0) {
            loopback_arguments->loopback_mode = SERDES_LOOPBACK_MODE_PARALLEL_IN;
        } else {
            hccn_err("Invalid input: Option -loopback_mode supports one of the following modes: %s, %s.",
                SERDES_LOOPBACK_MODE_NAME_NONE, SERDES_LOOPBACK_MODE_NAME_PARALLEL_IN);
            return TOOL_PRIVATE_ARGS_VALUE_ERR;
        }
    }

    return 0;
}

/* serdes 环回能力仅开放给 PC16 形态 */
static int serdes_loopback_check_board_type(struct command_context *ctx)
{
    CHK_PRT_RETURN(tool_is_ascend950_pc16(ctx) != true,
        hccn_err("board type does not support serdes loopback. (dev_id=%d; udie_id=%d; port_id=%d)",
            ctx->dev_id, ctx->udie_id, ctx->port_id), TOOL_UNSUPPORT_BOARD);

    return 0;
}

/* H2D口、D2 1825口不支持环回能力 */
static int serdes_loopback_check_port_type(struct command_context *ctx)
{
    unsigned int port_type = tool_get_port_type(ctx);

    CHK_PRT_RETURN(port_type == NPU_PORT_INVALID,
        hccn_err("cannot judge port type. (dev_id=%d; udie_id=%d; port_id=%d)",
            ctx->dev_id, ctx->udie_id, ctx->port_id), TOOL_PUBLIC_ARGS_PORT_ERR);

    if (port_type == NPU_PORT_H2D || port_type == NPU_PORT_1825) {
        return TOOL_UNSUPPORT_PORT_TYPE;
    }

    return 0;
}

static int tool_set_serdes_loopback(struct command_context *ctx)
{
    struct serdes_loopback_cmd_args *loopback_arguments = (struct serdes_loopback_cmd_args *)ctx->cmd_args;
    struct product_channel_msg msg = {0};
    int ret;

    loopback_arguments->port_id = (unsigned int)ctx->port_id;
    SET_PRODUCT_MSG(msg, (char *)loopback_arguments, sizeof(struct serdes_loopback_cmd_args), NULL, 0);
    ret = product_host_device_channel(ctx, CMD_SET_SERDES_LOOPBACK, &msg);
    CHK_PRT_RETURN(ret != 0,
        hccn_err("set serdes loopback failed. (dev_id=%d; udie_id=%d; port_id=%d; mode=%u; ret=%d)",
            ctx->dev_id, ctx->udie_id, ctx->port_id, loopback_arguments->loopback_mode, ret), ret);

    return 0;
}

static int tool_get_serdes_loopback(struct command_context *ctx, const char **loopback_mode_string)
{
    struct serdes_loopback_cmd_args loopback_arguments = {0};
    struct serdes_loopback_outbuf loopback_response = {0};
    struct product_channel_msg msg = {0};
    int ret;

    loopback_arguments.port_id = (unsigned int)ctx->port_id;
    SET_PRODUCT_MSG(msg, (char *)&loopback_arguments, sizeof(struct serdes_loopback_cmd_args),
        (char *)&loopback_response, sizeof(struct serdes_loopback_outbuf));
    ret = product_host_device_channel(ctx, CMD_GET_SERDES_LOOPBACK, &msg);
    if (ret != 0) {
        return ret;
    }

    *loopback_mode_string = (loopback_response.loopback_mode == SERDES_LOOPBACK_MODE_NONE) ? "none" :
        (loopback_response.loopback_mode == SERDES_LOOPBACK_MODE_PARALLEL_IN) ? "parallel inner loopback" : "unknown";
    return 0;
}
// clang-format on
int tool_serdes_loopback_exec(struct command_context *ctx)
{
    int ret;

    /* 入口拦截：serdes 环回能力仅开放给 PC16 形态 */
    ret = serdes_loopback_check_board_type(ctx);
    CHK_PRT_RETURN(ret != 0, hccn_err("serdes_loopback_check_board_type failed. (ret=%d)", ret), ret);

    /* 入口拦截：H2D/D2 1825 口不支持环回 */
    ret = serdes_loopback_check_port_type(ctx);
    CHK_PRT_RETURN(ret != 0, hccn_err("serdes_loopback_check_port_type failed. (ret=%d)", ret), ret);

    ret = tool_double_check("[WARNING] This is a high-risk command. Setting serdes loopback may cause link errors "
                            "and trigger alarms on ports in use.\n"
                            "Please ensure that all other programs using the port are stopped before proceeding.\n"
                            "Are you sure you want to continue?");
    CHK_PRT_RETURN(ret != 0, hccn_err("serdes loopback confirm fail. (ret=%d)", ret), ret);
    return tool_set_serdes_loopback(ctx);
}

void tool_serdes_loopback_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_SET:
            TOOL_PRINT_CMD("-s", "-serdes", "set serdes parallel inner loopback");
            tool_print_npu_info(DEV_PORT_TYPE);
            TOOL_PRINT_OPT("-loopback_mode <none|parallel_inner>",
                           "none: cancel loopback, parallel_inner: parallel inner loopback");
            break;
        default:
            break;
    }
}