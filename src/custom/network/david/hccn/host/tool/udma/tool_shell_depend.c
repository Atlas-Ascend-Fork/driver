/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <stdlib.h>
#include <string.h>
#include "securec.h"
#include "ds_net_interface.h"
#include "file_opt.h"
#include "hccn_err.h"
#include "hccn_comm.h"
#include "ds_data.h"
#include "shell_cmd_data.h"
#include "dev_info_data.h"
#include "tool_param.h"
#include "tool_cmd_err.h"
#include "tool_cfg_ops.h"
#include "tool_dev_info.h"
#include "tool_bw_ops.h"
#include "tool_log.h"
#include "tool_udis.h"
#include "tool_lib.h"
#include "tool_shell_ops.h"

int tool_get_link_exec(struct command_context *ctx)
{
    unsigned int size = sizeof(bool);
    struct dsmi_info info = {0};
    bool link_status;
    int ret = 0;

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, (char *)&link_status, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_INSPECT_LINK_STATUS, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get link status failed, ret:%d", ret), ret);

    if (link_status) {
        TOOL_PRINT_INFO("link status: UP");
    } else {
        TOOL_PRINT_INFO("link status: DOWN");
    }

    return 0;
}

int tool_set_link_up_recovery(struct command_context *ctx, struct set_link_args *link_args)
{
    struct command_context recovery_ctx = {0};
    int ret = 0;

    if (link_args->type != SET_LINK_UP || !hccn_check_is_bond_dev(ctx->dev_name)) {
        hccn_info("link_args->type:%d dev_name:%s, skip link up recovery", link_args->type, ctx->dev_name);
        return 0;
    }

    //  Skip first run: IP not restored yet at startup, setting gateway would fail
    if (!ctx->is_first_cfg) {
        (void)memcpy_s(&recovery_ctx, sizeof(struct command_context), ctx, sizeof(struct command_context));
        recovery_ctx.cmd_args = NULL;

        ret = tool_cfg_gateway_recovery(&recovery_ctx);
        CHK_PRT_RETURN(ret != 0, hccn_err("tool gateway recovery failed."), ret);

        ret = tool_cfg_arp_recovery(&recovery_ctx);
        CHK_PRT_RETURN(ret != 0, hccn_err("tool arp recovery failed."), ret);
    }

    return 0;
}

int tool_set_link_exec(struct command_context *ctx, bool skip_double_check)
{
    struct set_link_args *link_args = (struct set_link_args *)ctx->cmd_args;
    struct dsmi_info info = {0};
    unsigned int size = 0;
    int ret = 0;

    CHK_PRT_RETURN(link_args == NULL, hccn_err("link_args is NULL"), TOOL_PRIVATE_ARGS_NUM_ERR);

    LOG_PROMPT(ctx, "start to set link status:%s, logic_id:%d dev_name:%s", LINK_TYPE_TO_STRING(link_args->type),
               ctx->npu_info.logic_id, ctx->dev_name);

    if (link_args->type == SET_LINK_DOWN && !skip_double_check) {
        ret = tool_double_check("Running this command will result in the loss of the gateway and arp.\n"
                                "Are you sure you want to continue?");
        CHK_PRT_RETURN(ret != 0, hccn_info("User aborts command"), ret);
    }

    ret = hccn_check_usr_identify();
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d", ret, ctx->npu_info.logic_id),
        TOOL_PUBLIC_ROOT_UNSUPPORT);

    CHK_PRT_RETURN(!hccn_check_is_uboe_dev(ctx->dev_name),
                   hccn_err("The command is not supported on the target dev name."), TOOL_UNSUPPORT_DEV_NAME);

    if (hccn_check_is_bond_dev(ctx->dev_name)) {
        CHECK_BOND_DEV_RETURN(ctx->dev_name, ctx->slot_id);
    }

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), ctx->cmd_args, sizeof(struct set_link_args), NULL,
                   &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_SET_LINK_STATUS, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("set link status failed, ret:%d", ret), ret);

    ret = tool_set_link_up_recovery(ctx, link_args);
    CHK_PRT_RETURN(ret != 0, hccn_err("tool gateway or arp recovery failed, ret:%d", ret),
                   TOOL_GATEWAY_OR_ARP_RECOVERY_ERR);

    return 0;
}

int tool_get_netdev_interface_status(struct command_context *ctx, int *interface_status)
{
    unsigned int size = sizeof(int);
    struct dsmi_info info = {0};
    int ret = 0;

    ctx->result = (char *)interface_status;
    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, ctx->result, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_INTERFACE_STATUS, &info);
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("dsmi get net_dev interface status failed, ret:%d, logic_id:%d", ret, ctx->npu_info.logic_id), ret);

    return 0;
}

int tool_set_link_for_exec_func(struct command_context *ctx, int interface_status, enum link_ops_type link_op)
{
    struct set_link_args link_args = {.type = link_op};
    struct command_context link_ctx = {0};

    if (interface_status == INTERFACE_STATUS_DOWN) {
        hccn_info("logic_id:%d, net_dev's original interface status is down, not need to execute link op:%d",
                  ctx->npu_info.logic_id, link_op);
        return 0;
    }

    (void)memcpy_s(&link_ctx, sizeof(struct command_context), ctx, sizeof(struct command_context));
    link_ctx.cmd_args = &link_args;

    return tool_set_link_exec(&link_ctx, true);
}

int tool_exec_with_link_status(struct command_context *ctx, int (*exec_func)(struct command_context *ctx),
                               bool double_check_flag)
{
    int interface_status, cmd_ret, ret;

    ret = tool_get_netdev_interface_status(ctx, &interface_status);
    CHK_PRT_RETURN(ret != 0,
                   hccn_err("tool get netdev interface failed, ret:%d, logic_id:%d", ret, ctx->npu_info.logic_id), ret);

    if (double_check_flag && interface_status != INTERFACE_STATUS_DOWN) {
        ret = tool_double_check("Running this command will trigger bond_dev link down and then recover the link.\n"
                                "Are you sure you want to continue?");
        CHK_PRT_RETURN(ret != 0, hccn_info("User aborts command"), ret);
    }

    ret = tool_set_link_for_exec_func(ctx, interface_status, SET_LINK_DOWN);
    CHK_PRT_RETURN(ret != 0,
                   hccn_err("set net_dev link down failed before executing func, ret:%d, logic_id:%d", ret,
                            ctx->npu_info.logic_id),
                   ret);

    cmd_ret = exec_func(ctx);
    if (cmd_ret != 0) {
        hccn_err("cmd:%s execute failed, dev_name:%s , cmd_ret:%d, logic_id:%d", ctx->match_cmd->name, ctx->dev_name,
                 cmd_ret, ctx->npu_info.logic_id);
    }

    ret = tool_set_link_for_exec_func(ctx, interface_status, SET_LINK_UP);
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("set net_dev link up failed after executing func, ret:%d, logic_id:%d", ret, ctx->npu_info.logic_id),
        ret);

    return cmd_ret;
}

int tool_get_netdev_status(struct command_context *ctx)
{
    unsigned int size_out = OUTBUF_LEN_2048 - 1;
    char outbuf[OUTBUF_LEN_2048] = {0};
    struct dsmi_info info = {0};
    int ret;

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, (char *)outbuf, &size_out);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_NETDEV_STATUS, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("dsmi get netdev status failed, ret:%d name:%s", ret, ctx->dev_name), ret);

    while (size_out != 0 && (outbuf[size_out - 1] == '\n')) {
        outbuf[size_out - 1] = '\0';
        size_out = (unsigned int)strlen(outbuf);
    }

    TOOL_PRINT_INFO("%s", (char *)outbuf);

    return 0;
}

int tool_get_eth_test(struct command_context *ctx)
{
    unsigned int size_out = OUTBUF_LEN_2048 - 1;
    char outbuf[OUTBUF_LEN_2048] = {0};
    struct dsmi_info info = {0};
    int ret;

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, (char *)outbuf, &size_out);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_ETH_TEST_INFO, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("dsmi get eth test info failed, ret:%d name:%s", ret, ctx->dev_name), ret);

    size_out = (unsigned int)strlen(outbuf);
    while (size_out != 0 && (outbuf[size_out - 1] == '\n')) {
        outbuf[size_out - 1] = '\0';
        size_out = (unsigned int)strlen(outbuf);
    }

    TOOL_PRINT_INFO("[dev_name: %s] get eth_test result:", ctx->dev_name);
    TOOL_PRINT_INFO("%s", outbuf);

    return 0;
}

int tool_bond_attr_get(struct command_context *ctx)
{
    unsigned int size = MAX_TRANS_DATA_LEN - 1;
    struct dsmi_info info = {0};
    int ret = 0;

    ctx->result = (char *)calloc(MAX_TRANS_DATA_LEN, sizeof(char));
    CHK_PRT_RETURN(ctx->result == NULL, hccn_err("bond attr result buffer calloc failed"), -ENOMEM);

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, ctx->result, &size);
    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_BOND_ATTR, &info);
    if (ret != 0) {
        hccn_err("dsmi get bond attr failed, ret:%d", ret);
        goto out;
    }

    TOOL_PRINT_INFO("bond attr:");
    TOOL_PRINT_INFO("%s", ctx->result);
out:
    FREE_BUF(ctx->result);
    return ret;
}

int tool_bond_attr_set(struct command_context *ctx)
{
    struct bond_attr_cmd_args *bond_attr_args = (struct bond_attr_cmd_args *)ctx->cmd_args;
    struct dsmi_info info = {0};
    unsigned int size = 0;
    int ret = 0;

    CHK_PRT_RETURN(bond_attr_args == NULL, hccn_err("bond_attr_args is NULL"), TOOL_PRIVATE_ARGS_NUM_ERR);
    CHK_PRT_RETURN(hccn_check_usr_identify() != 0,
                   hccn_err("permission denied: only root user is allowed, logic_id:%d", ctx->npu_info.logic_id),
                   TOOL_PUBLIC_ROOT_UNSUPPORT);

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), (char *)bond_attr_args,
                   sizeof(struct bond_attr_cmd_args), NULL, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_SET_BOND_ATTR, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("dsmi set bond attr failed, ret:%d", ret), ret);
    return 0;
}

int tool_update_bond_attr_cfg(struct command_context *ctx)
{
    struct bond_attr_cmd_args *bond_attr_args = (struct bond_attr_cmd_args *)ctx->cmd_args;
    int ret;

    ret = tool_write_conf(ctx->slot_id, "bond_attr", (bond_attr_args->lacp_rate == 0) ? "0" : "1");
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("write cfg error, ret:%d slot_id:%d logic_id:%d)", ret, ctx->slot_id, ctx->npu_info.logic_id), ret);

    return 0;
}

int tool_get_lldp_eth_info(struct command_context *ctx)
{
    unsigned int size_out = MAX_CMD_PAYLOAD_LEN - 1;
    char lldp_info[MAX_CMD_PAYLOAD_LEN] = {0};
    struct dsmi_info info = {0};
    int ret = 0;

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, lldp_info, &size_out);
    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_LLDP_NEIGHBOR_INFO, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("dsmi get lldp info failed, ret:%d", ret), ret);

    TOOL_PRINT_INFO("[dev_name:%s] LLDP neighbor info:", ctx->dev_name);
    TOOL_PRINT_INFO("%s", lldp_info);
    return 0;
}

static void tool_display_uboe_mib(const struct ds_port_stat_info *stat_info)
{
    TOOL_PRINT_INFO("core_mib_rxpausepkts: %llu", stat_info->uboe.core_mib_rxpausepkts);
    TOOL_PRINT_INFO("core_mib_txpausepkts: %llu", stat_info->uboe.core_mib_txpausepkts);
    TOOL_PRINT_INFO("core_mib_rxpfcpkts: %llu", stat_info->uboe.core_mib_rxpfcpkts);
    TOOL_PRINT_INFO("core_mib_txpfcpkts: %llu", stat_info->uboe.core_mib_txpfcpkts);
    TOOL_PRINT_INFO("core_mib_rxbadpkts: %llu", stat_info->uboe.core_mib_rxbadpkts);
    TOOL_PRINT_INFO("core_mib_txbadpkts: %llu", stat_info->uboe.core_mib_txbadpkts);
    TOOL_PRINT_INFO("core_mib_rxbadoctets: %llu", stat_info->uboe.core_mib_rxbadoctets);
    TOOL_PRINT_INFO("core_mib_txbadoctets: %llu", stat_info->uboe.core_mib_txbadoctets);
}

static void tool_display_icrc_queue_info(const struct ds_port_stat_info *stat_info)
{
    TOOL_PRINT_INFO("rxdma_icrc_err_cnt_queue_id0: %llu", stat_info->rxdma_icrc_err_cnt_queue_0);
    TOOL_PRINT_INFO("rxdma_icrc_err_cnt_queue_id1: %llu", stat_info->rxdma_icrc_err_cnt_queue_1);
    TOOL_PRINT_INFO("rxdma_icrc_err_cnt_queue_id2: %llu", stat_info->rxdma_icrc_err_cnt_queue_2);
    TOOL_PRINT_INFO("rxdma_icrc_err_cnt_queue_id3: %llu", stat_info->rxdma_icrc_err_cnt_queue_3);
}

static void tool_display_stat_rx_info(const struct ds_port_stat_info *stat_info)
{
    TOOL_PRINT_INFO("ub_ipv4_pkt_cnt_rx: %llu", stat_info->ub_ipv4_pkt_cnt_rx);
    TOOL_PRINT_INFO("ub_ipv6_pkt_cnt_rx: %llu", stat_info->ub_ipv6_pkt_cnt_rx);
    TOOL_PRINT_INFO("unic_ipv4_pkt_cnt_rx: %llu", stat_info->unic_ipv4_pkt_cnt_rx);
    TOOL_PRINT_INFO("unic_ipv6_pkt_cnt_rx: %llu", stat_info->unic_ipv6_pkt_cnt_rx);
    TOOL_PRINT_INFO("ub_compact_pkt_cnt_rx: %llu", stat_info->ub_compact_pkt_cnt_rx);
    TOOL_PRINT_INFO("ub_umoc_ctph_cnt_rx: %llu", stat_info->ub_umoc_ctph_cnt_rx);
    TOOL_PRINT_INFO("ub_umoc_ntph_cnt_rx: %llu", stat_info->ub_umoc_ntph_cnt_rx);
    TOOL_PRINT_INFO("ub_mem_pkt_cnt_rx: %llu", stat_info->ub_mem_pkt_cnt_rx);
    TOOL_PRINT_INFO("unknown_pkt_cnt_rx: %llu", stat_info->unknown_pkt_cnt_rx);
    TOOL_PRINT_INFO("ubmem_bypass_nl_cnt_rx: %llu", stat_info->drop_ind_cnt_rx);
    TOOL_PRINT_INFO("err_ind_cnt_rx: %llu", stat_info->err_ind_cnt_rx);
    TOOL_PRINT_INFO("to_host_pkt_cnt_rx: %llu", stat_info->to_host_pkt_cnt_rx);
    TOOL_PRINT_INFO("to_imp_pkt_cnt_rx: %llu", stat_info->to_imp_pkt_cnt_rx);
    TOOL_PRINT_INFO("to_mar_pkt_cnt_rx: %llu", stat_info->to_mar_pkt_cnt_rx);
    TOOL_PRINT_INFO("to_link_pkt_cnt_rx: %llu", stat_info->to_link_pkt_cnt_rx);
    TOOL_PRINT_INFO("to_noc_pkt_cnt_rx: %llu", stat_info->to_noc_pkt_cnt_rx);
    TOOL_PRINT_INFO("route_err_cnt_rx: %llu", stat_info->route_err_cnt_rx);
    TOOL_PRINT_INFO("out_err_cnt_rx: %llu", stat_info->out_err_cnt_rx);
    TOOL_PRINT_INFO("length_err_cnt_rx: %llu", stat_info->length_err_cnt_rx);
    TOOL_PRINT_INFO("rx_busi_flit_num: %llu", stat_info->rx_busi_flit_num);
    TOOL_PRINT_INFO("rx_send_ack_flit: %llu", stat_info->rx_send_ack_flit);
}

static void tool_display_stat_tx_info(const struct ds_port_stat_info *stat_info)
{
    TOOL_PRINT_INFO("ub_ipv4_pkt_cnt_tx: %llu", stat_info->ub_ipv4_pkt_cnt_tx);
    TOOL_PRINT_INFO("ub_ipv6_pkt_cnt_tx: %llu", stat_info->ub_ipv6_pkt_cnt_tx);
    TOOL_PRINT_INFO("unic_ipv4_pkt_cnt_tx: %llu", stat_info->unic_ipv4_pkt_cnt_tx);
    TOOL_PRINT_INFO("unic_ipv6_pkt_cnt_tx: %llu", stat_info->unic_ipv6_pkt_cnt_tx);
    TOOL_PRINT_INFO("ub_compact_pkt_cnt_tx: %llu", stat_info->ub_compact_pkt_cnt_tx);
    TOOL_PRINT_INFO("ub_umoc_ctph_cnt_tx: %llu", stat_info->ub_umoc_ctph_cnt_tx);
    TOOL_PRINT_INFO("ub_umoc_ntph_cnt_tx: %llu", stat_info->ub_umoc_ntph_cnt_tx);
    TOOL_PRINT_INFO("ub_mem_pkt_cnt_tx: %llu", stat_info->ub_mem_pkt_cnt_tx);
    TOOL_PRINT_INFO("unknown_pkt_cnt_tx: %llu", stat_info->unknown_pkt_cnt_tx);
    TOOL_PRINT_INFO("ubmem_p2p_bypass_nl_cnt_tx: %llu", stat_info->drop_ind_cnt_tx);
    TOOL_PRINT_INFO("err_ind_cnt_tx: %llu", stat_info->err_ind_cnt_tx);
    TOOL_PRINT_INFO("lpbk_ind_cnt_tx: %llu", stat_info->lpbk_ind_cnt_tx);
    TOOL_PRINT_INFO("out_err_cnt_tx: %llu", stat_info->out_err_cnt_tx);
    TOOL_PRINT_INFO("length_err_cnt_tx: %llu", stat_info->length_err_cnt_tx);
    TOOL_PRINT_INFO("tx_busi_flit_num: %llu", stat_info->tx_busi_flit_num);
    TOOL_PRINT_INFO("tx_recv_ack_flit: %llu", stat_info->tx_recv_ack_flit);
    TOOL_PRINT_INFO("retry_req_sum: %llu", stat_info->retry_req_sum);
    TOOL_PRINT_INFO("retry_ack_sum: %llu", stat_info->retry_ack_sum);
    TOOL_PRINT_INFO("crc_error_sum: %llu", stat_info->crc_error_sum);
}

void tool_display_stat_info(const struct ds_port_stat_info *stat_info)
{
    TOOL_PRINT_INFO("packet statistics:");
    TOOL_PRINT_INFO("port_id: %u", stat_info->port_id);
    TOOL_PRINT_INFO("is_uboe_port: %u", stat_info->is_uboe_port);
    tool_display_stat_rx_info(stat_info);
    tool_display_stat_tx_info(stat_info);
    tool_display_icrc_queue_info(stat_info);

    if (stat_info->is_uboe_port == PROTOCOL_TYPR_UBOE) {
        tool_display_uboe_mib(stat_info);
    }
}

int tool_get_mtu_exec(struct command_context *ctx)
{
    unsigned int size = OUTBUF_LEN_16 - 1;
    char mtu_size[OUTBUF_LEN_16] = {0};
    struct dsmi_info info = {0};
    char *newline_pos = NULL;
    int ret = 0;

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, mtu_size, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_MTU_SIZE, &info);
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("get mtu size failed, logic_id:%d dev_name:%s ret:%d", ctx->npu_info.logic_id, ctx->dev_name, ret),
        ret);

    newline_pos = strchr(mtu_size, '\n');
    if (newline_pos != NULL) {
        *newline_pos = '\0';
    }

    TOOL_PRINT_INFO("mtu:%s", mtu_size);

    return 0;
}

int tool_set_mtu_exec(struct command_context *ctx)
{
    struct mtu_cmd_args *mtu_args = (struct mtu_cmd_args *)ctx->cmd_args;
    struct dsmi_info info = {0};
    unsigned int size = 0;
    int ret = 0;

    LOG_PROMPT(ctx, "start to set mtu:%d, logic_id:%d", mtu_args->mtu_size, ctx->npu_info.logic_id);

    ret = hccn_check_usr_identify();
    CHK_PRT_RETURN(ret != 0,
                   hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d dev_name:%s", ret,
                            ctx->npu_info.logic_id, ctx->dev_name),
                   TOOL_PUBLIC_ROOT_UNSUPPORT);

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), (char *)mtu_args, sizeof(struct mtu_cmd_args),
                   NULL, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_SET_MTU_SIZE, &info);
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("set mtu failed, logic_id:%d dev_name:%s ret:%d", ctx->npu_info.logic_id, ctx->dev_name, ret), ret);

    return 0;
}

int tool_get_gateway_exec(struct command_context *ctx)
{
    char gw_str[MAX_IP_VAL_LEN] = {0};
    struct dsmi_info info = {0};
    unsigned int gw_addr;
    unsigned int size;
    int ret = 0;

    size = sizeof(unsigned int);
    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, (char *)&gw_addr, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_DEFAULT_GATEWAY, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("dsmi get default gateway info failed, ret:%d", ret), ret);

    ret = tool_ipv4_int_to_str(gw_addr, gw_str, MAX_IP_VAL_LEN);
    CHK_PRT_RETURN(ret != 0, hccn_err("ipv4_int_to_str failed! ret[%d] gateway[0x%x]", ret, gw_addr), ret);

    TOOL_PRINT_INFO("default gateway:%s", gw_str);

    return ret;
}

int tool_del_gateway_exec(struct command_context *ctx, unsigned int gw_ip)
{
    unsigned int gw_addr = gw_ip;
    struct dsmi_info info = {0};
    unsigned int size = 0;
    int ret;

    DSMI_FILL_INFO(info, (char *)&gw_addr, sizeof(unsigned int), NULL, 0, NULL, &size);
    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_DEL_DEFAULT_GATEWAY, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("dsmi del default gateway failed, ret:%d", ret), ret);

    return ret;
}

int tool_inet_pton_ipv4_address(const char *str, unsigned int *ip)
{
    struct in_addr addr;
    int ret;

    TOOL_CHECK_PTR_VALID_RETURN_VAL(str, -EINVAL);
    TOOL_CHECK_PTR_VALID_RETURN_VAL(ip, -EINVAL);

    ret = inet_pton(AF_INET, str, &addr);
    if (ret <= 0) {
        hccn_err("\"%s\" is a invalid IPv4 address! ret:%d, errno[%d]", str, ret, errno);
        return -1;
    }

    *ip = addr.s_addr;
    return 0;
}

int tool_check_ip_net_segment(struct ip_netmask_val *ip_netmask, const char *dip)
{
    unsigned int mask = ip_netmask->netmask;
    unsigned int src_ip = ip_netmask->ip;
    unsigned int dst_ip;
    int ret;

    ret = tool_inet_pton_ipv4_address(dip, &dst_ip);
    if (ret == -1) {
        return ret;
    } else if (ret) {
        hccn_err("check and inet pton dest ip failed, ret:%d", ret);
        return ret;
    }

    hccn_info("check net segment! sip[%u] dip[%u] netmask[%u]", src_ip, dst_ip, mask);

    if ((src_ip & mask) != (dst_ip & mask)) {
        hccn_err("src_ip[0x%x] and dst_ip[0x%x] are not the same net segment!", src_ip, dst_ip);
        return DEV_EXE_DIFF_SEGMT_GTWY_ERR;
    } else {
        return 0;
    }
}

int tool_ip_get_gateway_conf(struct command_context *ctx, unsigned int *gateway)
{
    char gw[MAX_IP_VAL_LEN] = {0};
    unsigned int gw_ip = 0;
    int ret;

    ret = tool_read_conf(ctx->slot_id, "gateway", gw, sizeof(gw));
    if (ret) {
        if (ret == FILE_OPT_SYS_RD_FILE_NOT_FOUND) {
            return FILE_OPT_SYS_RD_FILE_NOT_FOUND;
        }
        hccn_err("tool_read_conf failed! slot_id:%d logic_id:%d ret:%d len:%zu", ctx->slot_id, ctx->npu_info.logic_id,
                 ret, sizeof(gw));
        return ret;
    }

    ret = tool_inet_pton_ipv4_address(gw, &gw_ip);
    if (ret) {
        TOOL_PRINT_ERR("The gateway is invalid!");
        hccn_err("tool_inet_pton_ipv4_address failed! ret:%d logic_id:%d gw:%s gw_ip:0x%x", ret, ctx->npu_info.logic_id,
                 gw, gw_ip);
        return ret;
    }

    *gateway = gw_ip;

    return 0;
}

int tool_ip_sync_hw_gateway_to_conf(struct command_context *ctx, unsigned int *gateway)
{
    char gw_str[MAX_IP_VAL_LEN] = {0};
    struct dsmi_info info = {0};
    unsigned int gw_conf = 0;
    unsigned int gw_addr;
    bool has_conf = true;
    unsigned int size;
    int ret;

    *gateway = INVALID_GW;

    ret = tool_ip_get_gateway_conf(ctx, &gw_conf);
    if (ret != 0) {
        if (ret != FILE_OPT_SYS_RD_FILE_NOT_FOUND) {
            hccn_err("tool get gw conf failed[%d] logic_id[%d]", ret, ctx->npu_info.logic_id);
            return ret;
        }
        has_conf = false;
    }

    size = sizeof(unsigned int);
    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, (char *)&gw_addr, &size);
    // first, sync conf and config. then check if need cfg new gateway
    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_DEFAULT_GATEWAY, &info);
    // hardware without default gateway
    if (ret == (int)DEV_EXE_GATEWAY_NOT_PRESET_ERR) {
        // do not delete conf here, old conf will be overwritten after SET succeed
        return 0;
    }

    ret = tool_ipv4_int_to_str(gw_addr, gw_str, MAX_IP_VAL_LEN);
    CHK_PRT_RETURN(ret != 0, hccn_err("ipv4_int_to_str failed! ret[%d] gateway[0x%x]", ret, gw_addr), ret);

    *gateway = gw_addr;

    if (has_conf && (gw_addr == gw_conf)) {
        return 0;
    }

    if (has_conf) {
        hccn_warn("hw gateway[0x%x], diff conf gw[0x%x] slot_id[%d]", gw_addr, gw_conf, ctx->slot_id);
    }

    if (!tool_check_conf_udhcpc_enable(ctx->slot_id)) {
        ret = tool_write_conf(ctx->slot_id, "gateway", gw_str);
        CHK_PRT_RETURN(
            ret != 0,
            hccn_err("write cfg error, ret:%d slot_id:%d logic_id:%d)", ret, ctx->slot_id, ctx->npu_info.logic_id),
            -EIO);
    }

    return ret;
}

STATIC int tool_get_device_ip(struct command_context *ctx, struct ip_netmask_val *ip_netmask)
{
    struct dsmi_info info = {0};
    unsigned int size;
    int ret = 0;

    size = sizeof(struct ip_netmask_val);
    ctx->result = (char *)ip_netmask;
    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, ctx->result, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_IP, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get ip info failed, ret:%d", ret), ret);

    ctx->result = NULL;
    return 0;
}

int tool_ip_set_gateway(struct command_context *ctx)
{
    struct gateway_cmd_args *gw_args = (struct gateway_cmd_args *)ctx->cmd_args;
    int logic_id = ctx->npu_info.logic_id;
    struct dsmi_info info = {0};
    unsigned int gw_ip = 0;
    unsigned int size = 0;
    bool hw_has_gw = true;
    int ret;

    LOG_PROMPT(ctx, "start to set default gateway, logic_id:%d", ctx->npu_info.logic_id);

    ret = tool_ip_sync_hw_gateway_to_conf(ctx, &gw_ip);
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("sync hw gateway to conf failed logic_id[%d] slot_id[%d] ret[%d]", logic_id, ctx->slot_id, ret), ret);

    if (gw_ip == INVALID_GW) {
        hw_has_gw = false;
    }

    if (hw_has_gw && gw_ip == gw_args->gw_addr.ip_addr) {
        hccn_info("cfg logic_id[%d] gw[0x%x] exist", logic_id, gw_args->gw_addr.ip_addr);
        return 0;
    }

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), (char *)ctx->cmd_args,
                   sizeof(struct gateway_cmd_args), NULL, &size);

    ret = dsmi_exe_get_info(logic_id, DS_SET_DEFAULT_GATEWAY, &info);
    CHK_PRT_RETURN(ret != 0,
                   hccn_err("set default gateway failed, logic_id:%d dev_name:%s ret:%d", ctx->npu_info.logic_id,
                            ctx->dev_name, ret),
                   ret);

    if (hw_has_gw) {
        ret = tool_del_gateway_exec(ctx, gw_ip);
        if (ret) {
            return ret;
        }
    }

    return ret;
}

int tool_set_gateway_exec(struct command_context *ctx)
{
    struct gateway_cmd_args *gw_args = (struct gateway_cmd_args *)ctx->cmd_args;
    char *gateway = gw_args->gw_addr.str_ip;
    struct ip_netmask_val ip_netmask = {0};
    char mask[MAX_IP_VAL_LEN] = {0};
    char ip[MAX_IP_VAL_LEN] = {0};
    int slot_id = ctx->slot_id;
    int ret = 0;

    ret = hccn_check_usr_identify();
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d", ret, ctx->npu_info.logic_id),
        TOOL_PUBLIC_ROOT_UNSUPPORT);

    ret = tool_get_device_ip(ctx, &ip_netmask);
    if (ret != 0) {
        hccn_err("tool_get_device_ip failed! ret:%d", ret);
        return TOOL_NO_IP_PRESET_ERR;
    }

    ret = tool_check_ip_net_segment(&ip_netmask, gateway);
    CHK_PRT_RETURN(ret != 0,
                   hccn_err("not the same net segment! ret:%d logic_id:%d ip:%s gateway:%s mask:%s", ret,
                            ctx->npu_info.logic_id, ip, gateway, mask),
                   ret);

    ret = tool_ip_set_gateway(ctx);
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("tool_ip_set_gateway failed! ret:%d logic_id:%d gateway:%s", ret, ctx->npu_info.logic_id, gateway),
        ret);

    if (!tool_check_conf_udhcpc_enable(slot_id)) {
        ret = tool_write_conf(slot_id, "gateway", gateway);
        CHK_PRT_RETURN(
            ret != 0,
            hccn_err("write cfg error, ret:%d slot_id:%d logic_id:%d)", ret, ctx->slot_id, ctx->npu_info.logic_id),
            ret);
    } else {
        TOOL_PRINT_INFO("User configurations cannot be persisted while udhcpc is running.");
    }

    return ret;
}

int tool_get_lb_exec(struct command_context *ctx)
{
    unsigned int size = sizeof(struct lb_state);
    struct lb_state lb_results = {0};
    struct dsmi_info info = {0};
    int ret = 0;

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, (char *)&lb_results, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_LOOPBACK_STATE, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("dsmi get lb state failed, ret:%d", ret), ret);

    TOOL_PRINT_INFO("%s: %d", RXMAC2TXMAC, lb_results.is_rxmac2txmac_en);
    TOOL_PRINT_INFO("%s: %d", TXMAC2RXMAC, lb_results.is_txmac2rxmac_en);
    TOOL_PRINT_INFO("%s: %d", TXPCS2RXPCS, lb_results.is_txpcs2rxpcs_en);

    return 0;
}

int tool_set_lb_exec(struct command_context *ctx)
{
    struct lb_cmd_args *lb_args = (struct lb_cmd_args *)ctx->cmd_args;
    enum ds_cmd_opcode cmd_opcode;
    struct dsmi_info info = {0};
    unsigned int size = 0;
    int ret = 0;

    CHK_PRT_RETURN(lb_args == NULL,
                   hccn_err("Invalid input: Option -clear or -mode <loopback_mode> is required but missing."),
                   TOOL_PRIVATE_ARGS_MISMATCH_MODE_ERR);

    cmd_opcode = (lb_args->mode == LOOPBACK_SET_ENABLE) ? DS_SET_LOOPBACK_STATE : DS_CLEAR_LOOPBACK_STATE;

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), (char *)ctx->cmd_args, sizeof(struct lb_cmd_args),
                   NULL, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, cmd_opcode, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("dsmi set lb state failed, ret:%d", ret), ret);

    return 0;
}

int tool_arp_get(struct command_context *ctx)
{
    struct dsmi_info info = {0};
    unsigned int size = 0;
    int ret = 0;

    size = MAX_TRANS_DATA_LEN - 1;
    ctx->result = (char *)calloc(MAX_TRANS_DATA_LEN, sizeof(char));
    CHK_PRT_RETURN(ctx->result == NULL, hccn_err("arp table result buffer calloc failed"), -ENOMEM);

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, ctx->result, &size);
    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_ARP_TABLE, &info);
    if (ret != 0) {
        hccn_err("dsmi get arp table config failed, ret:%d", ret);
        goto out;
    }

    TOOL_PRINT_INFO("arp table:");
    TOOL_PRINT_INFO("%s", ctx->result);
out:
    FREE_BUF(ctx->result);
    return ret;
}

int tool_prepare_arp_table_cfg(char match_list[][CONFLINE_LENGTH], struct command_context *ctx,
                               struct arp_cmd_args *arp_args)
{
    int ret = 0;

    ret = sprintf_s(match_list[ARGC_ID_0], CONFLINE_LENGTH, "arp_%d=", ctx->slot_id);
    CHK_PRT_RETURN(ret <= 0, hccn_err("update arp conf sprintf slot_id failed, ret:%d", ret), -EIO);

    ret = sprintf_s(match_list[ARGC_ID_1], CONFLINE_LENGTH, "%s ", arp_args->ip.str_ip);
    CHK_PRT_RETURN(ret <= 0, hccn_err("update arp conf sprintf ip failed, ret:%d", ret), -EIO);

    return 0;
}

int tool_fill_add_arp_conf_cmd(char cmd_buf[], unsigned int cmd_buf_len, struct command_context *ctx,
                               struct arp_cmd_args *arp_args)
{
    char *cmd_arg_buf = NULL;
    int ret = 0;

    cmd_arg_buf = (char *)calloc(CFG_INFO_PAYLOAD_LEN, sizeof(char));
    CHK_PRT_RETURN(cmd_arg_buf == NULL, hccn_err("tool add arp calloc in buf failed"), -ENOMEM);

    ret = sprintf_s(cmd_arg_buf, INFO_PAYLOAD_LEN, "-s %s %02x:%02x:%02x:%02x:%02x:%02x", arp_args->ip.str_ip,
                    MAC_ADDR_ARGS(arp_args->mac.mac_pieces));
    if (ret <= 0) {
        hccn_err("tool add arp construct cmdline failed, ret:%d", ret);
        ret = -EIO;
        goto out;
    }

    ret = sprintf_s(cmd_buf, cmd_buf_len, "arp_%d=%s\n", ctx->slot_id, cmd_arg_buf);
    if (ret <= 0) {
        hccn_err("tool add arp conf sprintf cmd_buf failed, ret:%d", ret);
        ret = -EIO;
        goto out;
    }

    ret = 0;
out:
    FREE_BUF(cmd_arg_buf);
    return ret;
}

int tool_update_arp_table_cfg(struct command_context *ctx)
{
    struct arp_cmd_args *arp_args = (struct arp_cmd_args *)ctx->cmd_args;
    char match_list[ARP_MATCH_CNT][CONFLINE_LENGTH] = {0};
    char cmd_buf[CONFLINE_LENGTH] = {0};
    int ret = 0;

    if (arp_args->mode == ARP_SET_MODE_ADD && tool_check_conf_udhcpc_enable(ctx->slot_id)) {
        TOOL_PRINT_INFO("User configurations cannot be persisted while udhcpc is running.");
        return 0;
    }
    ret = tool_prepare_arp_table_cfg(match_list, ctx, arp_args);
    CHK_PRT_RETURN(ret != 0, hccn_err("tool prepare arp table cfg failed"), ret);

    if (arp_args->mode == ARP_SET_MODE_ADD) {
        ret = tool_fill_add_arp_conf_cmd(cmd_buf, CONFLINE_LENGTH, ctx, arp_args);
        CHK_PRT_RETURN(ret != 0, hccn_err("tool fill arp add cfg failed, ret:%d", ret), ret);

        ret = tool_update_conf(cmd_buf, FILE_OPT_TYPE_MATCH_REPLACES, match_list, ARP_MATCH_CNT);
        CHK_PRT_RETURN(ret != 0, hccn_err("tool add arp cfg failed, ret:%d, cmd=\"%s\"", ret, cmd_buf), ret);
    } else {
        ret = tool_update_conf(NULL, FILE_OPT_TYPE_MATCH_DEL, match_list, ARP_MATCH_CNT);
        CHK_PRT_RETURN(ret != 0, hccn_err("tool del arp cfg failed, ret:%d", ret), ret);
    }

    return 0;
}

int is_valid_arp_set_args(struct command_context *ctx, struct arp_cmd_args *arp_args)
{
    if (arp_args->mode == ARP_SET_MODE_ADD && (ctx->sub_opt_mask & SUB_OPT_MAC_MASK) == 0) {
        TOOL_PRINT_ERR("Option -mac <mac_address> is required but missing.");
        return false;
    }
    if (arp_args->mode == ARP_SET_MODE_DEL && (ctx->sub_opt_mask & SUB_OPT_MAC_MASK) != 0) {
        TOOL_PRINT_ERR("Option -mac <mac_address> is not required but including.");
        return false;
    }
    if (arp_args->mode == ARP_SET_MODE_NONE) {
        TOOL_PRINT_ERR("Option -add or -del is required but missing.");
        return false;
    }
    if (!is_valid_ip(arp_args->ip.str_ip, AF_INET)) {
        TOOL_PRINT_ERR("IP type matching failed: expected IPv4, got IPv6, ip_address: %s.", arp_args->ip.str_ip);
        return TOOL_PARAM_IP_INVALID_ERR;
    }
    return true;
}

int tool_arp_set(struct command_context *ctx)
{
    struct arp_cmd_args *arp_args = (struct arp_cmd_args *)ctx->cmd_args;
    struct dsmi_info info = {0};
    unsigned int size = 0;
    int ret = 0;

    CHK_PRT_RETURN(arp_args == NULL, hccn_err("arp_args is NULL"), TOOL_PRIVATE_ARGS_NUM_ERR);
    ret = hccn_check_usr_identify();
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d", ret, ctx->npu_info.logic_id),
        TOOL_PUBLIC_ROOT_UNSUPPORT);
    ret = is_valid_arp_set_args(ctx, arp_args);
    CHK_PRT_RETURN(ret != true, hccn_err("arp set args check failed, ret:%d logic_id:%d", ret, ctx->npu_info.logic_id),
                   TOOL_PRIVATE_ARGS_VALUE_ERR);

    if (arp_args->mode == ARP_SET_MODE_DEL) {
        char cfg_val[CONFLINE_LENGTH] = {0};
        char cfg_ip[MAX_IP_VAL_LEN] = {0};

        ret = tool_read_conf(ctx->slot_id, "arp", cfg_val, sizeof(cfg_val));
        if (ret == FILE_OPT_SYS_RD_FILE_NOT_FOUND) {
            hccn_err("arp config is not found, cannot delete non-existent arp entry. logic_id:%d",
                     ctx->npu_info.logic_id);
            return TOOL_NO_IP_PRESET_ERR;
        }
        CHK_PRT_RETURN(ret != 0,
                       hccn_err("read arp config failed! ret:%d slot_id:%d logic_id:%d", ret, ctx->slot_id,
                                ctx->npu_info.logic_id),
                       ret);

        ret = sscanf_s(cfg_val, "-s %s", cfg_ip, sizeof(cfg_ip));
        CHK_PRT_RETURN(ret <= 0,
                       hccn_err("parse arp config value failed! ret:%d slot_id:%d logic_id:%d", ret, ctx->slot_id,
                                ctx->npu_info.logic_id),
                       -EIO);

        if (strcmp(cfg_ip, arp_args->ip.str_ip) != 0) {
            hccn_err("arp entry with ip %s is not configured, cannot delete. logic_id:%d", arp_args->ip.str_ip,
                     ctx->npu_info.logic_id);
            return TOOL_NO_IP_PRESET_ERR;
        }
    }

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), (char *)arp_args, sizeof(struct arp_cmd_args),
                   NULL, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_SET_ARP_TABLE, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("dsmi set arp table config failed, ret:%d", ret), ret);

    return 0;
}

int tool_get_mac_exec(struct command_context *ctx)
{
    unsigned int size = sizeof(struct mac_val);
    struct mac_val mac_address = {0};
    struct dsmi_info info = {0};
    int ret = 0;

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, (char *)&mac_address, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_MAC_ADDR, &info);
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("get mac addr failed, logic_id:%d dev_name:%s ret:%d", ctx->npu_info.logic_id, ctx->dev_name, ret),
        ret);

    TOOL_PRINT_INFO("mac addr: %02x:%02x:%02x:%02x:%02x:%02x", MAC_ADDR_ARGS(mac_address.mac_pieces));
    return 0;
}
int tool_set_mac_exec(struct command_context *ctx)
{
    struct mac_val *mac_args = (struct mac_val *)ctx->cmd_args;
    char mac_addr_string[MAC_STR_LEN + 1] = {0};
    struct dsmi_info info = {0};
    unsigned int size = 0;
    int ret = 0;

    LOG_PROMPT(ctx, "start to set mac address, logic_id:%d", ctx->npu_info.logic_id);

    ret = hccn_check_usr_identify();
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d", ret, ctx->npu_info.logic_id),
        TOOL_PUBLIC_ROOT_UNSUPPORT);

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), (char *)ctx->cmd_args, sizeof(struct mac_val),
                   NULL, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_SET_MAC_ADDR, &info);
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("set mac addr failed, logic_id:%d dev_name:%s ret:%d", ctx->npu_info.logic_id, ctx->dev_name, ret),
        ret);

    ret = snprintf_s(mac_addr_string, MAC_STR_LEN + 1, MAC_STR_LEN, "%02x:%02x:%02x:%02x:%02x:%02x",
                     MAC_ADDR_ARGS(mac_args->mac_pieces));
    CHK_PRT_RETURN(ret <= 0, hccn_err("snprintf_s mac_addr_string failed"), -EIO);

    ret = tool_write_conf(ctx->slot_id, "mac_addr", mac_addr_string);
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("write cfg error, ret:%d slot_id:%d logic_id:%d)", ret, ctx->slot_id, ctx->npu_info.logic_id), ret);

    return 0;
}

int tool_get_ip_exec(struct command_context *ctx)
{
    char netmask_str[MAX_IP_VAL_LEN] = {0};
    char ip_str[MAX_IP_VAL_LEN] = {0};
    struct ip_netmask_val ip_netmask;
    struct dsmi_info info = {0};
    unsigned int size;
    int ret = 0;

    size = sizeof(struct ip_netmask_val);
    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, (char *)&ip_netmask, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_IP, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get ip info failed, ret:%d", ret), ret);

    ret = tool_ipv4_int_to_str(ip_netmask.ip, ip_str, MAX_IP_VAL_LEN);
    CHK_PRT_RETURN(ret != 0, hccn_err("ipv4_int_to_str failed! ret:%d ip:0x%x", ret, ip_netmask.ip), ret);

    ret = tool_ipv4_int_to_str(ip_netmask.netmask, netmask_str, MAX_IP_VAL_LEN);
    CHK_PRT_RETURN(ret != 0, hccn_err("ipv4_int_to_str failed! ret:%d netmask:0x%x", ret, ip_netmask.netmask), ret);

    TOOL_PRINT_INFO("ipaddr:%s", ip_str);
    TOOL_PRINT_INFO("netmask:%s", netmask_str);

    return ret;
}

int tool_write_ip_conf(struct command_context *ctx, const char *address, const char *netmask)
{
    int ret;

    ret = tool_write_conf(ctx->slot_id, "address", address);
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("write address cfg error, ret:%d slot_id:%d logic_id:%d)", ret, ctx->slot_id, ctx->npu_info.logic_id),
        ret);

    ret = tool_write_conf(ctx->slot_id, "netmask", netmask);
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("write netmask cfg error, ret:%d slot_id:%d logic_id:%d)", ret, ctx->slot_id, ctx->npu_info.logic_id),
        ret);

    return 0;
}

bool is_ipaddr_conflict(struct command_context *ctx)
{
    struct ip_cmd_args *ip_args = (struct ip_cmd_args *)ctx->cmd_args;
    const char *vnic_mask_str = "255.255.255.0";
    unsigned int ip_addr = ip_args->ip.ip_addr;
    const char *vnic_addr_1 = "192.168.1.199";
    const char *vnic_addr_2 = "192.168.2.199";
    unsigned int vnic_ipaddr_1, vnic_ipaddr_2;
    unsigned int vnic_mask;

    vnic_ipaddr_1 = inet_addr(vnic_addr_1);
    vnic_ipaddr_2 = inet_addr(vnic_addr_2);
    vnic_mask = inet_addr(vnic_mask_str);
    if ((ip_addr & vnic_mask) == (vnic_ipaddr_1 & vnic_mask) || (ip_addr & vnic_mask) == (vnic_ipaddr_2 & vnic_mask)) {
        return true;
    }

    return false;
}

int tool_transfer_check_netmask(unsigned int *netmask_ip)
{
    unsigned int tmp;

    tmp = ntohl(*netmask_ip);
    if ((tmp | (tmp - 1)) != UINT_MAX) {
        hccn_err("Tool check netmask is invalid. (netmask_ip=%u)", *netmask_ip);
        return TOOL_PARAM_IP_INVALID_ERR;
    }

    return 0;
}

STATIC int tool_set_ipaddr_recovery(struct command_context *ctx, struct ip_cmd_args *ip_args)
{
    struct ip_netmask_val ip_netmask = {.netmask = ip_args->netmask.ip_addr, .ip = ip_args->ip.ip_addr};
    struct command_context recovery_ctx = {0};
    char gw[MAX_IP_VAL_LEN] = {0};
    int ret = 0;

    ret = tool_read_conf(ctx->slot_id, "gateway", gw, sizeof(gw));
    if (ret == 0) {
        ret = tool_check_ip_net_segment(&ip_netmask, gw);
        if (ret != 0) {
            hccn_err("tool_check_ip_net_segment failed, ret:%d", ret);

            ret = tool_del_conf(ctx->slot_id, "gateway");
            CHK_PRT_RETURN(ret != 0, hccn_err("del cfg error! ret:%d slot_id:%d", ret, ctx->slot_id), ret);
        }
    }

    if (!ctx->is_first_cfg) {
        (void)memcpy_s(&recovery_ctx, sizeof(struct command_context), ctx, sizeof(struct command_context));
        recovery_ctx.cmd_args = NULL;

        ret = tool_cfg_gateway_recovery(&recovery_ctx);
        CHK_PRT_RETURN(ret != 0, hccn_err("tool gateway recovery failed."), ret);

        ret = tool_cfg_arp_recovery(&recovery_ctx);
        CHK_PRT_RETURN(ret != 0, hccn_err("tool arp recovery failed."), ret);
    }

    return 0;
}

int tool_set_ip_exec(struct command_context *ctx)
{
    struct ip_cmd_args *ip_args = (struct ip_cmd_args *)ctx->cmd_args;
    unsigned int address_ip = ip_args->ip.ip_addr;
    char *mask_str = ip_args->netmask.str_ip;
    char *ip_str = ip_args->ip.str_ip;
    struct dsmi_info info = {0};
    unsigned int size = 0;
    int ret = 0;

    LOG_PROMPT(ctx, "start to set ip address and netmask, logic_id:%d", ctx->npu_info.logic_id);

    ret = hccn_check_usr_identify();
    CHK_PRT_RETURN(ret != 0,
                   hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d dev_name:%s", ret,
                            ctx->npu_info.logic_id, ctx->dev_name),
                   TOOL_PUBLIC_ROOT_UNSUPPORT);

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), (char *)ip_args, sizeof(struct ip_cmd_args), NULL,
                   &size);

    if (is_ipaddr_conflict(ctx)) {
        hccn_err("ipaddr conflict, address[%s] netmask[%s]", ip_str, mask_str);
        return DEV_EXE_CONFLICT_IP_ADDR_ERR;
    }

    CHK_PRT_RETURN(address_ip == 0 || address_ip == UINT_MAX,
                   hccn_err("Tool check ipaddr is invalid, address_ip:%u", address_ip), TOOL_PARAM_IP_INVALID_ERR);
    ret = tool_transfer_check_netmask(&ip_args->netmask.ip_addr);
    CHK_PRT_RETURN(ret != 0, hccn_err("Tool check netmask is invalid, netmask:%u", ip_args->netmask.ip_addr), ret);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_SET_IP, &info);
    CHK_PRT_RETURN(
        ret != 0, hccn_err("set ip failed, logic_id:%d dev_name:%s ret:%d", ctx->npu_info.logic_id, ctx->dev_name, ret),
        ret);

    ret = tool_set_ipaddr_recovery(ctx, ip_args);
    CHK_PRT_RETURN(ret != 0, hccn_err("tool_set_ipaddr_recovery failed, ret:%d", ret), ret);

    if (!tool_check_conf_udhcpc_enable(ctx->slot_id)) {
        ret = tool_write_ip_conf(ctx, ip_str, mask_str);
        CHK_PRT_RETURN(ret != 0,
                       hccn_err("write ip cfg error! ret:%d logic_id:%d address:%s netmask:%s", ret,
                                ctx->npu_info.logic_id, ip_str, mask_str),
                       ret);
    } else {
        TOOL_PRINT_INFO("User configurations cannot be persisted while udhcpc is running.");
    }

    return 0;
}

int tool_get_prio_tc_info(struct command_context *ctx)
{
    unsigned int size_out = PRIORITY_NUM;
    uint8_t prio_tc[PRIORITY_NUM] = {0};
    struct dsmi_info info = {0};
    int ret;

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, (char *)prio_tc, &size_out);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_PRIO_TC_INFO, &info);
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("get prio_tc info failed, logic_id:%d dev_name:%s ret:%d", ctx->npu_info.logic_id, ctx->dev_name, ret),
        ret);

    TOOL_PRINT_INFO("[dev_name:%s]", ctx->dev_name);
    TOOL_PRINT_INFO("priority   0 1 2 3 4 5 6 7");
    TOOL_PRINT_INFO("TC         %u %u %u %u %u %u %u %u", PRIORITY_ARGS(prio_tc));

    return 0;
}

int tool_get_prio_tc_exec(struct command_context *ctx)
{
    struct netdev_info ndev_info = {0};
    unsigned int i, err_count = 0;
    int ret = 0;

    ret = tool_get_bond_slaves(ctx, &ndev_info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get bond slaves failed, ret:%d", ret), TOOL_INNER_ERR);

    TOOL_PRINT_INFO("Priority mapping:");

    for (i = 0; i < DEV_INFO_DEFAULT_BOND_SLAVE_NUM; i++) {
        (void)memset_s(ctx->dev_name, MAX_DEV_NAME_LEN, 0, MAX_DEV_NAME_LEN);
        ret = strncpy_s(ctx->dev_name, MAX_DEV_NAME_LEN - 1, ndev_info.bond_info.slaves_ifname[i],
                        strlen(ndev_info.bond_info.slaves_ifname[i]));
        CHK_PRT_RETURN(ret != 0, hccn_err("copy slave_name to ctx->dev_name failed, ret:%d", ret), ret);

        ret = tool_get_prio_tc_info(ctx);
        if (ret != 0) {
            err_count++;
            hccn_err("tool_get_prio_tc_info failed, ret:%d dev_name:%s err_count:%u", ret, ctx->dev_name, err_count);
            TOOL_PRINT_ERR("[dev_name:%s] get the mapping between priority and TC failed!", ctx->dev_name);
        }
    }

    return (err_count == DEV_INFO_DEFAULT_BOND_SLAVE_NUM) ? ret : 0;
}

int tool_prio_tc_str2uint(const char prio_tc_str[], uint8_t prio_tc[PRIORITY_NUM], unsigned int prio_tc_len)
{
#define PRIO_TC_CONF_INDEX 2
#define MIN_TC_INDEX 0
#define MAX_TC_INDEX 3
    unsigned int priority_i = 0;
    int str_i;

    unsigned int max_priority = (prio_tc_len < PRIORITY_NUM) ? prio_tc_len : PRIORITY_NUM;
    for (str_i = 0; str_i < PFC_CFG_STR_LEN && priority_i < max_priority; str_i++) {
        if (str_i % PRIO_TC_CONF_INDEX == 0) {
            CHK_PRT_RETURN(prio_tc_str[str_i] == ',', hccn_err("Invalid input: Option -map contains redundant comma"),
                           TOOL_PRIVATE_ARGS_VALUE_ERR);

            CHK_PRT_RETURN((prio_tc_str[str_i] < '0') || (prio_tc_str[str_i] > '9'),
                           hccn_err("Invalid input: Option -map contains invalid char[%c]", prio_tc_str[str_i]),
                           TOOL_PRIVATE_ARGS_VALUE_ERR);

            CHK_PRT_RETURN(prio_tc_str[str_i] > '3',
                           hccn_err("Invalid input: Option -map value range [%d, %d], [%c] is invalid", MIN_TC_INDEX,
                                    MAX_TC_INDEX, prio_tc_str[str_i]),
                           TOOL_PRIVATE_ARGS_VALUE_ERR);

            prio_tc[priority_i++] = (uint8_t)(prio_tc_str[str_i] - '0');
        } else if (str_i % PRIO_TC_CONF_INDEX == 1) {
            if (prio_tc_str[str_i] == ',') {
                continue;
            }
            CHK_PRT_RETURN(
                (prio_tc_str[str_i] >= '0') && (prio_tc_str[str_i] <= '9'),
                hccn_err("Invalid input: Option -map value is out of range [%d, %d]", MIN_TC_INDEX, MAX_TC_INDEX),
                TOOL_PRIVATE_ARGS_VALUE_ERR);

            CHK_PRT_RETURN(prio_tc_str[str_i] != ',', hccn_err("Invalid input: Option -map must be separated by comma"),
                           TOOL_PRIVATE_ARGS_VALUE_ERR);
        }
    }

    return 0;
}

int tool_set_prio_tc_exec(struct command_context *ctx)
{
    char tmp_name[MAX_DEV_NAME_LEN] = {0};
    uint8_t prio_tc[PRIORITY_NUM] = {0};
    struct netdev_info ndev_info = {0};
    struct dsmi_info info = {0};
    unsigned int size_out = 0;
    unsigned int i = 0;
    int ret = 0;

    ret = hccn_check_usr_identify();
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d", ret, ctx->npu_info.logic_id),
        TOOL_PUBLIC_ROOT_UNSUPPORT);

    ret = tool_get_bond_slaves(ctx, &ndev_info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get bond slaves failed, ret:%d", ret), ret);

    ret = tool_prio_tc_str2uint((char *)ctx->cmd_args, prio_tc, (unsigned int)ARRAY_SIZE(prio_tc));
    CHK_PRT_RETURN(ret != 0, hccn_err("invalid input prio_tc cfg"), ret);

    (void)memcpy_s(tmp_name, MAX_DEV_NAME_LEN - 1, ctx->dev_name, MAX_DEV_NAME_LEN - 1);

    for (i = 0; i < DEV_INFO_DEFAULT_BOND_SLAVE_NUM; i++) {
        size_out = 0;
        (void)memset_s(ctx->dev_name, MAX_DEV_NAME_LEN, 0, MAX_DEV_NAME_LEN);
        ret = strncpy_s(ctx->dev_name, MAX_DEV_NAME_LEN, ndev_info.bond_info.slaves_ifname[i],
                        strlen(ndev_info.bond_info.slaves_ifname[i]));
        CHK_PRT_GOTO(ret != 0, hccn_err("copy slave_name to ctx->dev_name failed, ret:%d", ret), out);

        DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), (char *)prio_tc,
                       PRIORITY_NUM * sizeof(uint8_t), NULL, &size_out);

        ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_SET_PRIO_TC_INFO, &info);
        CHK_PRT_GOTO(ret != 0, TOOL_PRINT_ERR("[dev_name:%s] set the prio_tc map failed!", ctx->dev_name), out);
    }
out:
    (void)memcpy_s(ctx->dev_name, MAX_DEV_NAME_LEN - 1, tmp_name, MAX_DEV_NAME_LEN - 1);
    return ret;
}

int tool_print_udhcpc_info(struct command_context *ctx)
{
    int ret = 0;

    if (strstr(ctx->result, "lease time") != NULL && strstr(ctx->result, "setting") != NULL) {
        if (strstr(ctx->result, "adding router") != NULL) {
            LOG_PROMPT(ctx, "Acquired DHCP info, set ip/mask and router success.");
        } else {
            LOG_PROMPT(ctx, "Acquired DHCP info, set ip/mask success, no router set.");
        }
    } else {
        LOG_PROMPT(ctx, "Acquire DHCP cmd run success, no ip and router set.");
        ret = TOOL_DHCPC_CONFIG_ERR;
    }

    if (strcmp(ctx->match_cmd->name, "-udhcpc") == 0) {
        TOOL_PRINT_INFO("device:%d:%s", ctx->npu_info.logic_id, ctx->result);
    } else {
        hccn_info("device:%d:%s", ctx->npu_info.logic_id, ctx->result);
    }

    return ret;
}

int tool_set_udhcpc_get_exec(struct command_context *ctx)
{
    struct udhcpc_cmd_args *udhcpc_args = (struct udhcpc_cmd_args *)ctx->cmd_args;
    struct dsmi_info info = {0};
    unsigned int size = 0;
    int ret;

    CHK_PRT_RETURN(udhcpc_args == NULL, hccn_err("udhcpc_args is NULL"), -EINVAL);
    LOG_PROMPT(ctx, "start to acquire dhcp ip, logic_id:%d", ctx->npu_info.logic_id);

    if (udhcpc_args->timeout == 0) {
        udhcpc_args->timeout = UDHCPC_TIMEOUT_DEFAULT;
    }
    if (udhcpc_args->proc_type == UDHCP_PROC_TYPE_INIT) {
        udhcpc_args->proc_type = UDHCP_PROC_RETAIN;
    }

    if (udhcpc_args->recovery_flag) {
        DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), (char *)udhcpc_args,
                       sizeof(struct udhcpc_cmd_args), NULL, &size);
        ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_SETUP_DHCP_RECOVERY, &info);
        if (ret != 0) {
            hccn_err("set up udhcpc recovery task failed, ret:%d", ret);
        }
        return ret;
    } else {
        size = ((unsigned int)udhcpc_args->timeout + UDHCPC_TIMEOUT_DEFAULT) * UDHCPC_RUN_INFO_LEN;
        ctx->result = (char *)calloc(size, sizeof(char));
        CHK_PRT_RETURN(ctx->result == NULL, hccn_err("udhcpc result calloc failed"), -ENOMEM);

        DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), (char *)udhcpc_args,
                       sizeof(struct udhcpc_cmd_args), ctx->result, &size);
        ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_ACQUIRE_DHCP_IP, &info);
        // 已存在 udhcpc 进程
        if (ret == TOOL_DHCPC_PROCESS_EXIST_ERR) {
            LOG_PROMPT(ctx, "UDHCPC is running.");
        }
        if (ret != 0) {
            hccn_err("acquire dhcp ip failed, ret:%d", ret);
            LOG_PROMPT(ctx, "acquire dhcp run failed, logic_id:%d", ctx->npu_info.logic_id);
            FREE_BUF(ctx->result);
            return ret;
        }

        ret = tool_print_udhcpc_info(ctx);
        if (ret != 0) {
            hccn_err("tool_print_udhcpc_info failed, ret:%d", ret);
        }
        FREE_BUF(ctx->result);
        return ret;
    }
}

int tool_set_udhcpc_release_exec(struct command_context *ctx)
{
    unsigned int size = OUTBUF_LEN_5120 - 1;
    char dhcp_res[OUTBUF_LEN_5120] = {0};
    struct dsmi_info info = {0};
    int ret = 0;

    LOG_PROMPT(ctx, "start to release dhcp ip, logic_id:%d", ctx->npu_info.logic_id);

    ret = hccn_check_usr_identify();
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d", ret, ctx->npu_info.logic_id),
        TOOL_PUBLIC_ROOT_UNSUPPORT);

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, dhcp_res, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_RELEASE_DHCP_IP, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("release dhcp ip failed, ret:%d", ret), ret);

    LOG_PROMPT(ctx, "release dhcp ip success, logic_id:%d", ctx->npu_info.logic_id);
    TOOL_PRINT_INFO("device:%d:release success!", ctx->npu_info.logic_id);
    return 0;
}

int tool_add_udhcpc_conf(struct command_context *ctx)
{
#define UDHCPC_ENABLE_LEN 4
    char udhcpc_enable[UDHCPC_ENABLE_LEN] = {0};
    int ret = 0;

    ret = sprintf_s(udhcpc_enable, UDHCPC_ENABLE_LEN, "%s", "on");
    CHK_PRT_RETURN(ret <= 0, hccn_err("udhcpc enable info sprintf failed, ret:%d", ret), -EIO);

    ret = tool_write_conf(ctx->slot_id, "udhcpc_enable", udhcpc_enable);
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("write cfg error, ret:%d slot_id:%d logic_id:%d)", ret, ctx->slot_id, ctx->npu_info.logic_id), ret);

    return ret;
}

int tool_del_udhcpc_conf(struct command_context *ctx)
{
    int ret = 0;

    ret = tool_del_conf(ctx->slot_id, "udhcpc_enable");
    CHK_PRT_RETURN(ret != 0, hccn_err("del cfg error! ret:%d slot_id:%d", ret, ctx->slot_id), ret);

    return ret;
}

int tool_get_dscp_map_info(struct command_context *ctx)
{
    struct dscp_to_tc_args *dscp_tc_args = (struct dscp_to_tc_args *)ctx->cmd_args;
    unsigned int size_out = OUTBUF_LEN_1024 - 1;
    char dscp_map_info[OUTBUF_LEN_1024] = {0};
    struct dsmi_info info = {0};
    int ret;

    if (ctx->cmd_args == NULL) {
        dscp_tc_args = calloc(1, sizeof(struct dscp_to_tc_args));
        CHK_PRT_RETURN(dscp_tc_args == NULL, hccn_err("dscp_tc_args calloc failed"), -ENOMEM);

        ctx->cmd_args = dscp_tc_args;
        dscp_tc_args->get_all_flag = true;
    }

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), (char *)dscp_tc_args,
                   sizeof(struct dscp_to_tc_args), dscp_map_info, &size_out);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_DSCP_MAP_INFO, &info);
    CHK_PRT_RETURN(
        ret != 0, hccn_err("get dscp_map info failed, slot_id:%d dev_name:%s ret:%d", ctx->slot_id, ctx->dev_name, ret),
        ret);

    TOOL_PRINT_INFO("[dev_name:%s]", ctx->dev_name);
    TOOL_PRINT_INFO("%s\t%s", "dscp", "tc");
    TOOL_PRINT_INFO("%s", dscp_map_info);

    return 0;
}

int tool_get_dscp_to_tc_exec(struct command_context *ctx, struct netdev_info *ndev_info)
{
    unsigned int err_count = 0;
    unsigned int i = 0;
    int ret;

    for (i = 0; i < DEV_INFO_DEFAULT_BOND_SLAVE_NUM; i++) {
        (void)memset_s(ctx->dev_name, MAX_DEV_NAME_LEN, 0, MAX_DEV_NAME_LEN);
        ret = strncpy_s(ctx->dev_name, MAX_DEV_NAME_LEN, ndev_info->bond_info.slaves_ifname[i],
                        strlen(ndev_info->bond_info.slaves_ifname[i]));
        CHK_PRT_RETURN(ret != 0, hccn_err("copy slave_name to ctx->dev_name failed, ret:%d", ret), ret);

        ret = tool_get_dscp_map_info(ctx);
        if (ret != 0) {
            err_count++;
            hccn_err("tool_get_dscp_map_info failed, ret:%d dev_name:%s err_count:%u", ret, ctx->dev_name, err_count);
            TOOL_PRINT_ERR("[dev_name:%s] get the mapping between dscp and TC failed!", ctx->dev_name);
        }
    }

    return (err_count == DEV_INFO_DEFAULT_BOND_SLAVE_NUM) ? ret : 0;
}

int tool_get_tc_stat_exec(struct command_context *ctx)
{
    unsigned int size_out = sizeof(struct tc_packet_stat);
    struct tc_packet_stat tc_stat = {0};
    struct dsmi_info info = {0};
    unsigned int i;
    int ret;

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, (char *)&tc_stat, &size_out);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_TC_PACKET_STATISTICS, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("dsmi get tc stat info failed, ret:%d", ret), ret);

    TOOL_PRINT_INFO("tc packet statistics:");
    TOOL_PRINT_INFO("tc_id: %u", tc_stat.tc_id);
    for (i = 0; i < DEV_INFO_DEFAULT_BOND_SLAVE_NUM; i++) {
        if (tc_stat.packet_stat[i].is_valid) {
            TOOL_PRINT_INFO("[dev_name: %s]", tc_stat.packet_stat[i].dev_name);
            TOOL_PRINT_INFO("tc_tx_pkt_num: %u", tc_stat.packet_stat[i].tx_num);
            TOOL_PRINT_INFO("tc_rx_pkt_num: %u", tc_stat.packet_stat[i].rx_num);
        } else {
            TOOL_PRINT_INFO("[dev_name: %s] get tc_id %u packet stat failed!", tc_stat.packet_stat[i].dev_name,
                            tc_stat.tc_id);
        }
    }

    return 0;
}

int tool_set_tc_stat_exec(struct command_context *ctx)
{
    struct tc_stat_cmd_args *tc_args = (struct tc_stat_cmd_args *)ctx->cmd_args;
    struct dsmi_info info = {0};
    unsigned int size = 0;
    int ret = 0;

    CHK_PRT_RETURN(tc_args == NULL, hccn_err("Invalid input: Option -clear or -tc_id <tc_id> is required but missing."),
                   TOOL_PRIVATE_ARGS_MISMATCH_MODE_ERR);

    if (tc_args->mode == TC_SET_ENABLE) {
        ret = tool_double_check("Running this command will reset the tc packet statistics to zero.\n"
                                "Are you sure you want to continue?");
        CHK_PRT_RETURN(ret != 0, hccn_info("User aborts command"), ret);
    }

    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), (char *)ctx->cmd_args,
                   sizeof(struct tc_stat_cmd_args), NULL, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_SET_TC_PACKET_STATISTICS, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("dsmi set tc packet failed, ret:%d", ret), ret);

    return 0;
}
