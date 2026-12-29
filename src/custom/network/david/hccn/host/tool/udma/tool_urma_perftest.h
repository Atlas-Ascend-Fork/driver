/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or
 * modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 *
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS
 * SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT
 * NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of
 * the software repository for the full text of the License.
 */
/*
 * Description: URMA perftest command header file
 * Author: huawei
 * Create: 2026-05-21
 */
#ifndef TOOL_URMA_PERFTEST_H
#define TOOL_URMA_PERFTEST_H

#define URMA_PERFTEST_WAIT_TIME 1
#define MAX_PERFTEST_WAITING_TIMES 1600
#define MEM_MIN 3500
#define ARG_TMP_SIZE 60
#define PRIORITY_INFO_LEN 90
#define RTP_TYPE 1
#define CTP_TYPE 2
#define UTP_TYPE 4
#define CONF_LINE_MAX_LEN 5120 // 配置文件单行最大长度
#define CONF_SECTION_LEN 64    // section名称最大长度
#define CONF_KEY_LEN 64        // key最大长度
#define CONF_VALUE_LEN 256     // value最大长度
#define MODE_STR_LEN 10        // mode字符串最大长度

#include "comm_perftest_defs.h"

/* 配置文件解析公共错误类型，使用独立范围避免与其他错误码冲突 */
typedef enum {
    PERFTEST_CONF_ERR_INVALID_INPUT = 0x5001, /* 参数输入非法 */
    PERFTEST_CONF_ERR_FORMAT_INVALID,         /* 配置文件内容格式非法 */
    PERFTEST_CONF_ERR_TASK_PARAM_INVALID,     /* task任务参数非法 */
} perftest_conf_err_type_t;

void get_urma_perftest_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count);
void *alloc_urma_perftest_args_init(void);
int urma_perftest_assign(void *args, struct sub_option_entry *opt, value_union *type_val);
int tool_urma_perftest_exec(struct command_context *ctx);
void tool_urma_perftest_help(struct command_context *ctx, unsigned int mode);
int tool_parse_perftest_conf(const char *conf_path, const char *mode_str, perftest_multi_param_t *multi_param);
int tool_transfer_perftest_report(struct command_context *ctx, perftest_multi_param_t *multi_param);

#endif /* TOOL_URMA_PERFTEST_H */
