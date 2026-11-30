/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef __TOOL_PORT_DFX_H__
#define __TOOL_PORT_DFX_H__

#include "comm_port_dfx.h"

int tool_adapt_status_exec(struct command_context *ctx);
void tool_adapt_status_help(struct command_context *ctx, unsigned int mode);
int link_delay_assign(void *args, struct sub_option_entry *opt, value_union *type_val);
void get_link_delay_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count);
void *alloc_link_delay_args_init(void);
void tool_link_delay_help(struct command_context *ctx, unsigned int mode);
int tool_link_delay_exec(struct command_context *ctx);
int tool_set_link_delay_time(struct command_context *ctx, link_delay_set_status_t *status);
#endif
