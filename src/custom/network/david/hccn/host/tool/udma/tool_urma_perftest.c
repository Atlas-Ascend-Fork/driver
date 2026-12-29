/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <limits.h>
#include <stdarg.h>
#include <errno.h>
#include <unistd.h>
#include <sys/stat.h>
#include "comm_channel.h"
#include "tool_comm.h"

#include "tool_cmd_parse.h"
#include "tool_cmd_err.h"
#include "tool_param.h"
#include "hccn_log.h"
#include "tool_table.h"
#include "tool_product.h"
#include "tool_lib.h"
#include "hccn_err.h"
#include "tool_urma_perftest.h"

#define ROLE_STR_LEN 16          /* role buffer size: "client"/"server" */
#define SINGLE_DASH_PREFIX_LEN 1 /* skip "-" prefix of short options */
#define DOUBLE_DASH_PREFIX_LEN 2 /* skip "--" prefix of long options */
#define MKDIR_PERM 0755          /* mkdir default permission: rwxr-xr-x */
#define IGNORE_TYPE 1
#define GENERAL_TYPE 1
#define MAX_TASK_KEYS 70 /* 单个任务section允许的最大配置key数量，用于重复key检测 */
#define PAGE_SIZE 4096

/* 配置解析统一错误打印宏：打印行号 */
#define PERFTEST_ERR_LINE(line_no) TOOL_PRINT_ERR("Config error at line %u.", line_no)

/* 配置解析统一错误打印宏：打印task名称 */
#define PERFTEST_ERR_TASK(task_id) TOOL_PRINT_ERR("Config error in task %u.", task_id)

void get_urma_perftest_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    static struct sub_option_entry param_list[] = {
        {"-type", ARG_TYPE_STR, parse_str, MODE_TEST, MODE_NONE},
        {"-B", ARG_TYPE_NONE, parse_none, MODE_TEST},
        {"-C", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {0, INT_MAX}},
        {"-D", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {URMA_PERFTEST_RUN_TIME_MIN, 1500}},
        {"--eid_idx", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {0, INT_MAX}},
        {"-F", ARG_TYPE_NONE, parse_none, MODE_TEST},
        {"-I", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {0, 912}},
        {"-J", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {1, USHRT_MAX}},
        {"-n", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {5, INT_MAX}},
        {"-l", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {1, INT_MAX}},
        {"-O", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {0, 15}},
        {"-p", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {0, 1}},
        {"-P", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {0, USHRT_MAX}},
        {"-Q", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {1, 1024}},
        {"-r", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {1, INT_MAX}},
        {"-R", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {1, 32768}},
        {"-s", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {1, INT_MAX}},
        {"-S", ARG_TYPE_IP, parse_ip, MODE_TEST},
        {"-T", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {1, 15000}},
        {"-u", ARG_TYPE_NONE, parse_none, MODE_TEST},
        {"-w", ARG_TYPE_NONE, parse_none, MODE_TEST},
        {"--enable_imm", ARG_TYPE_NONE, parse_none, MODE_TEST},
        {"--sge_num", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {1, INT_MAX}},
        {"--sip", ARG_TYPE_IP, parse_ip, MODE_TEST},
        {"--dip", ARG_TYPE_IP, parse_ip, MODE_TEST},
        {"--tp_aware", ARG_TYPE_NONE, parse_none, MODE_TEST},
        {"--tp_reuse", ARG_TYPE_NONE, parse_none, MODE_TEST},
        {"--ctp", ARG_TYPE_NONE, parse_none, MODE_TEST},
        {"--hugepage_size", ARG_TYPE_STR, parse_str, MODE_TEST},
        {"--bind_ip", ARG_TYPE_IP, parse_ip, MODE_TEST},
        {"-task_conf", ARG_TYPE_STR, parse_str, MODE_TEST, 0, true, .range.str_range = {MAX_TASK_CONF_PATH_LEN}},
        {"-mode", ARG_TYPE_STR, parse_str, MODE_TEST, 0, true, .range.str_range = {MODE_STR_LEN}},
        {"-reset", ARG_TYPE_NONE, parse_none, MODE_TEST},
        {"--dscp", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {0, 63}},
        {"--sl", ARG_TYPE_INT, parse_int, MODE_TEST, 0, true, .range.int_range = {0, 15}},
        {"--page_size", ARG_TYPE_UINT, parse_uint, MODE_TEST, 0, true, .range.uint_range = {4096, UINT_MAX}},
    };
    *sub_opts = param_list;
    *count = ARRAY_SIZE_COMPUTE(param_list);
}

void *alloc_urma_perftest_args_init(void)
{
    perftest_param_t *param = calloc(1, sizeof(perftest_param_t));
    if (param == NULL) {
        hccn_err("Failed to alloc urma_perftest_param.");
        return NULL;
    }
    param->cs_type = SERVER_TYPE;
    param->cmd_type = CMD_TYPE_INVALID;
    param->have_param = PARAM_INVALID;
    param->mode = PERFTEST_CMD_SINGLE;
    return param;
}

int urma_perftest_type_assign(perftest_param_t *param, value_union *type_val)
{
    int ret, i;
    char *type_name[] = {"reset", "read_bw", "write_bw", "read_lat", "write_lat"};

    for (i = 0; i < (sizeof(type_name) / sizeof(type_name[0])); i++) {
        if (strcmp(type_val->str_val, type_name[i]) != 0) {
            continue;
        }

        if (i == 0) { // reset 模式
            if (param->have_param == TEST_TYPE) {
                hccn_err("Invalid input: Option -type reset not support with other option.");
                return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
            }
            param->mode = PERFTEST_CMD_RESET;
        } else {
            ret = memcpy_s(param->type, TYPE_NAME_LEN, type_name[i], strlen(type_name[i]) + 1);
            CHK_PRT_RETURN(ret != 0, hccn_err("memcpy_s failed. (ret=%d)", ret), TOOL_ENOMEM);
        }

        param->cmd_type = i;
        return 0;
    }

    hccn_err("Invalid operation.");
    return TOOL_PRIVATE_ARGS_VALUE_ERR;
}

/**
 * assign_reset - 处理 -reset 选项
 */
static int assign_reset(perftest_param_t *param)
{
    if (param->have_param == TEST_TYPE || param->dev_name[0] != '\0' || param->mode == PERFTEST_CMD_MULTI ||
        param->mode_set) {
        hccn_err("Invalid input: -reset and other options are mutually exclusive.");
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }
    param->cmd_type = RESET_TYPE;
    param->have_param = RESET_TYPE;
    param->mode = PERFTEST_CMD_RESET;
    return 0;
}

/**
 * assign_task_conf - 处理 -task_conf 选项
 */
static int assign_task_conf(perftest_param_t *param, value_union *type_val)
{
    int ret;

    if (param->have_param == TEST_TYPE) {
        hccn_err("Invalid input: -task_conf and test options are mutually exclusive.");
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }
    if (param->dev_name[0] != '\0') {
        hccn_err("Invalid input: -task_conf and -d are mutually exclusive.");
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }
    if (param->mode == PERFTEST_CMD_RESET) {
        hccn_err("Invalid input: -task_conf and -reset are mutually exclusive.");
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }
    ret = strncpy_s(param->cmd, CMD_MAX_LEN, type_val->str_val, strlen(type_val->str_val) + 1);
    CHK_PRT_RETURN(ret != 0, hccn_err("strncpy_s task_conf_path failed. (ret=%d)", ret), TOOL_ENOMEM);
    param->mode = PERFTEST_CMD_MULTI;
    return 0;
}

/**
 * assign_mode - 处理 -mode 选项
 */
static int assign_mode(perftest_param_t *param, value_union *type_val)
{
    int ret;

    if (strcmp(type_val->str_val, "server") != 0 && strcmp(type_val->str_val, "client") != 0) {
        TOOL_PRINT_ERR("Invalid mode: %s, only 'server' or 'client'.", type_val->str_val);
        return TOOL_INNER_ERR;
    }
    if (param->mode == PERFTEST_CMD_RESET) {
        hccn_err("Invalid input: -mode and -reset are mutually exclusive.");
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }
    if (param->have_param == TEST_TYPE) {
        hccn_err("Invalid input: -mode and test options are mutually exclusive.");
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }
    ret = memcpy_s(param->type, TYPE_NAME_LEN, type_val->str_val, strlen(type_val->str_val) + 1);
    CHK_PRT_RETURN(ret != 0, hccn_err("memcpy_s mode_str failed. (ret=%d)", ret), TOOL_ENOMEM);
    param->mode_set = 1;
    return 0;
}

/**
 * assign_common_param - 处理常规参数（-B, -C, -D 等）
 */
static int assign_common_param(perftest_param_t *param, struct sub_option_entry *opt, value_union *type_val,
                               struct sub_option_entry *sub_opts, unsigned int count)
{
    int ret;
    unsigned int i;
    char arg_tmp[ARG_TMP_SIZE] = {0};

    if (param->cmd_type == RESET_TYPE) {
        hccn_err("Invalid input: Option -type reset not support with other option.");
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }
    if (param->mode == PERFTEST_CMD_MULTI || param->mode_set) {
        hccn_err("Invalid input: Option %s conflicts with -task_conf/-mode.", opt->name);
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }

    for (i = 0; i < count; i++) {
        if (strcmp(opt->name, sub_opts[i].name) != 0) {
            continue;
        }
        if (sub_opts[i].type == ARG_TYPE_INT) {
            ret = snprintf_s(arg_tmp, ARG_TMP_SIZE, ARG_TMP_SIZE - 1, "%s %d ", opt->name, type_val->int_val);
        } else if (sub_opts[i].type == ARG_TYPE_IP) {
            ret = snprintf_s(arg_tmp, ARG_TMP_SIZE, ARG_TMP_SIZE - 1, "%s %s ", opt->name, type_val->ip.str_ip);
        } else if (sub_opts[i].type == ARG_TYPE_NONE) {
            ret = snprintf_s(arg_tmp, ARG_TMP_SIZE, ARG_TMP_SIZE - 1, "%s ", opt->name);
        } else if (strcmp(opt->name, "--hugepage_size") == 0 && strcmp(type_val->str_val, "2MB") == 0) {
            ret = snprintf_s(arg_tmp, ARG_TMP_SIZE, ARG_TMP_SIZE - 1, "%s %s ", opt->name, type_val->str_val);
        } else if (strcmp(opt->name, "--page_size") == 0) {
            if (type_val->uint_val <= 0 || type_val->uint_val % PAGE_SIZE != 0) {
                hccn_err("Invalid --page_size %u, must be a multiple of 4096.", type_val->uint_val);
                return TOOL_PRIVATE_ARGS_VALUE_ERR;
            }
            ret = snprintf_s(arg_tmp, ARG_TMP_SIZE, ARG_TMP_SIZE - 1, "%s %u ", opt->name, type_val->uint_val);
        } else {
            hccn_err("Invalid operation.");
            return TOOL_INNER_ERR;
        }
        CHK_PRT_RETURN(ret <= 0, hccn_err("Snprintf_s failed. (ret=%d)", ret), TOOL_ENOMEM);

        ret = strcat_s(param->cmd, CMD_MAX_LEN, arg_tmp);
        CHK_PRT_RETURN(ret != 0, hccn_err("strcat failed. (ret=%d)", ret), TOOL_ENOMEM);

        if (strcmp(opt->name, "-S") == 0) {
            param->cs_type = CLIENT_TYPE;
        }
        param->have_param = TEST_TYPE;
        return 0;
    }
    hccn_err("Invalid operation.");
    return TOOL_INNER_ERR;
}

int urma_perftest_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    perftest_param_t *param = (perftest_param_t *)args;
    unsigned int count;
    struct sub_option_entry *sub_opts = NULL;

    get_urma_perftest_sub_opts(&sub_opts, &count);

    if (strcmp(opt->name, "-type") == 0) {
        return urma_perftest_type_assign(param, type_val);
    }
    if (strcmp(opt->name, "-reset") == 0) {
        return assign_reset(param);
    }
    if (strcmp(opt->name, "-task_conf") == 0) {
        return assign_task_conf(param, type_val);
    }
    if (strcmp(opt->name, "-mode") == 0) {
        return assign_mode(param, type_val);
    }

    return assign_common_param(param, opt, type_val, sub_opts, count);
}

// ======================== 配置文件解析相关函数 ========================

/* 配置文件解析上下文，聚合所有解析状态变量，减少函数入参 */
typedef struct {
    unsigned char target_cs_type;                 /* 目标角色类型 */
    unsigned int task_count;                      /* 已解析任务数 */
    unsigned int task_ids[MAX_PERFTEST_TASK_NUM]; /* 已注册的任务ID列表 */
    int in_target_section;                        /* 是否在目标section内 */
    int in_section;                 /* 是否已进入任一section（用于区分全局位置与非目标section） */
    perftest_param_t *cur_task;     /* 当前正在处理的任务 */
    bool has_y_param;               /* 是否配置了y参数 */
    bool run_time_specified;        /* 是否显式指定了run_time */
    unsigned int global_run_time;   /* 全局任务执行时间 */
    unsigned int section_key_count; /* 当前section已出现的key数量 */
    char seen_keys[MAX_TASK_KEYS][CONF_KEY_LEN]; /* 当前section已出现的key列表 */
    unsigned int line_no;                        /* 当前解析行号 */
} conf_parse_ctx_t;

/**
 * extract_section_content - 提取 [] 中的内容
 * 返回: 0 成功，负值失败
 */
static int extract_section_content(const char *line, char *section, unsigned int section_size,
                                   conf_parse_ctx_t *conf_ctx)
{
    int ret;
    char *p = strchr(line, '[');
    char *end = NULL;
    unsigned int len;

    if (p == NULL) {
        hccn_err("Section missing '[' in: %s", line);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    p++;
    end = strchr(p, ']');
    if (end == NULL) {
        hccn_err("Section missing ']' in: %s", line);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    len = (unsigned int)(end - p);
    if (len >= section_size) {
        hccn_err("Section name too long in: %s", line);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    ret = memcpy_s(section, section_size, p, len);
    CHK_PRT_RETURN(ret != 0, hccn_err("memcpy_s section failed. (ret=%d)", ret), TOOL_ENOMEM);
    section[len] = '\0';
    return 0;
}

/**
 * parse_section_role - 解析 section 中的角色类型
 * 返回: 0 成功，1 非目标角色跳过，其他失败
 */
static int parse_section_role(const char *section, unsigned char target_cs_type, unsigned int *task_id,
                              conf_parse_ctx_t *conf_ctx)
{
    const char *p = section + strlen("urma_perftest_");
    unsigned char section_cs_type;
    char *endptr = NULL;

    if (strncmp(p, "client_task", strlen("client_task")) == 0) {
        section_cs_type = CLIENT_TYPE;
        p += strlen("client_task");
    } else if (strncmp(p, "server_task", strlen("server_task")) == 0) {
        section_cs_type = SERVER_TYPE;
        p += strlen("server_task");
    } else {
        hccn_err("Invalid role in section: %s", section);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }

    if (section_cs_type != target_cs_type) {
        return IGNORE_TYPE;
    }

    *task_id = (unsigned int)strtoul(p, &endptr, NUMBER_BASE);
    if (endptr == p || *endptr != '\0') {
        hccn_err("Invalid task_id '%s' in section: %s", p, section);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    if (*task_id > MAX_PERFTEST_TASK_NUM - 1) {
        hccn_err("Task_id %u out of range [0, %d] in section: %s", *task_id, MAX_PERFTEST_TASK_NUM - 1, section);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    return 0;
}

/**
 * parse_section_name - 解析 section 名称获取角色和 task_id
 * 格式: [urma_perftest_(client|server)_taskN]
 * @target_cs_type: 目标角色类型，仅解析匹配角色的 section，非目标角色返回1跳过
 * 返回: 0 匹配目标角色, 1 非目标角色跳过, 其他值格式错误
 */
static int parse_section_name(const char *line, unsigned char target_cs_type, unsigned int *task_id,
                              conf_parse_ctx_t *conf_ctx)
{
    int ret;
    char section[CONF_SECTION_LEN] = {0};

    ret = extract_section_content(line, section, CONF_SECTION_LEN, conf_ctx);
    if (ret != 0) {
        return ret;
    }

    if (strncmp(section, "urma_perftest_", strlen("urma_perftest_")) != 0) {
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }

    return parse_section_role(section, target_cs_type, task_id, conf_ctx);
}

/**
 * parse_key_value - 解析 key = value 行
 * 使用 trim 统一去除 key/value 前后空白，避免手动逐字符处理
 */
static int parse_key_value(const char *line, char *key, char *value, conf_parse_ctx_t *conf_ctx)
{
    int ret;
    const char *eq = strchr(line, '=');
    unsigned int k_len, v_len;

    if (eq == NULL) {
        hccn_err("No '=' found in config line: %s", line);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }

    // 提取 key 子串并 trim
    k_len = (unsigned int)(eq - line);
    if (k_len == 0 || k_len >= CONF_KEY_LEN) {
        hccn_err("Key length %u invalid in config line: %s", k_len, line);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    ret = memcpy_s(key, CONF_KEY_LEN, line, k_len);
    CHK_PRT_RETURN(ret != 0, hccn_err("memcpy_s key failed. (ret=%d)", ret), TOOL_ENOMEM);
    key[k_len] = '\0';
    (void)trim(key, strlen(key));
    if (key[0] == '\0') {
        hccn_err("Key is empty after trim in config line: %s", line);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }

    // 提取 value 子串并 trim
    v_len = (unsigned int)strlen(eq + 1);
    if (v_len >= CONF_VALUE_LEN) {
        hccn_err("Value length %u too long in config line: %s", v_len, line);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    ret = memcpy_s(value, CONF_VALUE_LEN, eq + 1, v_len + 1);
    CHK_PRT_RETURN(ret != 0, hccn_err("memcpy_s value failed. (ret=%d)", ret), TOOL_ENOMEM);
    (void)trim(value, strlen(value));

    return 0;
}

/**
 * convert_and_validate_value - 将配置值转换为 value_union 并用 is_value_in_range 校验
 * 返回: 0 成功，负值失败
 */
static int convert_and_validate_value(struct sub_option_entry *opt, const char *value, value_union *val,
                                      conf_parse_ctx_t *conf_ctx)
{
    int ret;
    char *endptr = NULL;
    long tmp_val;

    val->is_set = true;

    if (opt->type == ARG_TYPE_INT) {
        tmp_val = strtol(value, &endptr, NUMBER_BASE);
        if (endptr == value || *endptr != '\0') {
            hccn_err("Invalid integer value '%s' in config.", value);
            PERFTEST_ERR_LINE(conf_ctx->line_no);
            return TOOL_PRIVATE_CONF_TASK_ERR;
        }
        val->int_val = (int)tmp_val;
    } else if (opt->type == ARG_TYPE_STR) {
        ret = strncpy_s(val->str_val, MAX_STR_VAL_LEN, value, strlen(value) + 1);
        CHK_PRT_RETURN(ret != 0, hccn_err("strncpy_s str_val failed. (ret=%d)", ret), TOOL_ENOMEM);
    } else if (opt->type == ARG_TYPE_IP) {
        ret = strncpy_s(val->ip.str_ip, MAX_IP_VAL_LEN, value, strlen(value) + 1);
        CHK_PRT_RETURN(ret != 0, hccn_err("strncpy_s ip failed. (ret=%d)", ret), TOOL_ENOMEM);
    }

    if (!is_value_in_range(opt, val)) {
        hccn_err("Config param out of range for '%s'.", opt->name);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    return 0;
}

/**
 * append_cmd_param - 将格式化参数拼接到 cmd 中
 */
static int append_cmd_param(perftest_param_t *task, const char *fmt, ...)
{
    int ret;
    char arg_tmp[ARG_TMP_SIZE] = {0};
    va_list args;

    va_start(args, fmt);
    ret = vsnprintf_s(arg_tmp, ARG_TMP_SIZE, ARG_TMP_SIZE - 1, fmt, args);
    va_end(args);
    CHK_PRT_RETURN(ret <= 0, hccn_err("vsnprintf_s failed. (ret=%d)", ret), TOOL_ENOMEM);
    ret = strcat_s(task->cmd, CMD_MAX_LEN, arg_tmp);
    CHK_PRT_RETURN(ret != 0, hccn_err("strcat_s failed. (ret=%d)", ret), TOOL_ENOMEM);
    return 0;
}

/**
 * append_param_by_type - 按类型将参数拼接到 cmd
 */
static int append_param_by_type(perftest_param_t *task_param, struct sub_option_entry *opt, const char *value,
                                conf_parse_ctx_t *conf_ctx)
{
    char *endptr = NULL;
    long val;

    if (opt->type == ARG_TYPE_NONE) {
        if (strcmp(value, "true") == 0) {
            return append_cmd_param(task_param, "%s ", opt->name);
        }
        return 0; // flag=false 时不拼接
    }
    if (opt->type == ARG_TYPE_INT) {
        val = strtol(value, &endptr, NUMBER_BASE);
        if (endptr == value || *endptr != '\0') {
            hccn_err("Invalid integer value '%s'.", value);
            PERFTEST_ERR_TASK(task_param->task_id);
            return TOOL_PRIVATE_CONF_TASK_ERR;
        }
        return append_cmd_param(task_param, "%s %d ", opt->name, (int)val);
    }
    if (opt->type == ARG_TYPE_IP || opt->type == ARG_TYPE_STR) {
        return append_cmd_param(task_param, "%s %s ", opt->name, value);
    }
    return 0;
}

/**
 * handle_general_fields - 通用字段的配置处理
 */
static int handle_general_fields(perftest_param_t *task_param, const char *key, const char *value,
                                 conf_parse_ctx_t *conf_ctx)
{
    unsigned int i, count;
    struct sub_option_entry *sub_opts = NULL;
    value_union val = {0};
    int ret;

    get_urma_perftest_sub_opts(&sub_opts, &count);

    for (i = 0; i < count; i++) {
        if (strcmp(key, sub_opts[i].name + SINGLE_DASH_PREFIX_LEN) != 0 &&
            strcmp(key, sub_opts[i].name + DOUBLE_DASH_PREFIX_LEN) != 0) {
            continue;
        }

        (void)memset_s(&val, sizeof(value_union), 0, sizeof(value_union));
        ret = convert_and_validate_value(&sub_opts[i], value, &val, conf_ctx);
        CHK_PRT_RETURN(ret != 0, hccn_err("convert_and_validate_value failed for '%s'.", key), ret);

        ret = append_param_by_type(task_param, &sub_opts[i], value, conf_ctx);
        CHK_PRT_RETURN(ret != 0, hccn_err("append_param_by_type failed for '%s'.", key), ret);

        if (strcmp(sub_opts[i].name, "-S") == 0) {
            task_param->cs_type = CLIENT_TYPE;
        }
        return 0;
    }

    hccn_err("Unknown config key: %s", key);
    PERFTEST_ERR_LINE(conf_ctx->line_no);
    return TOOL_PRIVATE_CONF_TASK_ERR;
}

/**
 * mode_str_to_cs_type - 将 mode 字符串转换为 cs_type 枚举值
 * 注意：mode_str 已在 assign_mode 中校验过，此函数不做重复校验
 */
static unsigned char mode_str_to_cs_type(const char *mode_str)
{
    if (strcmp(mode_str, "client") == 0) {
        return CLIENT_TYPE;
    }
    return SERVER_TYPE;
}

/**
 * check_task_id_dup - 检查 task_id 是否重复
 */
static int check_task_id_dup(conf_parse_ctx_t *conf_ctx, unsigned int tid)
{
    unsigned int j;

    for (j = 0; j < conf_ctx->task_count; j++) {
        if (conf_ctx->task_ids[j] == tid) {
            hccn_err("Duplicate task_id %u in config file.", tid);
            PERFTEST_ERR_LINE(conf_ctx->line_no);
            return TOOL_PRIVATE_CONF_TASK_ERR;
        }
    }
    return 0;
}

/**
 * register_new_task - 注册新任务到 multi_param
 */
static void register_new_task(conf_parse_ctx_t *conf_ctx, perftest_multi_param_t *multi_param, unsigned int tid)
{
    perftest_param_t *cur = &multi_param->tasks[conf_ctx->task_count];
    conf_ctx->task_ids[conf_ctx->task_count] = tid;
    cur->cs_type = conf_ctx->target_cs_type;
    cur->task_id = tid;
    cur->urma_id = conf_ctx->task_count;
    cur->mode = PERFTEST_CMD_MULTI;
    cur->cmd_type = CMD_TYPE_INVALID;
    cur->have_param = PARAM_INVALID;
    conf_ctx->task_count++;
    conf_ctx->in_target_section = 1;
    conf_ctx->section_key_count = 0;
}

/**
 * handle_section_line - 处理配置文件中的 section 行
 * 返回: 0 目标 section 已注册, 1 非目标 section 跳过, 其他值失败
 */
static int handle_section_line(const char *line, conf_parse_ctx_t *conf_ctx, perftest_multi_param_t *multi_param)
{
    int ret;
    unsigned int tid = 0;

    conf_ctx->in_section = 1;
    ret = parse_section_name(line, conf_ctx->target_cs_type, &tid, conf_ctx);
    if (ret != 0) {
        conf_ctx->in_target_section = 0;
        // ret==1(IGNORE_TYPE) 表示非目标角色或非本工具 section，正常跳过
        // ret>1 且包含 urma_perftest_ 前缀的是格式错误，已在 parse_section_name 中打印
        return (ret != IGNORE_TYPE && strstr(line, "urma_perftest_") == NULL) ? IGNORE_TYPE : ret;
    }

    ret = check_task_id_dup(conf_ctx, tid);
    if (ret != 0) {
        return ret;
    }

    // 检查任务数量上限
    if (conf_ctx->task_count >= MAX_PERFTEST_TASK_NUM) {
        hccn_err("Too many tasks, max is %d.", MAX_PERFTEST_TASK_NUM);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }

    register_new_task(conf_ctx, multi_param, tid);
    return 0;
}

/**
 * handle_dev_field - 处理 dev 字段
 */
static int handle_dev_field(perftest_param_t *cur_task, const char *value)
{
    int ret = memcpy_s(cur_task->dev_name, DEV_NAME_LEN, value, strlen(value) + 1);
    CHK_PRT_RETURN(ret != 0, hccn_err("memcpy_s dev_name failed. (ret=%d)", ret), TOOL_ENOMEM);
    // 不用拼接 -d参数到cmd，rdfx层会统一处理
    return 0;
}

/**
 * handle_type_field - 处理 type 字段
 */
static int handle_type_field(perftest_param_t *cur_task, const char *value, conf_parse_ctx_t *conf_ctx)
{
    int ret;
    value_union type_val = {0};
    perftest_param_t tmp_param = {0};

    ret = memcpy_s(type_val.str_val, MAX_STR_VAL_LEN, value, strlen(value) + 1);
    CHK_PRT_RETURN(ret != 0, hccn_err("memcpy_s type_val failed. (ret=%d)", ret), TOOL_ENOMEM);
    ret = urma_perftest_type_assign(&tmp_param, &type_val);
    if (ret != 0) {
        hccn_err("Invalid type '%s' in task %u.", value, cur_task->task_id);
        PERFTEST_ERR_TASK(cur_task->task_id);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    ret = memcpy_s(cur_task->type, TYPE_NAME_LEN, value, strlen(value) + 1);
    CHK_PRT_RETURN(ret != 0, hccn_err("memcpy_s type failed. (ret=%d)", ret), TOOL_ENOMEM);
    cur_task->cmd_type = tmp_param.cmd_type;
    cur_task->have_param = TEST_TYPE;
    // 不用拼接 -type参数到cmd，rdfx层会统一处理
    return 0;
}

/**
 * handle_y_field - 处理 y 参数
 */
static int handle_y_field(perftest_param_t *cur_task, const char *value, bool *has_y_param, conf_parse_ctx_t *conf_ctx)
{
    unsigned int y_val;
    char *endptr = NULL;

    y_val = (unsigned int)strtoul(value, &endptr, NUMBER_BASE);
    if (endptr == value || *endptr != '\0') {
        hccn_err("Invalid y value '%s' in task %u.", value, cur_task->task_id);
        PERFTEST_ERR_TASK(cur_task->task_id);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    if (y_val == 0) {
        hccn_err("Invalid y value '%s' in task %u, must be positive.", value, cur_task->task_id);
        PERFTEST_ERR_TASK(cur_task->task_id);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    *has_y_param = true;
    return append_cmd_param(cur_task, "-y%u ", y_val);
}

/**
 * handle_run_time_field - 处理全局位置的 urma_perftest_run_time 字段
 * 仅在 handle_global_kv_line 中调用（section 前全局位置），
 * section 内定义 urma_perftest_run_time 由 handle_special_fields 报错拦截
 */
static int handle_run_time_field(const char *value, bool *run_time_specified, unsigned int *global_run_time,
                                 conf_parse_ctx_t *conf_ctx)
{
    char *endptr = NULL;

    if (*run_time_specified) {
        hccn_err("Duplicate urma_perftest_run_time field, it must be unique.");
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    *global_run_time = (unsigned int)strtoul(value, &endptr, NUMBER_BASE);
    if (endptr == value || *endptr != '\0') {
        hccn_err("Invalid urma_perftest_run_time value '%s'.", value);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    if (*global_run_time < URMA_PERFTEST_RUN_TIME_MIN || *global_run_time > URMA_PERFTEST_RUN_TIME_MAX) {
        hccn_err("urma_perftest_run_time %u out of range [%u, %u].", *global_run_time, URMA_PERFTEST_RUN_TIME_MIN,
                 URMA_PERFTEST_RUN_TIME_MAX);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    *run_time_specified = true;
    return 0;
}

/**
 * handle_hugepage_field - 处理 hugepage_size 字段
 */
static int handle_hugepage_field(perftest_param_t *cur_task, const char *value, conf_parse_ctx_t *conf_ctx)
{
    if (strcmp(value, "2MB") != 0) {
        hccn_err("hugepage_size only supports 2MB, got '%s'.", value);
        PERFTEST_ERR_TASK(cur_task->task_id);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    return append_cmd_param(cur_task, "--hugepage_size 2MB ");
}

/**
 * handle_d_field - 解析并保存配置文件中 D 参数到 task，范围约束120~600 秒
 * 不再立即拼接 -D 到 cmd，最终 -D 值由 validate_parsed_tasks 中与 run_time 取最小值后统一拼接
 */
static int handle_d_field(perftest_param_t *cur_task, const char *value, conf_parse_ctx_t *conf_ctx)
{
    char *endptr = NULL;

    cur_task->conf_d_val = (unsigned int)strtoul(value, &endptr, NUMBER_BASE);
    if (endptr == value || *endptr != '\0') {
        hccn_err("Invalid D value '%s' in config file.", value);
        PERFTEST_ERR_TASK(cur_task->task_id);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    if (cur_task->conf_d_val < URMA_PERFTEST_RUN_TIME_MIN || cur_task->conf_d_val > URMA_PERFTEST_RUN_TIME_MAX) {
        hccn_err("D value %u out of range [%u, %u] in config file.", cur_task->conf_d_val, URMA_PERFTEST_RUN_TIME_MIN,
                 URMA_PERFTEST_RUN_TIME_MAX);
        PERFTEST_ERR_TASK(cur_task->task_id);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    return 0;
}

/**
 * validate_s_range - 校验配置文件中 -s 参数范围（多任务模式下限制 [1048576, 16777216]）
 */
static int validate_s_range(const char *value, conf_parse_ctx_t *conf_ctx)
{
    unsigned int s_val;
    char *endptr = NULL;

    s_val = (unsigned int)strtoul(value, &endptr, NUMBER_BASE);
    if (endptr == value || *endptr != '\0') {
        hccn_err("Invalid s value '%s' in config file.", value);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    if (s_val < CONF_S_MIN || s_val > CONF_S_MAX) {
        hccn_err("s value %u out of range [%u, %u] in config file.", s_val, CONF_S_MIN, CONF_S_MAX);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    return 0;
}

/**
 * append_final_d_param - 计算最终 -D 属性值并拼接到 cmd
 * 最终 -D 值 = min(配置文件中的 -D 值, urma_perftest_run_time 有效值)，
 * 一方未配置时取已配置方的值；两者均未配置时 0（不拼接 -D）
 */
static int append_final_d_param(perftest_param_t *task, unsigned int run_time)
{
    unsigned int final_d;
    unsigned int conf_d = task->conf_d_val;
    int ret;

    if (conf_d == 0 && run_time == 0) {
        return 0;
    }
    if (conf_d == 0) {
        final_d = run_time;
    } else if (run_time == 0) {
        final_d = conf_d;
    } else {
        final_d = (conf_d < run_time) ? conf_d : run_time;
    }

    ret = append_cmd_param(task, "-D %u ", final_d);
    CHK_PRT_RETURN(ret != 0, hccn_err("append final -D failed. (ret=%d)", ret), ret);
    return 0;
}

/**
 * handle_special_fields - 处理配置文件中的特殊字段
 * 返回: 0 特殊字段已处理, 1 走通用处理, 负值失败
 */
static int handle_special_fields(perftest_param_t *cur_task, const char *key, const char *value,
                                 conf_parse_ctx_t *conf_ctx)
{
    int range_ret;

    if (strcmp(key, "dev") == 0) {
        return handle_dev_field(cur_task, value);
    }
    if (strcmp(key, "type") == 0) {
        return handle_type_field(cur_task, value, conf_ctx);
    }
    if (strcmp(key, "y") == 0) {
        return handle_y_field(cur_task, value, &conf_ctx->has_y_param, conf_ctx);
    }
    if (strcmp(key, "urma_perftest_run_time") == 0) {
        hccn_err("urma_perftest_run_time must be defined before task, not inside a task.");
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    if (strcmp(key, "hugepage_size") == 0) {
        return handle_hugepage_field(cur_task, value, conf_ctx);
    }
    if (strcmp(key, "page_size") == 0) {
        hccn_err("not support --page_size");
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    if (strcmp(key, "D") == 0) {
        return handle_d_field(cur_task, value, conf_ctx);
    }
    if (strcmp(key, "s") == 0) {
        range_ret = validate_s_range(value, conf_ctx);
        if (range_ret != 0) {
            return range_ret;
        }
        return GENERAL_TYPE; /* 校验通过，继续走通用处理拼接cmd */
    }
    return GENERAL_TYPE;
}

/**
 * validate_task_fields - 校验单个任务的必填字段
 */
static int validate_task_fields(perftest_param_t *perftest_param, conf_parse_ctx_t *conf_ctx)
{
    if (perftest_param->dev_name[0] == '\0') {
        hccn_err("Task %u missing 'dev' field.", perftest_param->task_id);
        PERFTEST_ERR_TASK(perftest_param->task_id);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    if (perftest_param->cmd_type == CMD_TYPE_INVALID || perftest_param->cmd_type == RESET_TYPE) {
        hccn_err("Task %u has invalid or missing 'type' field.", perftest_param->task_id);
        PERFTEST_ERR_TASK(perftest_param->task_id);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }
    return 0;
}

/**
 * validate_parsed_tasks - 后置校验已解析的任务数据
 */
static int validate_parsed_tasks(perftest_multi_param_t *multi_param, conf_parse_ctx_t *conf_ctx, const char *mode_str)
{
    unsigned int i;
    unsigned int run_time = conf_ctx->global_run_time;
    perftest_param_t *param_t;
    int ret;

    if (conf_ctx->task_count == 0) {
        hccn_err("No matching tasks found in config file for mode '%s'.", mode_str);
        TOOL_PRINT_ERR("Environment error: No matching tasks found in config file for mode '%s'.", mode_str);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }

    // 配置了 -y 但未显式配置 urma_perftest_run_time 时，默认使用最大值 600
    // 未配置 -y 时不设置默认 urma_perftest_run_time（run_time 保持 0，不参与最终 -D 计算）
    if (conf_ctx->has_y_param && !conf_ctx->run_time_specified) {
        run_time = URMA_PERFTEST_RUN_TIME_MAX;
    }

    for (i = 0; i < conf_ctx->task_count; i++) {
        param_t = &multi_param->tasks[i];
        ret = validate_task_fields(param_t, conf_ctx);
        if (ret != 0) {
            return ret;
        }
        param_t->run_time = run_time;
        ret = append_final_d_param(param_t, run_time);
        if (ret != 0) {
            return ret;
        }
    }

    multi_param->task_num = conf_ctx->task_count;
    multi_param->cs_type = conf_ctx->target_cs_type;
    multi_param->urma_perftest_run_time = run_time;
    return 0;
}

/**
 * check_config_key_dup - 检查当前任务section内配置key是否重复配置
 */
static int check_config_key_dup(conf_parse_ctx_t *conf_ctx, const char *key)
{
    unsigned int i;
    int ret;

    for (i = 0; i < conf_ctx->section_key_count; i++) {
        if (strcmp(conf_ctx->seen_keys[i], key) != 0) {
            continue;
        }
        hccn_err("Duplicate config key '%s' in task %u.", key, conf_ctx->cur_task->task_id);
        PERFTEST_ERR_TASK(conf_ctx->cur_task->task_id);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }

    if (conf_ctx->section_key_count >= MAX_TASK_KEYS) {
        hccn_err("Too many config keys in task %u, max is %d.", conf_ctx->cur_task->task_id, MAX_TASK_KEYS);
        PERFTEST_ERR_TASK(conf_ctx->cur_task->task_id);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }

    ret = strncpy_s(conf_ctx->seen_keys[conf_ctx->section_key_count], CONF_KEY_LEN, key, strlen(key) + 1);
    CHK_PRT_RETURN(ret != 0, hccn_err("strncpy_s seen_keys failed. (ret=%d)", ret), TOOL_ENOMEM);
    conf_ctx->section_key_count++;
    return 0;
}

static int process_target_kv(const char *line, perftest_param_t *cur_task, conf_parse_ctx_t *conf_ctx)
{
    char key[CONF_KEY_LEN] = {0}, value[CONF_VALUE_LEN] = {0};
    int ret = parse_key_value(line, key, value, conf_ctx);
    if (ret != 0) {
        hccn_err("Invalid config line format, expected key=value: '%s'", line);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }

    ret = check_config_key_dup(conf_ctx, key);
    if (ret != 0) {
        return ret;
    }

    ret = handle_special_fields(cur_task, key, value, conf_ctx);
    if (ret != 0 && ret != GENERAL_TYPE) {
        hccn_err("Failed to handle field '%s=%s' in task %u.", key, value, cur_task->task_id);
        return ret;
    }
    if (ret != GENERAL_TYPE) {
        return ret;
    }

    ret = handle_general_fields(cur_task, key, value, conf_ctx);
    if (ret != 0) {
        hccn_err("Unsupported config key '%s' in task %u.", key, cur_task->task_id);
        return ret;
    }
    return ret;
}

/**
 * handle_global_kv_line - 处理解析到有效 section 之前的全局配置行
 * urma_perftest_run_time 只允许声明在所有 section 之前（全局位置），不允许在 section 内定义；
 * 返回: 0 处理成功, 其他值失败
 */
static int handle_global_kv_line(const char *line, conf_parse_ctx_t *conf_ctx)
{
    char key[CONF_KEY_LEN] = {0};
    char value[CONF_VALUE_LEN] = {0};
    int ret;

    ret = parse_key_value(line, key, value, conf_ctx);
    if (ret != 0) {
        hccn_err("Invalid global config line format, expected key=value: '%s'", line);
        return ret;
    }

    if (strcmp(key, "urma_perftest_run_time") != 0) {
        hccn_err("Unsupported global config key '%s', only 'urma_perftest_run_time' is allowed.", key);
        PERFTEST_ERR_LINE(conf_ctx->line_no);
        return TOOL_PRIVATE_CONF_TASK_ERR;
    }

    return handle_run_time_field(value, &conf_ctx->run_time_specified, &conf_ctx->global_run_time, conf_ctx);
}

/**
 * parse_conf_line - 处理配置文件中的单行内容
 * 返回: 0 继续, 非0非1(IGNORE_TYPE)出错需中断
 */
static int parse_conf_line(const char *line, conf_parse_ctx_t *conf_ctx, perftest_multi_param_t *multi_param)
{
    int ret;

    if (line[0] == '[') {
        ret = handle_section_line(line, conf_ctx, multi_param);
        if (ret != 0 && ret != IGNORE_TYPE) {
            return ret;
        }
        conf_ctx->cur_task = (conf_ctx->in_target_section && conf_ctx->task_count > 0) ?
                                 &multi_param->tasks[conf_ctx->task_count - 1] :
                                 NULL;
        return 0;
    }

    if (conf_ctx->in_target_section && conf_ctx->cur_task != NULL) {
        ret = process_target_kv(line, conf_ctx->cur_task, conf_ctx);
        if (ret != 0) {
            return ret;
        }
        return 0;
    }

    if (conf_ctx->in_section) {
        return 0; // 非目标 section 内的配置行，跳过
    }

    // 解析到有效 section 之前：urma_perftest_run_time 只允许在所有 section 之前定义，需解析校验
    return handle_global_kv_line(line, conf_ctx);
}

/**
 * tool_parse_perftest_conf - 解析配置文件并生成多任务参数
 * @conf_path:   配置文件路径
 * @mode_str:    "server" 或 "client"（已由 assign_mode 校验）
 * @multi_param: 输出：多任务参数结构体
 * @return:      0 成功，非0失败
 */
int tool_parse_perftest_conf(const char *conf_path, const char *mode_str, perftest_multi_param_t *multi_param)
{
    FILE *fp = NULL;
    char *line = NULL;
    conf_parse_ctx_t conf_ctx = {0};
    int ret;

    conf_ctx.target_cs_type = mode_str_to_cs_type(mode_str);

    if (validate_firmware_path(conf_path) != 0) {
        hccn_err("Config file path '%s' not exist or not readable.", conf_path);
        return TOOL_PRIVATE_ARGS_VALUE_ERR;
    }

    fp = fopen(conf_path, "r");
    if (fp == NULL) {
        hccn_err("Failed to open config file: %s", conf_path);
        return TOOL_PRIVATE_ARGS_VALUE_ERR;
    }

    line = (char *)calloc(CONF_LINE_MAX_LEN, sizeof(char));
    if (line == NULL) {
        hccn_err("Failed to alloc line buffer.");
        ret = TOOL_ENOMEM;
        goto out_close;
    }

    while (fgets(line, CONF_LINE_MAX_LEN, fp) != NULL) {
        conf_ctx.line_no++;
        (void)trim(line, strlen(line));
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        ret = parse_conf_line(line, &conf_ctx, multi_param);
        if (ret != 0) {
            goto out_free;
        }
    }

    ret = validate_parsed_tasks(multi_param, &conf_ctx, mode_str);

out_free:
    free(line);
out_close:
    (void)fclose(fp);
    return ret;
}

static void tool_urma_perftest_help_dev_opts(struct command_context *ctx)
{
    TOOL_PRINT_CMD("-t", "-urma_perftest", "urma perftest operations");
    tool_print_npu_info(DEV_DEV_ATTR);
    tool_print_dev_info(DEV_UDMA_DEV);
    TOOL_PRINT_OPT("-type <type>", "urma perftest type");
    TOOL_PRINT_OPT("      <read_bw>", "test for read bandwidth");
    TOOL_PRINT_OPT("      <write_bw>", "test for write bandwidth");
    TOOL_PRINT_OPT("      <read_lat>", "test for read latency");
    TOOL_PRINT_OPT("      <write_lat>", "test for write latency");
    TOOL_PRINT_OPT("      <reset>", "kill device's all perftest process, reset urma perftest");
    TOOL_PRINT_OPT("[-B]", "measure bidirectional bandwidth, only support on bw type");
    TOOL_PRINT_OPT("[-C <dep>]", "size of jfc depth, default 4096 for bw, 1 for lat, range [0, 2147483647]");
    TOOL_PRINT_OPT("[-D <second>]", "run test for a customized period of seconds, this cfg will covers option -n, "
                                    "range [4, 1500]");
    TOOL_PRINT_OPT("[--eid_idx <eid>]", "specified eid index of device, range [0, 2147483647]");
    TOOL_PRINT_OPT("[-F]", "to report warnings when CPU frequency drifts");
    TOOL_PRINT_OPT("[-I <size>]", "max size of message to be sent in inline, "
                                  "default 0 for bw, 220 for lat, range [0, 912]");
    TOOL_PRINT_OPT("[-J <jetty>]", "num of jettys, only support on bw type, default 1, range [1, 65535]");
    TOOL_PRINT_OPT("[-n <iters>]", "number of exchanges, default 50000 for bw, 10000 for lat, range [5, 2147483647]");
    TOOL_PRINT_OPT("[-l <size>]", "post list of send WQEs of <list size> size (jfs_post_list), default 1, "
                                  "range [1, 2147483647]");
    TOOL_PRINT_OPT("[-O <priority>]", "set the priority of JFS, range [0, 15]");
    TOOL_PRINT_OPT("[-p <mode>]", "transport mode: 0 for RM, 1 for RC, default 0, range [0, 1]");
    TOOL_PRINT_OPT("[-P <id>]", "server port for bind or connect, default 21115, range [0, 65535]");
    TOOL_PRINT_OPT("[-Q <num>]", "generate Cqe only after <-Q> completion, default 100, range [1, 1024]");
    TOOL_PRINT_OPT("[-r <size>]", "post list of receive WQEs of <list size> size (jfr_post_list), default 1, "
                                  "range [1, 2147483647]");
    TOOL_PRINT_OPT("[-R <dep>]", "size of jfr depth, default 512 for bw, 1 for lat, range [1, 32768]");
    TOOL_PRINT_OPT("[-s <size>]", "size of message to exchange, default 65536 for bw, 2 for lat, "
                                  "range [1, 2147483647]");
    TOOL_PRINT_OPT("[-S <ip>]", "server ip for bind or connect, such as x.x.x.x");
    TOOL_PRINT_OPT("[-T <dep>]", "size of jfs depth, default 128 for bw, 1 for lat, range [1, 15000]");
    TOOL_PRINT_OPT("[-w]", "choose to use warm_up function, only effective in read/write bw type");
    TOOL_PRINT_OPT("[--enable_imm]", "enable immediate data for write");
    TOOL_PRINT_OPT("[--sge_num <num>]", "set sge_num for wr, range [1, 2147483647]");
    TOOL_PRINT_OPT("[--sip <ip>]", "set urma perftest source ip address, such as x.x.x.x");
    TOOL_PRINT_OPT("[--dip <ip>]", "set urma perftest dest ip address, such as x.x.x.x");
    TOOL_PRINT_OPT("[--tp_aware]", "enable tp aware connect");
    TOOL_PRINT_OPT("[--tp_reuse]", "reuse tp in RM mode if enable tp aware");
    TOOL_PRINT_OPT("[--ctp]", "Use ctp");
    TOOL_PRINT_OPT("[--hugepage_size <2MB>]", "page size for allocated memory, only support 2MB");
    TOOL_PRINT_OPT("[--bind_ip <ip>]", "the ip for bind, such as x.x.x.x");
    TOOL_PRINT_OPT("[--dscp <dscp>]", "set dscp, range [0, 63]");
    TOOL_PRINT_OPT("[--sl <sl>]", "service level, range [0, 15]");
    TOOL_PRINT_OPT("[--page_size <size>]", "page size for allocated memory, must be a multiple of 4096, default 4096, "
                                           "range [4096, 4294967295]");
}

static void tool_urma_perftest_help_npu_opts(struct command_context *ctx)
{
    if (tool_is_pcie_board(ctx) == true) {
        return;
    }
    TOOL_PRINT_CMD("-t", "-urma_perftest", "urma perftest operations");
    tool_print_npu_info(DEV_NPU_ATTR);
    TOOL_PRINT_OPT("[-task_conf <path>]", "config file path for multi-task perftest (mutually exclusive with -d)");
    TOOL_PRINT_OPT("[-mode <server|client>]",
                   "start server or client tasks from config file (required with -task_conf)");
    TOOL_PRINT_OPT("[-reset]", "kill all urma perftest tasks on device");
    TOOL_PRINT_OPT("", "modifying the parameters will influence the results of urma_perftest");
    TOOL_PRINT_OPT("", "systematic parameter tuning enables the identification of optimal network performance");
}

// ======================== 帮助信息 ========================

static void tool_urma_perftest_help_test(struct command_context *ctx)
{
    tool_urma_perftest_help_dev_opts(ctx);
    tool_urma_perftest_help_npu_opts(ctx);
}

void tool_urma_perftest_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_urma_perftest_help(ctx, MODE_GET);
            tool_urma_perftest_help(ctx, MODE_TEST);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-urma_perftest", "urma perftest get info");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_UDMA_DEV);
            break;
        case MODE_TEST:
            tool_urma_perftest_help_test(ctx);
            break;
        default:
            break;
    }
}

// ======================== 命令执行函数 ========================

int tool_reset_urma_perftest(struct command_context *ctx)
{
    int ret = 0;
    struct product_channel_msg msg = {0};

    SET_PRODUCT_MSG(msg, NULL, 0, NULL, 0);
    ret = product_host_device_channel(ctx, CMD_RESET_URMA_PERFTEST, &msg);
    if (ret != 0) {
        hccn_err("urma perftest reset status fail. (ret=%d)", ret);
        return ret;
    }

    TOOL_PRINT_INFO("All urma perftest tasks have been reset.");
    return 0;
}

int tool_get_urma_perftest_status(struct command_context *ctx, perftest_status_t *status)
{
    int ret = 0;
    struct product_channel_msg msg = {0};

    SET_PRODUCT_MSG(msg, NULL, 0, status, sizeof(perftest_status_t));
    ret = product_host_device_channel(ctx, CMD_GET_URMA_PERFTEST_STATUS, &msg);
    if (ret != 0) {
        hccn_err("get urma perftest status failed. (ret=%d)", ret);
        return ret;
    }

    return 0;
}

/**
 * tool_check_urma_perftest_env - 环境预检查，检查是否有正在运行的测试
 */
static int tool_check_urma_perftest_env(struct command_context *ctx, unsigned char cs_type)
{
    int ret;
    perftest_status_t status = {0};
    unsigned int i;
    enum perftest_status *statuses;

    ret = tool_get_urma_perftest_status(ctx, &status);
    if (ret != 0) {
        return ret;
    }

    // 根据 cs_type 选择对应的状态数组检查
    statuses = (cs_type == CLIENT_TYPE) ? status.client_status : status.server_status;
    for (i = 0; i < MAX_PERFTEST_TASK_NUM; i++) {
        if (statuses[i] == PERFTEST_STATUS_DOING || statuses[i] == PERFTEST_STATUS_DONE) {
            TOOL_PRINT_ERR("Environment error: Urma perftest is doing, please try later.");
            return DSMI_EXE_ERR;
        }
    }

    return 0;
}

/**
 * tool_start_urma_perftest - 启动多个 urma_perftest 任务
 * 统一使用 perftest_multi_param_t 传输，单任务只是 task_num=1 的特例
 */
static int tool_start_urma_perftest(struct command_context *ctx, perftest_multi_param_t *multi_param)
{
    int ret = 0;
    struct product_channel_msg msg = {0};

    // 环境预检查
    ret = tool_check_urma_perftest_env(ctx, multi_param->cs_type);
    if (ret != 0) {
        return ret;
    }

    SET_PRODUCT_MSG(msg, multi_param, sizeof(perftest_multi_param_t), NULL, 0);
    ret = product_host_device_channel(ctx, CMD_START_URMA_PERFTEST, &msg);
    if (ret != 0) {
        hccn_err("Start multi urma perftest failed. (ret=%d)", ret);
        if (ret == TOOL_DEV_NAME_ERR) {
            TOOL_PRINT_ERR("Invalid input: target dev_name not found, please check.");
            return ret;
        }
        return ret;
    }

    TOOL_PRINT_INFO("Started %u urma perftest tasks.", multi_param->task_num);
    return 0;
}

static int tool_check_tasks_status(perftest_status_t *status, perftest_multi_param_t *multi_param, bool *all_done)
{
    unsigned int i;
    int cur_status = PERFTEST_STATUS_DOING;
    enum perftest_status *statuses = NULL;

    *all_done = true;
    statuses = (multi_param->cs_type == CLIENT_TYPE) ? status->client_status : status->server_status;

    for (i = 0; i < multi_param->task_num; i++) {
        if (statuses[i] == PERFTEST_STATUS_DOING) {
            *all_done = false;
            continue;
        }
        if (statuses[i] == PERFTEST_STATUS_ERROR) {
            cur_status = PERFTEST_STATUS_ERROR;
            continue;
        }
        if (statuses[i] == PERFTEST_STATUS_RESET) {
            cur_status = PERFTEST_STATUS_RESET;
        }
    }
    if (cur_status != PERFTEST_STATUS_RESET && *all_done == true) {
        cur_status = PERFTEST_STATUS_DONE;
    }
    TOOL_PRINT_INFO("Dsmi get perftest status end. (status=%d)", cur_status);
    if (cur_status == PERFTEST_STATUS_RESET) {
        return TOOL_PERFTEST_RESET;
    }
    return 0;
}

/**
 * tool_waiting_urma_perftest_finish - 等待多个任务完成
 */
static int tool_waiting_urma_perftest_finish(struct command_context *ctx, perftest_multi_param_t *multi_param)
{
    int ret;
    int local_wait_num = MAX_PERFTEST_WAITING_TIMES;
    perftest_status_t status = {0};
    bool all_done = false;

    while (1) {
        sleep(URMA_PERFTEST_WAIT_TIME);

        ret = tool_get_urma_perftest_status(ctx, &status);
        if (ret != 0) {
            return ret;
        }

        ret = tool_check_tasks_status(&status, multi_param, &all_done);
        if (ret != 0) {
            return ret;
        } else if (all_done == true) {
            break;
        }

        // 内存不足检查
        if (status.free_mem <= MEM_MIN) {
            ret = tool_reset_urma_perftest(ctx);
            if (ret != 0) {
                return ret;
            }
            return TOOL_PERFTEST_NOMEM;
        }

        // 超时检查
        local_wait_num--;
        if (local_wait_num <= 0) {
            ret = tool_reset_urma_perftest(ctx);
            if (ret != 0) {
                return ret;
            }
            return TOOL_PERFTEST_TIME_OUT;
        }
    }

    return 0;
}

/**
 * get_local_report_file_name - 生成本地报告文件名
 * 格式：npu_[id]_<devname>_<role>/<devname>_<role>_task<id>_result.txt
 */
static int get_local_report_file_name(const perftest_param_t *task, int logic_id, char *buf, unsigned int size)
{
    const char *role_str = (task->cs_type == CLIENT_TYPE) ? "client" : "server";
    int ret;
    ret = snprintf_s(buf, size, size - 1, "npu_%d_%s_%s/%s_%s_task%u_result.txt", logic_id, task->dev_name, role_str,
                     task->dev_name, role_str, task->task_id);
    CHK_PRT_RETURN(ret < 0, hccn_err("snprintf_s report file name failed. (ret=%d)", ret), DSMI_EXE_ERR);
    return ret;
}

/**
 * create_report_dir - 从文件路径中提取目录并创建
 */
static int create_report_dir(const char *file_path)
{
    char dir_path[MAX_TASK_CONF_PATH_LEN] = {0};
    const char *slash = strrchr(file_path, '/');
    unsigned int dir_len;
    int ret;

    if (slash == NULL) {
        return 0; // 无子目录，无需创建
    }
    dir_len = (unsigned int)(slash - file_path);
    if (dir_len >= sizeof(dir_path)) {
        hccn_err("directory path too long. (dir_len=%u, max=%zu)", dir_len, sizeof(dir_path) - 1);
        return TOOL_ENOMEM;
    }
    ret = memcpy_s(dir_path, sizeof(dir_path), file_path, dir_len);
    CHK_PRT_RETURN(ret != 0, hccn_err("memcpy_s dir_path failed. (ret=%d)", ret), TOOL_ENOMEM);
    dir_path[dir_len] = '\0';
    if (mkdir(dir_path, MKDIR_PERM) != 0 && errno != EEXIST) {
        hccn_err("Failed to create directory: %s", dir_path);
        return DSMI_EXE_ERR;
    }
    return 0;
}

/**
 * tool_transfer_perftest_report - 多任务报告回传到本地文件
 * 从 device 读取每个任务的报告，写入本地文件，输出本地数据存储路径
 */
static int transfer_single_report(struct command_context *ctx, perftest_param_t *task)
{
    int ret = 0;
    char *report = NULL;
    struct product_channel_msg msg = {0};
    char local_file[RESULT_FILE_NAME_LEN] = {0};
    FILE *fp = NULL;

    report = (char *)calloc(MAX_REPORT_LEN, sizeof(char));
    if (report == NULL) {
        roce_err("calloc report failed for task %u.", task->task_id);
        return -ENOMEM;
    }

    SET_PRODUCT_MSG(msg, task, sizeof(perftest_param_t), report, MAX_REPORT_LEN);
    ret = product_host_device_channel(ctx, CMD_GET_URMA_PERFTEST_REPORT, &msg);
    if (ret != 0) {
        hccn_err("get urma perftest report failed for task %u. (ret=%d)", task->task_id, ret);
        goto out_free;
    }

    ret = get_local_report_file_name(task, ctx->npu_info.logic_id, local_file, RESULT_FILE_NAME_LEN);
    if (ret < 0) {
        goto out_free;
    }

    ret = create_report_dir(local_file);
    if (ret != 0) {
        goto out_free;
    }

    fp = fopen(local_file, "w");
    if (fp == NULL) {
        hccn_err("Failed to open local report file: %s", local_file);
        ret = DSMI_EXE_ERR;
        goto out_free;
    }

    if (fputs(report, fp) < 0) {
        hccn_err("Failed to write report to local file: %s", local_file);
        ret = DSMI_EXE_ERR;
        goto out_close;
    }

    TOOL_PRINT_INFO("Report saved to: %s", local_file);

out_close:
    (void)fclose(fp);
out_free:
    free(report);
    return ret;
}

int tool_transfer_perftest_report(struct command_context *ctx, perftest_multi_param_t *multi_param)
{
    int ret = 0;
    unsigned int i;

    for (i = 0; i < multi_param->task_num; i++) {
        ret = transfer_single_report(ctx, &multi_param->tasks[i]);
        if (ret != 0) {
            if (ret != -ENOMEM) {
                continue;
            }
            return ret;
        }
    }

    return ret;
}

/**
 * tool_handle_urma_perftest - 并发打流主流程
 * 单任务和多任务统一走此流程，单任务只是 task_num=1 的特例
 */
static int tool_handle_urma_perftest(struct command_context *ctx, perftest_multi_param_t *multi_param)
{
    int ret = 0;
    char *report = NULL;
    struct product_channel_msg msg = {0};

    ret = tool_start_urma_perftest(ctx, multi_param);
    if (ret != 0) {
        hccn_err("start urma perftest failed. (ret=%d)", ret);
        return ret;
    }

    ret = tool_waiting_urma_perftest_finish(ctx, multi_param);
    if (ret != 0) {
        hccn_err("waiting urma perftest finish failed. (ret=%d)", ret);
        return ret;
    }

    // 区分单任务和多任务的报告处理
    if (multi_param->task_num == 1 && multi_param->tasks[0].mode == PERFTEST_CMD_SINGLE) {
        // 单任务模式：直接打印报告内容（与原有逻辑一致）
        report = (char *)calloc(MAX_REPORT_LEN, sizeof(char));
        if (report == NULL) {
            roce_err("Tool handle urma perftest calloc report failed.");
            return -ENOMEM;
        }

        SET_PRODUCT_MSG(msg, &multi_param->tasks[0], sizeof(perftest_param_t), report, MAX_REPORT_LEN);
        ret = product_host_device_channel(ctx, CMD_GET_URMA_PERFTEST_REPORT, &msg);
        if (ret != 0) {
            hccn_err("get urma perftest report failed. (ret=%d)", ret);
        } else {
            TOOL_PRINT_INFO("urma_perftest_report:\n%s", report);
        }

        free(report);
        report = NULL;
    } else {
        // 多任务模式：从device读取报告写入本地文件，输出本地路径
        ret = tool_transfer_perftest_report(ctx, multi_param);
        if (ret != 0) {
            hccn_err("transfer perftest report failed. (ret=%d)", ret);
        }
    }

    return ret;
}

const char *tool_tp_type_to_str(unsigned int tp_type)
{
    if (tp_type == RTP_TYPE) {
        return " RTP ";
    } else if (tp_type == CTP_TYPE) {
        return " CTP ";
    } else if (tp_type == UTP_TYPE) {
        return " UTP ";
    }
    return " INV ";
}

static int tool_print_perftest_info_to_table(struct command_context *ctx, perftest_info_t *info)
{
    int ret, i;
    char tp_type[PRIORITY_INFO_LEN] = {0};

    malloc_table_advance("ID", TOOL_TABLE_ROW_1, TOOL_TABLE_COL_7, "Max_jetty", TYPE_UINT, "Max_jfr", TYPE_UINT,
                         "Max_jfs_depth", TYPE_UINT, "Max_jfc_depth", TYPE_UINT, "Max_jfs_sge", TYPE_UINT,
                         "Max_jfr_sge", TYPE_UINT, "Max_jfs_rsge", TYPE_UINT);
    ret = SET_ENTIRE_ROW(0, ctx->npu_info.logic_id, ctx->dev_name, info->max_jetty, info->max_jfr, info->max_jfs_depth,
                         info->max_jfc_depth, info->max_jfs_sge, info->max_jfr_sge, info->max_jfs_rsge);
    if (ret) {
        hccn_err("failed to make urma_perftest max info table. (ret=%d)", ret);
        clean_table();
        return TOOL_TABLE_ERROR;
    }
    print_table();
    clean_table();

    for (i = 0; i < MAX_PRIORITY_CNT; i++) {
        ret = strcat_s(tp_type, PRIORITY_INFO_LEN, tool_tp_type_to_str(info->tp_type[i]));
        CHK_PRT_RETURN(ret != 0, hccn_err("strcat_s tp_type failed. (ret=%d)", ret), DSMI_EXE_ERR);
    }

    malloc_table_advance("ID", TOOL_TABLE_ROW_2, TOOL_TABLE_COL_2, "Items", TYPE_STR, "Value", TYPE_STR);
    ret = SET_ENTIRE_ROW(0, ctx->npu_info.logic_id, ctx->dev_name, "Priority",
                         " 0    1    2    3    4    5    6    7    8    9    10   11   12   13   14   15  ");
    ret += SET_ENTIRE_ROW(1, ctx->npu_info.logic_id, ctx->dev_name, "Tp_type", tp_type);
    if (ret) {
        hccn_err("failed to make urma_perftest priority info table. (ret=%d)", ret);
        clean_table();
        return TOOL_TABLE_ERROR;
    }
    print_table();
    clean_table();

    return 0;
}

int tool_get_urma_perftest_info(struct command_context *ctx)
{
    int ret;
    perftest_info_t info = {0};
    struct product_channel_msg msg = {0};

    SET_PRODUCT_MSG(msg, NULL, 0, &info, sizeof(perftest_info_t));
    ret = product_host_device_channel(ctx, CMD_GET_URMA_PERFTEST_INFO, &msg);
    if (ret != 0) {
        if (ret == TOOL_DEV_NAME_ERR) {
            return ret;
        } else {
            hccn_err("get urma perftest info failed. (ret=%d)", ret);
        }
        return ret;
    }

    ret = tool_print_perftest_info_to_table(ctx, &info);
    if (ret) {
        hccn_err("failed to print urma_perftest info. (ret=%d)", ret);
        return ret;
    }

    return 0;
}

/**
 * is_multi_task_mode - 判断是否为多任务（并发）模式
 */
static bool is_multi_task_mode(const perftest_param_t *param)
{
    return (param->mode == PERFTEST_CMD_MULTI);
}

/**
 * check_dev_name_conflict - 校验 -d 与其他模式的互斥关系
 * -d 指定设备名，仅单任务模式允许使用；多任务模式(-task_conf)和全局重置模式(-reset)与 -d 互斥。
 */
static int check_dev_name_conflict(const struct command_context *ctx, const perftest_param_t *param)
{
    if (ctx->dev_mask != DEV_DEV_ATTR) {
        return 0;
    }

    if (param->have_param == RESET_TYPE) {
        hccn_err("-d and -reset are mutually exclusive.");
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }

    if (is_multi_task_mode(param)) {
        hccn_err("-d and -task_conf are mutually exclusive.");
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }

    return 0;
}
static int check_urma_perftest_param(const perftest_param_t *param)
{
    // 校验: 单任务模式下 -type 为必选
    if (!is_multi_task_mode(param) && param->cmd_type == CMD_TYPE_INVALID) {
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }

    // 校验: -task_conf 和 -mode 必须共存
    if (is_multi_task_mode(param) != (bool)param->mode_set) {
        if (is_multi_task_mode(param)) {
            hccn_err("-task_conf requires -mode <server|client>.");
        } else {
            hccn_err("-mode requires -task_conf <path>.");
        }
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }
    return 0;
}

/**
 * fill_multi_param - 根据单任务/多任务模式填充 multi_param
 * 多任务模式解析配置文件，单任务模式将单个 param 转为 task_num=1 的特例
 */
static int fill_multi_param(struct command_context *ctx, perftest_param_t *param, perftest_multi_param_t *multi_param)
{
    int ret;

    if (is_multi_task_mode(param)) {
        // 并发模式：解析配置文件
        // param->cmd 存储的是 -task_conf 的值（路径），param->type 存储的是 -mode 的值
        ret = tool_parse_perftest_conf(param->cmd, param->type, multi_param);
        if (ret != 0) {
            hccn_err("Parse perftest config failed. (ret=%d)", ret);
            return ret;
        }
    } else {
        // 单任务模式：将单个 param 转为 multi_param（task_num=1 的特例）
        ret = memcpy_s(param->dev_name, DEV_NAME_LEN, ctx->dev_name, DEV_NAME_LEN);
        if (ret != 0) {
            hccn_err("Failed to copy the slave name. (ret=%d)", ret);
            return TOOL_ENOMEM;
        }

        multi_param->task_num = 1;
        multi_param->cs_type = param->cs_type;
        ret = memcpy_s(&multi_param->tasks[0], sizeof(perftest_param_t), param, sizeof(perftest_param_t));
        if (ret != 0) {
            hccn_err("memcpy_s param to multi_param failed. (ret=%d)", ret);
            return TOOL_ENOMEM;
        }
        multi_param->tasks[0].task_id = 1;
        multi_param->tasks[0].urma_id = 0;
        multi_param->tasks[0].mode = PERFTEST_CMD_SINGLE;
    }

    return 0;
}

int tool_urma_perftest_exec(struct command_context *ctx)
{
    int ret = 0;
    perftest_param_t *param = NULL;
    perftest_multi_param_t *multi_param = NULL;

    if (ctx->mode == MODE_GET) {
        return tool_get_urma_perftest_info(ctx);
    }

    param = (perftest_param_t *)ctx->cmd_args;

    ret = check_dev_name_conflict(ctx, param);
    if (ret != 0) {
        return ret;
    }
    if (param->have_param == RESET_TYPE || is_multi_task_mode(param) || (bool)param->mode_set) {
        if (tool_is_pcie_board(ctx) == true) {
            return TOOL_UNSUPPORT_BOARD;
        }
    }

    if (param->cmd_type == RESET_TYPE || param->mode == PERFTEST_CMD_RESET) {
        return tool_reset_urma_perftest(ctx);
    }
    ret = check_urma_perftest_param(param);
    if (ret != 0) {
        return ret;
    }

    multi_param = calloc(1, sizeof(perftest_multi_param_t));
    CHK_PRT_RETURN(multi_param == NULL, hccn_err("Failed to alloc multi_param."), TOOL_ENOMEM);

    ret = fill_multi_param(ctx, param, multi_param);
    if (ret != 0) {
        free(multi_param);
        multi_param = NULL;
        return ret;
    }

    ret = tool_handle_urma_perftest(ctx, multi_param);

    free(multi_param);
    multi_param = NULL;
    return ret;
}
