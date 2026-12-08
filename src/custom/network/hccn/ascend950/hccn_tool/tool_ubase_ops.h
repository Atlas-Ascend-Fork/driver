/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef TOOL_UBASE_OPS_H
#define TOOL_UBASE_OPS_H

#include "ubase_cmd_data.h"
#include "tool_param.h"

#define UPGRADE_LANE_MAX_COUNT 3
#define UPGRADE_LANE_MAX_INTERVAL 10

struct upgrade_lane_param {
    unsigned char count;
    unsigned int interval[UPGRADE_LANE_MAX_COUNT];
    unsigned char interval_count;
};

void tool_get_ubase_cmds(struct cmd_entry **cmds, unsigned int *count);
int tool_tc_cfg_get_size(char *str_tc_buf, struct tc_cfg_info *tc_cfg);
int tool_tc_cfg_get_waterline(char *str_waterline, struct tc_cfg_info *tc_cfg);
int parse_qos_cfg(struct qos_map_info *qos_cfg, int qos_cnt, char *string);
int tool_set_qos_dscp_exec(struct command_context *ctx);
int tool_set_pfc_exec(struct command_context *ctx, struct netdev_info *ndev_info);
int tool_set_upgrade_lane_retry(struct command_context *ctx, struct upgrade_lane_param *param);
int tool_get_upgrade_lane_retry(struct command_context *ctx, struct upgrade_lane_param *param);

#endif // TOOL_UBASE_OPS_H
