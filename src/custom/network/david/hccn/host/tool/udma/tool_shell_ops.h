/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef TOOL_SHELL_OPS_H
#define TOOL_SHELL_OPS_H

#include <stdbool.h>
#include "tool_param.h"
#include "dev_info_data.h"
#include "tool_cfg_ops.h"

#define ARP_MATCH_CNT 2
#define INVALID_GW 0xFFFFFFFF

#define UDHCPC_RUN_INFO_LEN 300

void tool_get_shell_cmds(struct cmd_entry **cmds, unsigned int *count);

/* Link helpers */
int tool_get_link_exec(struct command_context *ctx);
int tool_set_link_exec(struct command_context *ctx, bool skip_double_check);
int tool_set_link_up_recovery(struct command_context *ctx, struct set_link_args *link_args);
int tool_get_netdev_interface_status(struct command_context *ctx, int *interface_status);
int tool_set_link_for_exec_func(struct command_context *ctx, int interface_status, enum link_ops_type link_op);
int tool_exec_with_link_status(struct command_context *ctx, int (*exec_func)(struct command_context *ctx),
                               bool double_check_flag);

/* Status/Info */
int tool_get_netdev_status(struct command_context *ctx);
int tool_get_eth_test(struct command_context *ctx);

/* Bond helpers */
int tool_bond_attr_get(struct command_context *ctx);
int tool_bond_attr_set(struct command_context *ctx);
int tool_update_bond_attr_cfg(struct command_context *ctx);
int tool_get_lldp_eth_info(struct command_context *ctx);
void tool_display_stat_info(const struct ds_port_stat_info *stat_info);

/* MTU */
int tool_get_mtu_exec(struct command_context *ctx);
int tool_set_mtu_exec(struct command_context *ctx);

/* Gateway */
int tool_get_gateway_exec(struct command_context *ctx);
int tool_del_gateway_exec(struct command_context *ctx, unsigned int gw_ip);
int tool_inet_pton_ipv4_address(const char *str, unsigned int *ip);
int tool_check_ip_net_segment(struct ip_netmask_val *ip_netmask, const char *dip);
int tool_ip_get_gateway_conf(struct command_context *ctx, unsigned int *gateway);
int tool_ip_sync_handle_cfg_conf(bool has_conf, int slot_id, const unsigned int *gateway, unsigned int gw_conf);
int tool_ip_sync_hw_gateway_to_conf(struct command_context *ctx, unsigned int *gateway);
int tool_ip_set_gateway(struct command_context *ctx);
int tool_set_gateway_exec(struct command_context *ctx);

/* ARP */
int tool_arp_get(struct command_context *ctx);
int tool_prepare_arp_table_cfg(char match_list[][CONFLINE_LENGTH], struct command_context *ctx,
                               struct arp_cmd_args *arp_args);
int tool_fill_add_arp_conf_cmd(char cmd_buf[], unsigned int cmd_buf_len, struct command_context *ctx,
                               struct arp_cmd_args *arp_args);
int tool_update_arp_table_cfg(struct command_context *ctx);
int is_valid_arp_set_args(struct command_context *ctx, struct arp_cmd_args *arp_args);
int tool_arp_set(struct command_context *ctx);

/* MAC */
int tool_get_mac_exec(struct command_context *ctx);
int tool_set_mac_exec(struct command_context *ctx);

/* IP */
int tool_get_ip_exec(struct command_context *ctx);
int tool_write_ip_conf(struct command_context *ctx, const char *address, const char *netmask);
bool is_ipaddr_conflict(struct command_context *ctx);
int tool_transfer_check_netmask(unsigned int *netmask_ip);
int tool_set_ip_exec(struct command_context *ctx);

/* Loopback */
int tool_get_lb_exec(struct command_context *ctx);
int tool_set_lb_exec(struct command_context *ctx);

/* Prio TC */
int tool_get_prio_tc_info(struct command_context *ctx);
int tool_get_prio_tc_exec(struct command_context *ctx);
int tool_prio_tc_str2uint(const char prio_tc_str[], uint8_t prio_tc[PRIORITY_NUM], unsigned int prio_tc_len);
int tool_set_prio_tc_exec(struct command_context *ctx);

/* UDHCPC */
int tool_print_udhcpc_info(struct command_context *ctx);
int tool_set_udhcpc_get_exec(struct command_context *ctx);
int tool_set_udhcpc_exec(struct command_context *ctx);
int tool_set_udhcpc_release_exec(struct command_context *ctx);
int tool_add_udhcpc_conf(struct command_context *ctx);
int tool_del_udhcpc_conf(struct command_context *ctx);

/* DSCP to TC */
int tool_get_dscp_map_info(struct command_context *ctx);
int tool_get_dscp_to_tc_exec(struct command_context *ctx, struct netdev_info *ndev_info);

/* TC Stat */
int tool_get_tc_stat_exec(struct command_context *ctx);
int tool_set_tc_stat_exec(struct command_context *ctx);

#endif // TOOL_SHELL_OPS_H
