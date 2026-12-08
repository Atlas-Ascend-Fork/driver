/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
/*
 * Description: A5 hccn_tool product's diagnostic exec helper
 * Create: 2026-08-28
 */
#ifndef TOOL_DIAGNOSTIC_EXT_H
#define TOOL_DIAGNOSTIC_EXT_H

#include "tool_comm.h"

void get_diag_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count);
int diagnostic_arg_assign(void *args, struct sub_option_entry *opt, value_union *type_val);
void *alloc_diag_args_init(void);
int diagnostic_op_exec(struct command_context *ctx);
void diagnostic_help(struct command_context *ctx, unsigned int mode);

#endif
