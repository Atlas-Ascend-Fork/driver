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
#include "comm_diagnostic.h"
#include "hccn_err.h"
#include "tool_param.h"
#include "tool_cmd_err.h"
#include "tool_cmd_parse.h"
#include "tool_product.h"
#include "ds_data.h"
#include "ascend_hal.h"
#include "dsmi_common_product.h"
#include "dsmi_common_interface.h"
#include "tool_diagnostic_ext.h"

static int assign_diagnostic_mode(struct diagnostic_cfg_t *info, struct sub_option_entry *opt, value_union *type_val)
{
    int ret = 0;

    info->is_enabled = DIAGNOSTIC_OP_INVALID;
    if (strcmp(type_val->str_val, DIAG_MODE_ON_STR) == 0) {
        info->is_enabled = DIAGNOSTIC_ENABLE;
    } else if (strcmp(type_val->str_val, DIAG_MODE_OFF_STR) == 0) {
        info->is_enabled = DIAGNOSTIC_DISABLE;
    } else {
        return TOOL_PRIVATE_ARGS_VALUE_ERR;
    }

    return ret;
}

static int assign_duration_min(struct diagnostic_cfg_t *info, struct sub_option_entry *opt, value_union *type_val)
{
    int ret = 0;

    info->duration_min = type_val->int_val;

    // 由get_diag_sub_opts限制范围

    return ret;
}

static int assign_i2c_mode(struct diagnostic_cfg_t *info, struct sub_option_entry *opt, value_union *type_val)
{
    int ret = 0;

    info->optical_cfg.i2c_mode = DIAGNOSTIC_OBJ_OP_INVALID;
    if (strcmp(type_val->str_val, DIAG_I2C_MODE_READ_STR) == 0) {
        info->optical_cfg.i2c_mode = DIAGNOSTIC_OBJ_READ;
    } else if (strcmp(type_val->str_val, DIAG_I2C_MODE_WRITE_STR) == 0) {
        info->optical_cfg.i2c_mode = DIAGNOSTIC_OBJ_WRITE;
    } else {
        return TOOL_PRIVATE_ARGS_VALUE_ERR;
    }

    return ret;
}

static int assign_object(struct diagnostic_cfg_t *info, struct sub_option_entry *opt, value_union *type_val)
{
    int ret = 0;

    // 目前仅支持XSFP，待后续扩展
    if (strcmp(type_val->str_val, DIAG_OBJ_XSFP_STR) == 0) {
        info->optical_cfg.object = DIAGNOSTIC_OBJ_XSFP;
    } else {
        return TOOL_PRIVATE_ARGS_VALUE_ERR;
    }

    return ret;
}

static int assign_optical_id(struct diagnostic_cfg_t *info, struct sub_option_entry *opt, value_union *type_val)
{
    int ret = 0;

    // 由get_diag_sub_opts限制范围
    info->optical_cfg.optical_index = type_val->int_val;

    return ret;
}

static int assign_reg_page(struct diagnostic_cfg_t *info, struct sub_option_entry *opt, value_union *type_val)
{
    int ret = 0;

    const char *page_str = type_val->str_val;

    // 处理十六进制页号 (0x00 - 0xFF)
    char *p_end_str = NULL;
    unsigned long page_id = strtoul(page_str, &p_end_str, NUMBER_HEX);
    // 校验：
    // - p_end_str 必须指向字符串结束符，说明整个字符串都被解析了
    // - 值必须在 0x00 到 0xFF 之间
    if (*p_end_str != '\0' || page_id > MAX_REG_PAGE) {
        return TOOL_PRIVATE_ARGS_VALUE_ERR;
    }

    // 正常设置
    info->optical_cfg.reg_page = (unsigned char)page_id;

    return ret;
}

static int assign_reg_offset(struct diagnostic_cfg_t *info, struct sub_option_entry *opt, value_union *type_val)
{
    int ret = 0;

    // 先由get_diag_sub_opts限制一定范围0~255
    info->optical_cfg.reg_off = type_val->int_val;

    return ret;
}

static int assign_reg_count(struct diagnostic_cfg_t *info, struct sub_option_entry *opt, value_union *type_val)
{
    int ret = 0;

    // 先由get_diag_sub_opts限制一定范围1~128
    info->optical_cfg.reg_cnt = type_val->int_val;

    return ret;
}

static int assign_reg_value(struct diagnostic_cfg_t *info, struct sub_option_entry *opt, value_union *type_val)
{
    int ret = 0;
    unsigned long long val = 0;
    int i = 0;
    const char *value_str = type_val->str_val;
    char *p_end_str = NULL;

    val = strtoull(value_str, &p_end_str, NUMBER_HEX);
    if (*p_end_str != '\0' || val > MAX_REG_VAL) {
        return TOOL_PRIVATE_ARGS_VALUE_ERR;
    }
    for (i = 0; i < MAX_REG_CNT_WRITE; ++i) {
        info->optical_cfg.reg_val[i] = ((val >> (i * DIAG_BITS_PER_BYTE)) & 0xFF);
    }
    info->optical_cfg.reg_val_set = 1;

    return ret;
}

static struct {
    char *arg_opt;
    int (*func)(struct diagnostic_cfg_t *info, struct sub_option_entry *opt, value_union *type_val);
} g_optical_op_parser[] = {
    {DIAG_OPT_MODE_STR, assign_diagnostic_mode},  {DIAG_OPT_DURATION_STR, assign_duration_min},
    {DIAG_OPT_I2C_MODE_STR, assign_i2c_mode},     {DIAG_OPT_OBJ_STR, assign_object},
    {DIAG_OPT_OPTICAL_ID_STR, assign_optical_id}, {DIAG_OPT_REG_PAGE_STR, assign_reg_page},
    {DIAG_OPT_REG_OFFSET_STR, assign_reg_offset}, {DIAG_OPT_REG_COUNT_STR, assign_reg_count},
    {DIAG_OPT_REG_VALUE_STR, assign_reg_value},
};

static int diagnostic_arg_assign_inner(struct diagnostic_cfg_t *info, struct sub_option_entry *opt,
                                       value_union *type_val)
{
    for (int i = 0; i < (int)ARRAY_SIZE(g_optical_op_parser); i++) {
        if (strcmp(opt->name, g_optical_op_parser[i].arg_opt) == 0) {
            return g_optical_op_parser[i].func(info, opt, type_val);
        }
    }

    hccn_err("Invalid option.");
    return TOOL_INNER_ERR;
}

void diagnostic_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            diagnostic_help(ctx, MODE_GET);
            diagnostic_help(ctx, MODE_SET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", DIAG_CMD_STR, "Get diagnostic info");
            tool_print_npu_info(DEV_NPU_ATTR);
            break;
        case MODE_SET:
            TOOL_PRINT_CMD("-s", DIAG_CMD_STR, "Set diagnostic info");
            tool_print_npu_info(DEV_NPU_ATTR);
            TOOL_PRINT_OPT(DIAG_OPT_MODE_STR " <" DIAG_MODE_ON_STR "|" DIAG_MODE_OFF_STR ">",
                           "Enable or disable diagnostic mode");
            TOOL_PRINT_OPT("[" DIAG_OPT_DURATION_STR " <time>]",
                           "Duration of active diagnostic in minutes, default 60, range [5, 720]");

            TOOL_PRINT_CMD("-s", DIAG_CMD_STR, "Set diagnostic info");
            tool_print_npu_info(DEV_NPU_ATTR);
            TOOL_PRINT_OPT(DIAG_OPT_I2C_MODE_STR " <" DIAG_I2C_MODE_READ_STR "|" DIAG_I2C_MODE_WRITE_STR ">",
                           "Read from/Write to optical register by i2c");
            TOOL_PRINT_OPT(DIAG_OPT_OBJ_STR " <" DIAG_OBJ_XSFP_STR ">", "Target device name");
            TOOL_PRINT_OPT(DIAG_OPT_OPTICAL_ID_STR " <optical_id>", "Optical id, zero-based, range [0, 4]");
            TOOL_PRINT_OPT(DIAG_OPT_REG_PAGE_STR " <index>",
                           "Page index of the target register space, should be hexadecimal, range [0x0, 0xFF]");
            TOOL_PRINT_OPT(
                DIAG_OPT_REG_OFFSET_STR " <index>",
                "Register offset within the specified page, page0: range [0, 255], other page: range [128, 255]");
            TOOL_PRINT_OPT(DIAG_OPT_REG_COUNT_STR " <index>",
                           "Size of data, read: range [1, 128], write: range [1, 4]");
            TOOL_PRINT_OPT("[" DIAG_OPT_REG_VALUE_STR " <data>]",
                           "Data value to write, should be hexadecimal, range [0x0, 0xFFFFFFFF]. "
                           "e.g. if write bytes 0xC1 0x49 0x46 0x4E to offsets 128~131, specify -value 0x4E4649C1.");
            break;
        default:
            break;
    }
}

void get_diag_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    static struct sub_option_entry param_list[] = {
        {DIAG_OPT_MODE_STR, ARG_TYPE_STR, parse_str, MODE_SET, 0, true, .range.str_range = {MAX_STR_VAL_LEN}},
        {DIAG_OPT_DURATION_STR, ARG_TYPE_INT, parse_int, MODE_SET, 0, true, .range.int_range = {5, 720}},
        {DIAG_OPT_I2C_MODE_STR, ARG_TYPE_STR, parse_str, MODE_SET, 0, true, .range.str_range = {MAX_STR_VAL_LEN}},
        {DIAG_OPT_OBJ_STR, ARG_TYPE_STR, parse_str, MODE_SET, 0, true, .range.str_range = {MAX_STR_VAL_LEN}},
        {DIAG_OPT_OPTICAL_ID_STR, ARG_TYPE_INT, parse_int, MODE_SET, 0, true, .range.int_range = {0, 4}},
        {DIAG_OPT_REG_PAGE_STR, ARG_TYPE_STR, parse_str, MODE_SET, 0, true, .range.str_range = {MAX_STR_VAL_LEN}},
        {DIAG_OPT_REG_OFFSET_STR, ARG_TYPE_INT, parse_int, MODE_SET, 0, true, .range.int_range = {0, 255}},
        {DIAG_OPT_REG_COUNT_STR, ARG_TYPE_INT, parse_int, MODE_SET, 0, true, .range.int_range = {1, 128}},
        {DIAG_OPT_REG_VALUE_STR, ARG_TYPE_STR, parse_str, MODE_SET, 0, true, .range.str_range = {MAX_STR_VAL_LEN}},
    };

    *sub_opts = param_list;
    *count = ARRAY_SIZE_COMPUTE(param_list);
}

int diagnostic_arg_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct diagnostic_cfg_t *param = (struct diagnostic_cfg_t *)args;

    return diagnostic_arg_assign_inner(param, opt, type_val);
}

void *alloc_diag_args_init(void)
{
    struct diagnostic_cfg_t *data = calloc(1, sizeof(struct diagnostic_cfg_t));
    if (data == NULL) {
        return NULL;
    }
    data->duration_min = 0;
    data->is_enabled = DIAGNOSTIC_OP_INVALID;
    data->optical_cfg.i2c_mode = DIAGNOSTIC_OBJ_OP_INVALID;
    data->optical_cfg.object = DIAGNOSTIC_OBJ_INVALID;
    data->optical_cfg.optical_index = DIAG_INVALID_INDEX;
    data->optical_cfg.reg_page = DIAG_INVALID_INDEX;
    data->optical_cfg.reg_off = DIAG_INVALID_INDEX;
    data->optical_cfg.reg_cnt = 0;
    data->optical_cfg.reg_val_set = 0;
    return data;
}

// 参考xsfp_comm.h
#define DUMP_PAGE_LEN 128
#define SHOW_ONE_ROW 16
#define TOOL_DUMP_REG_MARGIN 8
static int diagnostic_sprintf_xsfp_i2c_access_col(int index, struct i2c_access_params_t *params, unsigned char *value,
                                                  unsigned int *value_index)
{
    int col = 0;
    int ret = 0;
    int off = 0;

    off = strlen((const char *)value);
    for (col = 0; col < SHOW_ONE_ROW && (index + col) < params->xsfp.reg_size; col++) {
        ret = sprintf_s((char *)value + off, TOOL_DUMP_REG_MARGIN + off, " %02x", params->xsfp.reg_value[*value_index]);
        if (ret < 0) {
            roce_err("sprintf_s cmd fail. ret[%d]", ret);
            return ret;
        }
        *value_index += 1;
        off += ret;
    }
    return 0;
}

// 参考tool_diagnostic.c
static int diagnostic_show_xsfp_i2c_access_result(struct i2c_access_params_t *params)
{
    int i;
    int ret;
    int byte_no = params->xsfp.reg_offset;
    unsigned int value_index = 0;
    unsigned char value[DUMP_PAGE_LEN] = {0};

    if (params->i2c_mode == DIAGNOSTIC_OBJ_WRITE) {
        return 0;
    }
    if (params->i2c_mode == DIAGNOSTIC_OBJ_READ) {
        TOOL_PRINT_INFO("Page %xh Memory : %u - %u", params->xsfp.page_idx, params->xsfp.reg_offset,
                        params->xsfp.reg_offset + params->xsfp.reg_size - 1);
        for (i = 0; i < params->xsfp.reg_size; i += SHOW_ONE_ROW) {
            (void)memset_s(value, DUMP_PAGE_LEN, 0, DUMP_PAGE_LEN);
            ret = sprintf_s((char *)value, DUMP_PAGE_LEN, "[%03d]:", byte_no);
            if (ret < 0) {
                roce_err("sprintf_s cmd fail. ret[%d]", ret);
                return ret;
            }
            ret = diagnostic_sprintf_xsfp_i2c_access_col(i, params, value, &value_index);
            if (ret != 0) {
                return ret;
            }
            TOOL_PRINT_INFO("%s", value);
            byte_no += SHOW_ONE_ROW;
        }
    }
    return 0;
}

static int trans_reg_val_to_i2c_data(struct i2c_access_params_t *i2c_param, struct diagnostic_cfg_t *info,
                                     struct product_channel_msg *msg)
{
    int ret = 0;
    int copy_len = 0;

    i2c_param->slave_obj = info->optical_cfg.object;
    i2c_param->xsfp.page_idx = info->optical_cfg.reg_page;
    i2c_param->xsfp.reg_offset = info->optical_cfg.reg_off;
    i2c_param->xsfp.reg_size = info->optical_cfg.reg_cnt;
    copy_len = (info->optical_cfg.reg_cnt < (int)msg->outlen) ? info->optical_cfg.reg_cnt : (int)msg->outlen;
    (void)memcpy_s(i2c_param->xsfp.reg_value, copy_len, msg->outbuf, copy_len);
    return ret;
}

static int trans_xsfp_err_to_tool_err(int xsfp_err)
{
    int ret = xsfp_err;

    switch (xsfp_err) {
        case XSFP_TASK_OPTICAL_UNPRESENT:
        case XSFP_TASK_OPTICAL_UNAVAILABLE:
            ret = TOOL_XSFP_UNPRESENT_ERR;
            break;
        case XSFP_TASK_OPTICAL_UNSUPPORT:
            ret = TOOL_UNSUPPORT_XSFP;
            break;
        default:
            break;
    }
    return ret;
}

static int diagnostic_object_reg_op_exec(struct command_context *ctx)
{
    int ret = 0;
    int cmd_to_rdfx = 0;
    struct product_channel_msg msg = {0};
    unsigned char reg_buf[XSFP_PAGE_REG_MAX_LENGTH] = {0};
    struct diagnostic_cfg_t *info = NULL;
    int i2c_cmd = 0;

    info = (struct diagnostic_cfg_t *)ctx->cmd_args;
    i2c_cmd = info->optical_cfg.i2c_mode;

    cmd_to_rdfx = CMD_DIAGNOSTIC_OBJECT_OPERATE;
    if (i2c_cmd == DIAGNOSTIC_OBJ_READ) {
        SET_PRODUCT_MSG(msg, info, sizeof(struct diagnostic_cfg_t), reg_buf, sizeof(reg_buf));
    } else if (i2c_cmd == DIAGNOSTIC_OBJ_WRITE) {
        SET_PRODUCT_MSG(msg, info, sizeof(struct diagnostic_cfg_t), NULL, 0);
    }
    ret = product_host_device_channel(ctx, cmd_to_rdfx, &msg);
    if (ret != 0) {
        hccn_err("send diagnostic optical register operation cmd failed. (cmd = %d, ret = %d)", cmd_to_rdfx, ret);
        ret = trans_xsfp_err_to_tool_err(ret);
        return ret;
    }
    if (i2c_cmd == DIAGNOSTIC_OBJ_READ) {
        struct i2c_access_params_t i2c_param = {0};

        // 复用现有结构体
        i2c_param.i2c_mode = DIAGNOSTIC_OBJ_READ;
        if (info->optical_cfg.object == DIAGNOSTIC_OBJ_XSFP) {
            (void)trans_reg_val_to_i2c_data(&i2c_param, info, &msg);
            (void)diagnostic_show_xsfp_i2c_access_result(&i2c_param);
        }
    }
    return ret;
}

static void diagnostic_mode_info_print(struct imp_diag_mode_info_t *param)
{
    // tool_show_diagnostic_mode_info
    /*
        Diagnostic mode: off
        Configured duration: 60 minutes
        Remaining time: 0 minutes 0 seconds
    */
    char *enable;
    unsigned long long remaining_seconds = param->remaining_ns;

    remaining_seconds = (remaining_seconds / TIME_S_2_NS);
    enable = (param->is_enabled == DIAGNOSTIC_ENABLE) ? DIAG_MODE_ON_STR : DIAG_MODE_OFF_STR;
    TOOL_PRINT_INFO("Diagnostic mode: %s", enable);
    TOOL_PRINT_INFO("Configured duration: %d minutes", param->configured_duration_min);
    TOOL_PRINT_INFO("Remaining time: %u minutes %u seconds", (unsigned int)(remaining_seconds / DIAG_MODE_ONE_MIN),
                    (unsigned int)(remaining_seconds % DIAG_MODE_ONE_MIN));
}

static int diagnostic_mode_get(struct command_context *ctx, struct imp_diag_mode_info_t *param)
{
    int ret = 0;
    int cmd_to_rdfx = CMD_DIAGNOSTIC_GET;
    struct product_channel_msg msg = {0};

    SET_PRODUCT_MSG(msg, NULL, 0, param, sizeof(struct imp_diag_mode_info_t));
    ret = product_host_device_channel(ctx, cmd_to_rdfx, &msg);
    if (ret != 0) {
        hccn_err("failed to get diagnostic mode info. (cmd=%d, ret=%d)", cmd_to_rdfx, ret);
        return ret;
    }

    return ret;
}

static int diagnostic_mode_set(struct command_context *ctx)
{
    int ret = 0;
    struct product_channel_msg msg = {0};
    int cmd_to_rdfx = CMD_DIAGNOSTIC_SET;
    struct diagnostic_cfg_t *info = (struct diagnostic_cfg_t *)ctx->cmd_args;

    // 启用诊断模式时需二次确认
    if (info->is_enabled == DIAGNOSTIC_ENABLE) {
        ret = tool_double_check(
            "[WARNING]Executing this command will activate diagnostic mode. "
            "High-risk operations in diagnostic mode may affect the fundamental functions of the network. "
            "After performing operations on the optical module, "
            "please reset the optical module to ensure proper operation.\n"
            "Are you sure you want to continue?");
        if (ret != 0) {
            hccn_err("Hccn tool set diagnostic mode command aborted by user.");
            return ret;
        }
    }
    SET_PRODUCT_MSG(msg, info, sizeof(struct diagnostic_cfg_t), NULL, 0);
    ret = product_host_device_channel(ctx, cmd_to_rdfx, &msg);
    if (ret != 0) {
        hccn_err("failed to set diagnostic mode. (cmd=%d, ret=%d)", cmd_to_rdfx, ret);
        return ret;
    }

    return ret;
}

static bool is_basic_fields_valid(const struct diagnostic_object_cfg_t *cfg)
{
    return (cfg->object != DIAGNOSTIC_OBJ_INVALID && cfg->optical_index != DIAG_INVALID_INDEX &&
            cfg->reg_page != DIAG_INVALID_INDEX && cfg->reg_off != DIAG_INVALID_INDEX && cfg->reg_cnt != 0);
}

static bool is_reg_op_any_field_set(const struct diagnostic_object_cfg_t *cfg)
{
    return (cfg->object != DIAGNOSTIC_OBJ_INVALID || cfg->optical_index != DIAG_INVALID_INDEX ||
            cfg->reg_page != DIAG_INVALID_INDEX || cfg->reg_off != DIAG_INVALID_INDEX || cfg->reg_cnt != 0 ||
            cfg->reg_val_set != 0);
}

static int diag_reg_read_args_check(struct diagnostic_cfg_t *info)
{
    // 读寄存器时要求optical_index, object, reg_page, reg_off, reg_cnt均设置
    const struct diagnostic_object_cfg_t *cfg = &info->optical_cfg;
    int last_reg = 0;

    if (!is_basic_fields_valid(cfg) || cfg->reg_val_set != 0) {
        return TOOL_PRIVATE_ARGS_NUM_ERR;
    }
    last_reg = cfg->reg_off + cfg->reg_cnt - 1;
    if (cfg->reg_page == 0 && last_reg <= MAX_REG_OFF_PAGE_0) {
        return 0;
    } else if (cfg->reg_page > 0 && cfg->reg_page <= MAX_REG_PAGE) {
        if (cfg->reg_off >= MIN_REG_OFF_PAGE_N && last_reg <= MAX_REG_OFF_PAGE_0) {
            return 0;
        }
    }
    return TOOL_PRIVATE_ARGS_VALUE_ERR;
}

static int diag_reg_write_args_check(struct diagnostic_cfg_t *info)
{
    // 写寄存器时要求optical_index, object, reg_page, reg_off, reg_cnt, reg_val均设置
    const struct diagnostic_object_cfg_t *cfg = &info->optical_cfg;
    int last_reg = 0;

    if (!is_basic_fields_valid(cfg) || cfg->reg_val_set == 0) {
        return TOOL_PRIVATE_ARGS_NUM_ERR;
    }
    last_reg = cfg->reg_off + cfg->reg_cnt - 1;
    if (cfg->reg_page == 0) {
        if (cfg->reg_cnt <= MAX_REG_CNT_WRITE &&
            ((last_reg < ELABEL_START_REG_OFF_PAGE_0) ||
             (cfg->reg_off > ELABEL_END_REG_OFF_PAGE_0 && last_reg <= MAX_REG_OFF_PAGE_0))) {
            return 0;
        }
    } else if (cfg->reg_page > 0 && cfg->reg_page <= MAX_REG_PAGE) {
        if (cfg->reg_off >= MIN_REG_OFF_PAGE_N && cfg->reg_cnt <= MAX_REG_CNT_WRITE && last_reg <= MAX_REG_OFF_PAGE_0) {
            return 0;
        }
    }
    return TOOL_PRIVATE_ARGS_VALUE_ERR;
}

static int diagnostic_mode_and_op_check(struct command_context *ctx)
{
    int ret = 0;
    struct diagnostic_cfg_t *info = NULL;

    info = (struct diagnostic_cfg_t *)ctx->cmd_args;
    // 不能同时输入-duration/-enable与-i2c_mode
    if (info->optical_cfg.i2c_mode != DIAGNOSTIC_OBJ_OP_INVALID &&
        (info->duration_min != 0 || info->is_enabled != DIAGNOSTIC_OP_INVALID)) {
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }
    // 未输入-enable/-duration/-i2c_mode中的任何一个option
    if (info->optical_cfg.i2c_mode == DIAGNOSTIC_OBJ_OP_INVALID && info->duration_min == 0 &&
        info->is_enabled == DIAGNOSTIC_OP_INVALID) {
        return TOOL_PUBLIC_CMD_EMPTY_ERR;
    }
    // 输入-enable/-duration和类似-object xsfp的option
    if ((info->duration_min != 0 || info->is_enabled != DIAGNOSTIC_OP_INVALID) &&
        is_reg_op_any_field_set(&info->optical_cfg)) {
        return TOOL_PRIVATE_ARGS_NUM_ERR;
    }
    return ret;
}

static int diagnostic_op_args_check(struct command_context *ctx)
{
    int ret = 0;
    struct diagnostic_cfg_t *info = NULL;

    info = (struct diagnostic_cfg_t *)ctx->cmd_args;
    if (info->optical_cfg.i2c_mode == DIAGNOSTIC_OBJ_READ) {
        ret = diag_reg_read_args_check(info);
    } else if (info->optical_cfg.i2c_mode == DIAGNOSTIC_OBJ_WRITE) {
        ret = diag_reg_write_args_check(info);
    }
    return ret;
}

static int diagnostic_object_reg_op(struct command_context *ctx)
{
    int ret = 0;
    struct imp_diag_mode_info_t imp_info = {0};

    // 再完整检查一遍参数值
    ret = diagnostic_op_args_check(ctx);
    if (ret != 0) {
        return ret;
    }
    // 先获取当前是否启用了诊断模式
    ret = diagnostic_mode_get(ctx, &imp_info);
    if (ret == 0 && imp_info.is_enabled == DIAGNOSTIC_ENABLE) {
        return diagnostic_object_reg_op_exec(ctx);
    } else if (ret == 0 && imp_info.is_enabled == DIAGNOSTIC_DISABLE) {
        TOOL_PRINT_INFO("Diagnostic mode is disabled, enable it first!");
        return DIAGNOSTIC_DISABLE;
    } else {
        TOOL_PRINT_ERR("Get diagnostic mode failed!");
        return ret;
    }
}

int diagnostic_op_exec(struct command_context *ctx)
{
    int ret = 0;
    struct diagnostic_cfg_t *info = NULL;
    struct imp_diag_mode_info_t imp_info = {0};

    info = (struct diagnostic_cfg_t *)ctx->cmd_args;
    if (!tool_is_optical_env(ctx)) {
        hccn_info("only xsfp board support diagnostic cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }
    if (ctx->mode == MODE_GET) {
        // get模式下没有额外参数，info == NULL
        // 查询当前诊断模式
        ret = diagnostic_mode_get(ctx, &imp_info);
        if (ret != 0) {
            return ret;
        }
        diagnostic_mode_info_print(&imp_info);
    } else if (ctx->mode == MODE_SET) {
        if (info == NULL) {
            return TOOL_PUBLIC_CMD_EMPTY_ERR;
        }
        ret = diagnostic_mode_and_op_check(ctx);
        if (ret != 0) {
            return ret;
        }
        // 设置禁用/启用诊断模式 OR 读写寄存器
        if (info->optical_cfg.i2c_mode == DIAGNOSTIC_OBJ_READ || info->optical_cfg.i2c_mode == DIAGNOSTIC_OBJ_WRITE) {
            ret = diagnostic_object_reg_op(ctx);
        } else if (info->is_enabled == DIAGNOSTIC_DISABLE || info->is_enabled == DIAGNOSTIC_ENABLE ||
                   info->duration_min != 0) {
            ret = diagnostic_mode_set(ctx);
        }
    }
    return ret;
}
