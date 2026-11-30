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
 * Description: Provide interfaces to call system/shell commands.
 * Author: Huawei
 * Create: 2026-06-02
 */
#ifndef _SUBPROCESS_H_
#define _SUBPROCESS_H_

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>

#include "dcmi_symbol_control.h"

#define SYSERR_COMMAND_NOT_FOUND 127

typedef struct {
    struct {
        size_t length; /* 输出实际长度，如果 length > (size - 1)，表明溢出 */
        size_t size;   /* 缓冲区大小 */
        char *data;    /* 缓冲区指针，实际可用长度为 min(length, size - 1) */
    } output;
    int status; /* 进程返回码 */
} process_result_t;

/**
 * @brief 执行命令并捕获标准输出，可指定 stderr 重定向目标
 *
 * @param file             可执行文件（PATH 中查找）
 * @param argv             参数数组，最后一个元素必须是 NULL
 * @param result           命令执行结果
 * @param redirect_stderr  stderr 重定向路径，为 NULL 时使用 "/dev/null"
 *
 * @return                 0 成功（可进一步检查返回码），非0 执行出错（系统错误）
 */
DCMIDLL_HIDDEN int run_cmd(const char *file, const char *const argv[], process_result_t *result,
                           const char *redirect_stderr);

/**
 * @brief 执行shell命令并捕获标准输出，可指定 stderr 重定向目标
 *
 * @param cmd              命令字符串
 * @param result           命令执行结果
 * @param redirect_stderr  stderr 重定向路径，为 NULL 时使用 "/dev/null"
 *
 * @return                 0 成功（可进一步检查返回码），非0 执行出错（系统错误）
 *
 * @note  调用本函数前，需自行检查 cmd 参数指向的字符串，避免命令注入。
 */
DCMIDLL_HIDDEN int run_shell(const char *cmd, process_result_t *result, const char *redirect_stderr);

#endif /* _SUBPROCESS_H_ */
