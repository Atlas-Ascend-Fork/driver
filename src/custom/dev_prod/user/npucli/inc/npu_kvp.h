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
 * Description: Provide KVP (Key Value Pair) field utility interfaces.
 * Author: Huawei
 * Create: 2026-06-12
 */
#ifndef _NPU_KVP_H_
#define _NPU_KVP_H_
#include <stdbool.h>

#define KVP_VALUE_MAX_SIZE 128

/* KVP (Key Value Pair) Field Structure */
typedef struct kvp_field {
    const char *name;
    char value[KVP_VALUE_MAX_SIZE];
    bool (*parse)(struct kvp_field *self);
} kvp_field_t;

/**
 * @brief 从输入字符串中解析给定字段的值。
 * @param buf     输入字符串（必须以零字符`\0`结束）
 * @param sep     键值分隔符（如 ':'）
 * @param fields  待解析的字段数组（每个字段的name成员都必须正确初始化）
 * @param count   字段个数
 * @return  0 成功，非0 解析失败
 */
int kvp_parse_values(const char *buf, char sep, kvp_field_t *fields, unsigned int count);

#endif /* _NPU_KVP_H_ */
