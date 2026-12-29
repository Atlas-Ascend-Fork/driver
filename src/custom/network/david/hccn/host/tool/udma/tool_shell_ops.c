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
#include "dsmi_common_interface.h"
#include "file_opt.h"
#include "hccn_err.h"
#include "hccn_comm.h"
#include "ds_data.h"
#include "shell_cmd_data.h"
#include "ubase_cmd_data.h"
#include "dev_info_data.h"
#include "tool_param.h"
#include "tool_cmd_err.h"
#include "tool_cfg_ops.h"
#include "tool_dev_info.h"
#include "tool_bw_ops.h"
#include "tool_log.h"
#include "tool_udis.h"
#include "tool_cfg_ops.h"
#include "tool_lib.h"
#include "tool_shell_ops.h"

STATIC struct sub_option_entry context_opts_param[] = {
    {"-aeqc", ARG_TYPE_INT, parse_int, MODE_GET, 0, true, .range.int_range = {0, 0}},
    {"-ceqc", ARG_TYPE_INT, parse_int, MODE_GET, 0, true, .range.int_range = {0, 0}},
};

STATIC void get_context_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = context_opts_param;
    *count = ARRAY_SIZE_COMPUTE(context_opts_param);
}

STATIC void *alloc_context_args_init(void)
{
    return calloc(1, sizeof(struct context_cmd_args));
}

STATIC int context_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct context_cmd_args *ctx_args = (struct context_cmd_args *)args;

    if (strcmp(opt->name, "-aeqc") == 0 && ctx_args->type == DS_TYPE_NONE) {
        ctx_args->type = DS_TYPE_AEQC;
    } else if (strcmp(opt->name, "-ceqc") == 0 && ctx_args->type == DS_TYPE_NONE) {
        ctx_args->type = DS_TYPE_CEQC;
    } else {
        hccn_err("Invalid input: Option -aeqc and -ceqc conflict with each other.");
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }
    ctx_args->index = type_val->int_val;

    return 0;
}

STATIC int tool_context_exec(struct command_context *ctx)
{
    unsigned int size = OUTBUF_LEN_256 - 1;
    char ctx_res[OUTBUF_LEN_256] = {0};
    struct dsmi_info info = {0};
    int ret = 0;

    CHK_PRT_RETURN(ctx->cmd_args == NULL, hccn_err("ctx->cmd_args is NULL"), TOOL_PRIVATE_ARGS_NUM_ERR);

    ctx->result = (char *)ctx_res;
    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), (char *)ctx->cmd_args,
                   sizeof(struct context_cmd_args), ctx->result, &size);
    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_CONTEXT, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get context failed, ret:%d", ret), ret);

    TOOL_PRINT_INFO("%s", ctx->result);
    return 0;
}

STATIC void tool_context_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_context_print_help(ctx, MODE_GET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-context", "get the context info");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_UDMA_DEV);
            TOOL_PRINT_OPT("-aeqc <aeq_id>", "get the specify aeqc context info, range [0, 0]");

            TOOL_PRINT_CMD("-g", "-context", "get the context info");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_UDMA_DEV);
            TOOL_PRINT_OPT("-ceqc <ceq_id>", "get the specify ceqc context info, range [0, 0]");
            break;
        default:
            break;
    }
}

STATIC struct sub_option_entry show_res_opts_param[] = {
    {"-resource_type", ARG_TYPE_INT, parse_int, MODE_GET, MODE_GET, true,
     .range.int_range = {5, 11}}, // range decided by urma_admin, MIN:5(JFS), MAX:11(SEG)
    {"-key_id", ARG_TYPE_UINT, parse_uint, MODE_GET, MODE_GET, false, .range.int_range = {0, 0}}};

STATIC void get_show_res_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = show_res_opts_param;
    *count = ARRAY_SIZE_COMPUTE(show_res_opts_param);
}

STATIC void *alloc_show_res_args_init(void)
{
    return calloc(1, sizeof(struct show_res_cmd_args));
}

STATIC int show_res_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct show_res_cmd_args *res_args = (struct show_res_cmd_args *)args;

    if (strcmp(opt->name, "-resource_type") == 0) {
        res_args->res_type = type_val->int_val;
    } else {
        res_args->key_id = type_val->uint_val;
    }

    return 0;
}

STATIC int tool_show_res_exec(struct command_context *ctx)
{
    char show_res_out[OUTBUF_LEN_2048] = {0};
    unsigned int size = OUTBUF_LEN_2048 - 1;
    struct dsmi_info info = {0};
    int ret = 0;

    ctx->result = (char *)show_res_out;
    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), ctx->cmd_args, sizeof(struct show_res_cmd_args),
                   ctx->result, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_RES_ATTR, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get resource attr failed, ret:%d", ret), ret);

    TOOL_PRINT_INFO("%s", ctx->result);

    return 0;
}

STATIC void tool_show_res_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_show_res_help(ctx, MODE_GET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-show_res", "get attributes of queue resource");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_UDMA_DEV);
            TOOL_PRINT_OPT("-resource_type <type_id>", "resource type id");
            TOOL_PRINT_OPT("-key_id <key_id>", "resource key id");
            break;
        default:
            break;
    }
}

STATIC struct sub_option_entry set_link_opts_param[] = {
    {"-up", ARG_TYPE_NONE, parse_none, MODE_SET, 0, false, .range.int_range = {0, 0}},
    {"-down", ARG_TYPE_NONE, parse_none, MODE_SET, 0, false, .range.int_range = {0, 0}}};

STATIC void get_link_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = set_link_opts_param;
    *count = ARRAY_SIZE_COMPUTE(set_link_opts_param);
}

STATIC void *alloc_link_args_init(void)
{
    return calloc(1, sizeof(struct set_link_args));
}

STATIC int set_link_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct set_link_args *link_args = (struct set_link_args *)args;
    (void)type_val;

    if (strcmp(opt->name, "-up") == 0 && link_args->type == SET_LINK_NONE) {
        link_args->type = SET_LINK_UP;
    } else if (strcmp(opt->name, "-down") == 0 && link_args->type == SET_LINK_NONE) {
        link_args->type = SET_LINK_DOWN;
    } else {
        hccn_err("Invalid input: Option -up and -down conflict with each other.");
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }

    return 0;
}

STATIC int tool_link_exec(struct command_context *ctx)
{
    if (ctx->mode == MODE_GET) {
        CHK_PRT_RETURN(ctx->dev_mask != DEV_PORT_TYPE,
                       hccn_err("invalid param, dev_mask:0x%x != 0x%x", ctx->dev_mask, DEV_PORT_TYPE),
                       TOOL_PUBLIC_ARGS_MISMATCH_CMD_ERR);
        return tool_get_link_exec(ctx);
    } else {
        CHK_PRT_RETURN(ctx->dev_mask != DEV_DEV_ATTR,
                       hccn_err("invalid param, dev_mask:0x%x != 0x%x", ctx->dev_mask, DEV_DEV_ATTR),
                       TOOL_PUBLIC_ARGS_MISMATCH_CMD_ERR);
        return tool_set_link_exec(ctx, false);
    }
}

STATIC void tool_link_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_link_print_help(ctx, MODE_GET);
            tool_link_print_help(ctx, MODE_SET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-link", "get port link status, UP or DOWN");
            tool_print_npu_info(DEV_PORT_TYPE);
            break;
        case MODE_SET:
            TOOL_PRINT_CMD("-s", "-link", "link up or shut down net device");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_NET_DEV);
            TOOL_PRINT_OPT("-up", "link up net device");

            TOOL_PRINT_CMD("-s", "-link", "link up or shut down net device");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_NET_DEV);
            TOOL_PRINT_OPT("-down", "shut down net device");
            break;
        default:
            break;
    }
}

STATIC int tool_process_exec(struct command_context *ctx)
{
    unsigned int size = sizeof(bool);
    struct dsmi_info info = {0};
    bool dev_proc_exist = false;
    int ret = 0;

    ctx->result = (char *)&dev_proc_exist;
    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, ctx->result, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_PROCESS, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get process status failed, ret:%d", ret), ret);

    if (dev_proc_exist) {
        TOOL_PRINT_INFO("device hccp process: exist");
    } else {
        TOOL_PRINT_INFO("device hccp process: not exist");
    }

    return 0;
}

STATIC void tool_process_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_process_print_help(ctx, MODE_GET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-process", "get device process info");
            tool_print_npu_info(DEV_NPU_ATTR);
            break;
        default:
            break;
    }
}

STATIC int tool_bit_err_exec_base(struct command_context *ctx)
{
    unsigned int size = sizeof(struct bit_err_res);
    struct bit_err_res res = {0};
    struct dsmi_info info = {0};
    int ret = 0;

    ctx->result = (char *)&res;
    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, ctx->result, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_BIT_ERR, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get bit err failed, ret:%d", ret), ret);

    TOOL_PRINT_INFO("%s", "-------------------------- dl-bit_err --------------------------");
    TOOL_PRINT_INFO("port_id: 0x%x", ctx->port_id);
    TOOL_PRINT_INFO("st_fec_decoding_fail_num: 0x%llx", res.decoded_fail_block_num);
    TOOL_PRINT_INFO("st_fec_err_bit_num: 0x%llx", res.fec_err);

    return 0;
}

STATIC int tool_bit_err_exec(struct command_context *ctx)
{
    unsigned int size = sizeof(struct bit_err_result);
    struct bit_err_result res = {0};
    struct dsmi_info info = {0};
    int ret = 0;

    // 功能暂只对PC16开放，其他机型走原逻辑
    if (!tool_is_ascend950_pc16(ctx)) {
        return tool_bit_err_exec_base(ctx);
    }

    ctx->result = (char *)&res;
    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, ctx->result, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_PORT_BIT_ERR, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get bit err failed, ret:%d", ret), ret);

    TOOL_PRINT_INFO("-------------------------- dl-bit_err --------------------------");
    TOOL_PRINT_INFO("port_id: 0x%x", ctx->port_id);
    TOOL_PRINT_INFO("st_fec_decoding_fail_num: 0x%llx", res.decoded_fail_block_num);
    TOOL_PRINT_INFO("st_fec_err_bit_num: 0x%llx", res.fec_err);
    if (res.fec_pre_ber < 0) {
        TOOL_PRINT_INFO("st_fec_pre_ber: NA");
    } else {
        TOOL_PRINT_INFO("st_fec_pre_ber: %.2e", res.fec_pre_ber);
    }

    return 0;
}

STATIC void tool_bit_err_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_bit_err_print_help(ctx, MODE_GET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-bit_err", "get bit_err");
            tool_print_npu_info(DEV_PORT_TYPE);
            break;
        default:
            break;
    }
}

STATIC int tool_show_list_exec(struct command_context *ctx)
{
    char show_list_out[OUTBUF_LEN_1024] = {0};
    unsigned int size = OUTBUF_LEN_1024 - 1;
    struct dsmi_info info = {0};
    int ret = 0;

    ctx->result = (char *)show_list_out;
    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, ctx->result, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_RES_LIST, &info);
    CHK_PRT_RETURN((ret != 0), hccn_err("get resource list failed, ret:%d", ret), ret);

    TOOL_PRINT_INFO("%s", ctx->result);

    return 0;
}

STATIC void tool_show_list_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_show_list_print_help(ctx, MODE_GET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-show_list", "get lists of queue resources");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_UDMA_DEV);
            break;
        default:
            break;
    }
}

STATIC int tool_version_exec(struct command_context *ctx)
{
    char firmware_ver[OUTBUF_LEN_64] = {0};
    unsigned int size = OUTBUF_LEN_64 - 1;
    char driver_ver[OUTBUF_LEN_64] = {0};
    struct dsmi_info info = {0};
    unsigned int ver_len = 0;
    int ret;

    ctx->result = (char *)firmware_ver;
    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, ctx->result, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_FIRMWARE_VERSION, &info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get firmware version failed, ret:%d", ret), ret);

    ret = dsmi_get_version(ctx->npu_info.logic_id, driver_ver, sizeof(driver_ver), &ver_len);
    CHK_PRT_RETURN(ret != 0, hccn_err("dsmi_get_version failed, ret:%d", ret), ret);

    driver_ver[OUTBUF_LEN_64 - 1] = '\0';
    TOOL_PRINT_INFO("Network Driver Version:    %s", driver_ver);
    TOOL_PRINT_INFO("Network Firmware Version:  %s", firmware_ver);

    return ret;
}

STATIC void tool_version_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_version_print_help(ctx, MODE_GET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-version", "get driver and firmware version");
            tool_print_npu_info(DEV_NPU_ATTR);
            break;
        default:
            break;
    }
}

STATIC int tool_status_exec(struct command_context *ctx)
{
    struct netdev_info ndev_info = {0};
    unsigned int i;
    int ret;

    if (tool_is_uboe_mainboard(ctx->npu_info.mainboard_id) != true) {
        hccn_info("only server UBoE board support status cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }

    CHECK_BOND_DEV_RETURN(ctx->dev_name, ctx->slot_id);

    ret = tool_get_bond_slaves(ctx, &ndev_info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get bond slaves failed, ret:%d", ret), TOOL_INNER_ERR);

    TOOL_PRINT_INFO("%s", "Netdev status:");
    ret = tool_get_netdev_status(ctx);
    CHK_PRT_RETURN(ret != 0, hccn_err("dsmi get netdev status failed, ret:%d name:%s", ret, ctx->dev_name), ret);

    for (i = 0; i < DEV_INFO_DEFAULT_BOND_SLAVE_NUM; i++) {
        (void)memset_s(ctx->dev_name, MAX_DEV_NAME_LEN, 0, MAX_DEV_NAME_LEN);
        ret = strncpy_s(ctx->dev_name, MAX_DEV_NAME_LEN, ndev_info.bond_info.slaves_ifname[i],
                        strlen(ndev_info.bond_info.slaves_ifname[i]));
        CHK_PRT_RETURN(ret != 0, hccn_err("copy slave_name to ctx->dev_name failed, ret:%d", ret), ret);

        ret = tool_get_netdev_status(ctx);
        CHK_PRT_RETURN(ret != 0, hccn_err("tool get netdev status failed, ret:%d name:%s", ret, ctx->dev_name), ret);
    }

    return 0;
}

STATIC void tool_status_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_status_print_help(ctx, MODE_GET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-status", "get netdev status");
            tool_print_npu_info(DEV_NPU_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            break;
        default:
            break;
    }
}

STATIC int tool_port_info_exec(struct command_context *ctx)
{
    unsigned int size = OUTBUF_LEN_4096 - 1;
    struct dsmi_info info = {0};
    char *port_info = NULL;
    int ret = 0;

    port_info = (char *)calloc(OUTBUF_LEN_4096, sizeof(char));
    CHK_PRT_RETURN(port_info == NULL, hccn_err("port_info calloc failed."), -ENOMEM);

    ctx->result = (char *)port_info;
    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, ctx->result, &size);

    ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_PORT_INFO, &info);
    if (ret != 0) {
        hccn_err("dsmi_exe_get_info failed, ret:%d", ret);
        goto out;
    }

    TOOL_PRINT_INFO("%s", ctx->result);

out:
    free(port_info);
    port_info = NULL;
    return ret;
}

STATIC void tool_port_info_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_port_info_print_help(ctx, MODE_GET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-port_info", "get port info");
            tool_print_npu_info(DEV_PORT_TYPE);
            break;
        default:
            break;
    }
}

STATIC struct sub_option_entry eth_test_opts_param[] = {
    {"-offline", ARG_TYPE_NONE, parse_none, MODE_TEST, MODE_TEST, false, .range.int_range = {0, 0}},
};

STATIC void get_eth_test_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = eth_test_opts_param;
    *count = ARRAY_SIZE_COMPUTE(eth_test_opts_param);
}

STATIC void *alloc_eth_test_init(void)
{
    return calloc(1, sizeof(struct eth_test_cmd_args));
}

STATIC int eth_test_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    (void)type_val;
    struct eth_test_cmd_args *eth_test_args = (struct eth_test_cmd_args *)args;

    if (strcmp(opt->name, "-offline") == 0) {
        eth_test_args->mode = ETH_TEST_MODE_OFFLINE;
    }

    return 0;
}

STATIC int tool_eth_test_exec(struct command_context *ctx)
{
    struct netdev_info ndev_info = {0};
    unsigned int err_count = 0;
    unsigned int i = 0;
    int ret;

    if (tool_is_uboe_mainboard(ctx->npu_info.mainboard_id) != true) {
        hccn_info("only server UBoE board support eth_test cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }

    CHECK_BOND_DEV_RETURN(ctx->dev_name, ctx->slot_id);

    ret = hccn_check_usr_identify();
    CHK_PRT_RETURN(
        ret != 0,
        hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d", ret, ctx->npu_info.logic_id),
        TOOL_PUBLIC_ROOT_UNSUPPORT);

    ret = tool_double_check("Running this command may cause errors to other programs"
                            " that are using the ETH network port. Ensure that all other programs"
                            " are stopped before proceeding with this command.\n"
                            "Are you sure you want to continue?");
    CHK_PRT_RETURN(ret != 0, hccn_info("User aborts command"), ret);

    ret = tool_get_bond_slaves(ctx, &ndev_info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get bond slaves failed, ret:%d", ret), ret);

    for (i = 0; i < DEV_INFO_DEFAULT_BOND_SLAVE_NUM; i++) {
        (void)memset_s(ctx->dev_name, MAX_DEV_NAME_LEN, 0, MAX_DEV_NAME_LEN);
        ret = strncpy_s(ctx->dev_name, MAX_DEV_NAME_LEN, ndev_info.bond_info.slaves_ifname[i],
                        strlen(ndev_info.bond_info.slaves_ifname[i]));
        CHK_PRT_RETURN(ret != 0, hccn_err("copy slave_name to ctx->dev_name failed, ret:%d", ret), TOOL_INNER_ERR);

        ret = tool_get_eth_test(ctx);
        if (ret != 0) {
            err_count++;
            hccn_err("tool get eth_test result failed, ret:%d name:%s err_count:%u", ret, ctx->dev_name, err_count);
            TOOL_PRINT_ERR("[dev_name:%s] get eth_test result failed!", ctx->dev_name);
        }
    }

    return (err_count == DEV_INFO_DEFAULT_BOND_SLAVE_NUM) ? ret : 0;
}

STATIC void tool_eth_test_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_eth_test_print_help(ctx, MODE_TEST);
            break;
        case MODE_TEST:
            TOOL_PRINT_CMD("-t", "-eth_test", "get the self-check result of eth ports");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            TOOL_PRINT_OPT("-offline", "mode, now only offline is supported");
            break;
        default:
            break;
    }
}

STATIC struct sub_option_entry bond_attr_opts_param[] = {
    {"-lacp_rate", ARG_TYPE_INT, parse_int, MODE_SET, MODE_SET, true, .range.int_range = {0, 1}},
};

STATIC void get_bond_attr_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = bond_attr_opts_param;
    *count = ARRAY_SIZE_COMPUTE(bond_attr_opts_param);
}

STATIC void *alloc_bond_attr_args_init(void)
{
    return calloc(1, sizeof(struct bond_attr_cmd_args));
}

STATIC int bond_attr_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct bond_attr_cmd_args *bond_attr_args = (struct bond_attr_cmd_args *)args;

    if (strcmp(opt->name, "-lacp_rate") == 0) {
        bond_attr_args->lacp_rate = type_val->int_val;
    }

    return 0;
}

STATIC int tool_bond_attr_exec(struct command_context *ctx)
{
    int ret;
    if (tool_is_uboe_mainboard(ctx->npu_info.mainboard_id) != true) {
        hccn_info("only server UBoE board support bond_attr cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }

    CHECK_BOND_DEV_RETURN(ctx->dev_name, ctx->slot_id);

    if (ctx->mode == MODE_GET) {
        return tool_bond_attr_get(ctx);
    } else {
        ret = tool_exec_with_link_status(ctx, tool_bond_attr_set, true);
        if (ret == 0) {
            ret = tool_update_bond_attr_cfg(ctx);
            CHK_PRT_RETURN(ret != 0,
                           hccn_err("update bond attr cfg failed, ret:%d, slot_id:%d, logic_id:%d", ret, ctx->slot_id,
                                    ctx->npu_info.logic_id),
                           ret);
        }
        return ret;
    }
}

STATIC void tool_bond_attr_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_bond_attr_print_help(ctx, MODE_GET);
            tool_bond_attr_print_help(ctx, MODE_SET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-bond_attr", "get bond attr");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            break;
        case MODE_SET:
            TOOL_PRINT_CMD("-s", "-bond_attr", "set bond attr, only allow set when bond device is down");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            TOOL_PRINT_OPT("-lacp_rate <lacp_rate_mode>", "specify lacp rate mode, 0:slow, 1:fast");
            break;
        default:
            break;
    }
}

STATIC int tool_lldp_exec(struct command_context *ctx)
{
    struct netdev_info ndev_info = {0};
    unsigned int err_count = 0;
    unsigned int i;
    int ret = 0;

    if (tool_is_uboe_mainboard(ctx->npu_info.mainboard_id) != true) {
        hccn_info("only server UBoE board support lldp cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }

    CHECK_BOND_DEV_RETURN(ctx->dev_name, ctx->slot_id);

    ret = tool_get_bond_slaves(ctx, &ndev_info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get bond slaves failed, ret:%d", ret), TOOL_INNER_ERR);

    for (i = 0; i < DEV_INFO_DEFAULT_BOND_SLAVE_NUM; i++) {
        (void)memset_s(ctx->dev_name, MAX_DEV_NAME_LEN, 0, MAX_DEV_NAME_LEN);
        ret = strncpy_s(ctx->dev_name, MAX_DEV_NAME_LEN, ndev_info.bond_info.slaves_ifname[i],
                        strlen(ndev_info.bond_info.slaves_ifname[i]));
        CHK_PRT_RETURN(ret != 0, hccn_err("copy slave_name to ctx->dev_name failed, ret:%d", ret), ret);

        ret = tool_get_lldp_eth_info(ctx);
        if (ret != 0) {
            err_count++;
            hccn_err("tool get lldp info failed, ret:%d dev_name:%s err_count:%u", ret, ctx->dev_name, err_count);
            TOOL_PRINT_ERR("[dev_name:%s] failed to get the lldp result!", ctx->dev_name);
        }
    }

    return (err_count == DEV_INFO_DEFAULT_BOND_SLAVE_NUM) ? ret : 0;
}

STATIC void tool_lldp_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_lldp_print_help(ctx, MODE_GET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-lldp", "get lldp cfg");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            break;
        default:
            break;
    }
}

STATIC struct sub_option_entry stat_opts_param[] = {
    {"-clear", ARG_TYPE_NONE, parse_none, MODE_SET, MODE_SET, false, .range.int_range = {0, 0}},
};

STATIC void get_stat_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = stat_opts_param;
    *count = ARRAY_SIZE_COMPUTE(stat_opts_param);
}

STATIC void *alloc_stat_args_init(void)
{
    return calloc(1, sizeof(struct stat_cmd_args));
}

STATIC int stat_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct stat_cmd_args *stat_args = (struct stat_cmd_args *)args;
    (void)type_val;

    if (strcmp(opt->name, "-clear") == 0) {
        stat_args->mode = STAT_SET_MODE_CLEAR;
    }

    return 0;
}

STATIC int tool_stat_exec(struct command_context *ctx)
{
    unsigned int size = sizeof(struct ds_port_stat_info);
    struct ds_port_stat_info stat_info = {0};
    struct dsmi_info info = {0};
    int ret = 0;

    ctx->result = (char *)&stat_info;
    DSMI_FILL_INFO(info, (char *)ctx, sizeof(struct command_context), NULL, 0, ctx->result, &size);

    if (ctx->mode == MODE_GET) {
        ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_GET_PACKET_STATISTICS, &info);
        CHK_PRT_RETURN(ret == -EBUSY, hccn_err("dsmi get stat busy."), DEV_NPU_BUSY_ERR);
        CHK_PRT_RETURN(ret != 0, hccn_err("dsmi get stat failed, ret:%d", ret), ret);

        tool_display_stat_info(&stat_info);
    } else {
        ret = hccn_check_usr_identify();
        CHK_PRT_RETURN(
            ret != 0,
            hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d", ret, ctx->npu_info.logic_id),
            TOOL_PUBLIC_ROOT_UNSUPPORT);

        ret = dsmi_exe_get_info(ctx->npu_info.logic_id, DS_CLEAR_PACKET_STATISTICS, &info);
        CHK_PRT_RETURN(ret != 0, hccn_err("dsmi clear stat failed, ret:%d", ret), ret);
    }

    return 0;
}

STATIC void tool_stat_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_stat_print_help(ctx, MODE_GET);
            tool_stat_print_help(ctx, MODE_SET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-stat", "get packet statistics");
            tool_print_npu_info(DEV_PORT_TYPE);
            break;
        case MODE_SET:
            TOOL_PRINT_CMD("-s", "-stat", "set packet statistics");
            tool_print_npu_info(DEV_PORT_TYPE);
            TOOL_PRINT_OPT("-clear", "clear packet statistics");
            break;
        default:
            break;
    }
}

static struct sub_option_entry mtu_opts_param[] = {
    {"-size", ARG_TYPE_INT, parse_int, MODE_SET, MODE_SET, true, .range.int_range = {68, 4454}},
};

STATIC void get_mtu_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = mtu_opts_param;
    *count = ARRAY_SIZE_COMPUTE(mtu_opts_param);
}

STATIC void *alloc_mtu_args_init(void)
{
    return calloc(1, sizeof(struct mtu_cmd_args));
}

STATIC int set_mtu_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct mtu_cmd_args *mtu_args = (struct mtu_cmd_args *)args;

    if (strcmp(opt->name, "-size") == 0) {
        mtu_args->mtu_size = type_val->int_val;
    }

    return 0;
}

STATIC struct sub_option_entry gateway_opts_param[] = {
    {"-address", ARG_TYPE_IP, parse_ip, MODE_SET, MODE_SET, false, .range.int_range = {0, 0}},
};

STATIC void get_gateway_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = gateway_opts_param;
    *count = ARRAY_SIZE_COMPUTE(gateway_opts_param);
}

STATIC void *alloc_gateway_args_init(void)
{
    // Use IPv4 address by default
    struct gateway_cmd_args *gw_args = (struct gateway_cmd_args *)calloc(1, sizeof(struct gateway_cmd_args));
    return (void *)gw_args;
}

STATIC int gateway_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct gateway_cmd_args *gw_args = (struct gateway_cmd_args *)args;
    int ret = 0;

    if (strcmp(opt->name, "-address") == 0) {
        ret = memcpy_s(&gw_args->gw_addr, sizeof(gw_args->gw_addr), &type_val->ip, sizeof(type_val->ip));
    } else {
        return -EINVAL;
    }

    return ret;
}

STATIC int tool_mtu_exec(struct command_context *ctx)
{
    struct mtu_cmd_args *mtu_args = (struct mtu_cmd_args *)ctx->cmd_args;
    char mtu_val[MTU_VAL_STRING_LEN] = {0};
    int ret = 0;

    if (tool_is_uboe_mainboard(ctx->npu_info.mainboard_id) != true) {
        hccn_info("only server UBoE board support mtu cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }

    CHECK_BOND_DEV_RETURN(ctx->dev_name, ctx->slot_id);

    if (ctx->mode == MODE_GET) {
        return tool_get_mtu_exec(ctx);
    } else {
        ret = tool_exec_with_link_status(ctx, tool_set_mtu_exec, true);
        CHK_PRT_RETURN(ret != 0, hccn_err("tool_exec_with_link_status failed, ret:%d", ret), ret);

        ret = snprintf_s(mtu_val, MTU_VAL_STRING_LEN, MTU_VAL_STRING_LEN - 1, "%d", mtu_args->mtu_size);
        CHK_PRT_RETURN(ret <= 0, hccn_err("snprintf_s mtu val failed, ret:%d", ret), -EIO);

        ret = tool_write_conf(ctx->slot_id, "mtu", mtu_val);
        CHK_PRT_RETURN(
            ret != 0,
            hccn_err("write cfg error, ret:%d slot_id:%d logic_id:%d)", ret, ctx->slot_id, ctx->npu_info.logic_id),
            ret);

        return 0;
    }
}

STATIC void tool_mtu_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_mtu_print_help(ctx, MODE_GET);
            tool_mtu_print_help(ctx, MODE_SET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-mtu", "get netdev mtu size");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            break;
        case MODE_SET:
            TOOL_PRINT_CMD("-s", "-mtu", "set netdev mtu size");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            TOOL_PRINT_OPT("-size <mtu_size>", "mtu size, range [68, 4454] Bytes");
            break;
        default:
            break;
    }
}

STATIC void tool_gateway_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_gateway_print_help(ctx, MODE_GET);
            tool_gateway_print_help(ctx, MODE_SET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-gateway", "get gateway address");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            break;
        case MODE_SET:
            TOOL_PRINT_CMD("-s", "-gateway", "set gateway address");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            TOOL_PRINT_OPT("-address <gateway>", "set gateway, such as x.x.x.x");
            break;
        default:
            break;
    }
}

STATIC int tool_gateway_exec(struct command_context *ctx)
{
    if (tool_is_uboe_mainboard(ctx->npu_info.mainboard_id) != true) {
        hccn_info("only server UBoE board support gateway cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }

    CHECK_BOND_DEV_RETURN(ctx->dev_name, ctx->slot_id);

    if (ctx->mode == MODE_GET) {
        return tool_get_gateway_exec(ctx);
    } else {
        return tool_set_gateway_exec(ctx);
    }
}

STATIC struct sub_option_entry lb_opts_param[] = {
    {"-mode", ARG_TYPE_STR, parse_str, MODE_SET, 0, false, .range.int_range = {0, 0}},
    {"-clear", ARG_TYPE_NONE, parse_none, MODE_SET, 0, false, .range.int_range = {0, 0}},
};

STATIC void get_lb_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = lb_opts_param;
    *count = ARRAY_SIZE_COMPUTE(lb_opts_param);
}

STATIC void *alloc_lb_args_init(void)
{
    return calloc(1, sizeof(struct lb_cmd_args));
}

STATIC int lb_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct lb_cmd_args *lb_args = (struct lb_cmd_args *)args;
    int ret = 0;

    if (strcmp(opt->name, "-clear") == 0 && lb_args->mode == LOOPBACK_SET_NONE) {
        lb_args->mode = LOOPBACK_SET_CLEAR;
    } else if (strcmp(opt->name, "-mode") == 0 && lb_args->mode == LOOPBACK_SET_NONE) {
        lb_args->mode = LOOPBACK_SET_ENABLE;
        ret = strncpy_s(lb_args->lb_mode_name, MAX_LOOPBACK_MODE_NAME - 1, type_val->str_val,
                        strlen(type_val->str_val));
        CHK_PRT_RETURN(ret != 0,
                       hccn_err("strncpy_s lb_mode_name failed! ret:%d, str_len:%zu", ret, strlen(type_val->str_val)),
                       ret);

        CHK_PRT_RETURN(
            strcmp(lb_args->lb_mode_name, RXMAC2TXMAC) != 0 && strcmp(lb_args->lb_mode_name, TXMAC2RXMAC) != 0 &&
                strcmp(lb_args->lb_mode_name, TXPCS2RXPCS) != 0,
            hccn_err("Invalid input: Option -mode <loopback_mode> supports one of the following loopback modes: "
                     "%s, %s, %s.",
                     RXMAC2TXMAC, TXMAC2RXMAC, TXPCS2RXPCS),
            TOOL_PRIVATE_ARGS_VALUE_ERR);
    } else {
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }

    return 0;
}

STATIC int tool_lb_exec(struct command_context *ctx)
{
    int ret;

    if (!tool_is_uboe_mainboard(ctx->npu_info.mainboard_id)) {
        hccn_info("only UBoE board support loopback cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }

    if (ctx->mode == MODE_GET) {
        ret = tool_get_lb_exec(ctx);
        CHK_PRT_RETURN(ret != 0, hccn_err("tool_get_lb_exec failed, ret:%d", ret), ret);
    } else {
        ret = hccn_check_usr_identify();
        CHK_PRT_RETURN(
            ret != 0,
            hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d", ret, ctx->npu_info.logic_id),
            TOOL_PUBLIC_ROOT_UNSUPPORT);

        ret = tool_set_lb_exec(ctx);
        CHK_PRT_RETURN(ret != 0, hccn_err("tool_set_lb_exec failed, ret:%d", ret), ret);
    }

    return 0;
}

STATIC void tool_lb_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_lb_print_help(ctx, MODE_GET);
            tool_lb_print_help(ctx, MODE_SET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-loopback", "get loopback enable state");
            tool_print_npu_info(DEV_PORT_TYPE);
            break;
        case MODE_SET:
            TOOL_PRINT_CMD("-s", "-loopback", "set loopback state");
            tool_print_npu_info(DEV_PORT_TYPE);
            TOOL_PRINT_OPT("-mode <loopback_mode>", "enable loopback mode: rxmac2txmac, txmac2rxmac, txpcs2rxpcs");

            TOOL_PRINT_CMD("-s", "-loopback", "set loopback state");
            tool_print_npu_info(DEV_PORT_TYPE);
            TOOL_PRINT_OPT("-clear", "clear loopback state");
            break;
        default:
            break;
    }
}

STATIC struct sub_option_entry arp_opts_param[] = {
    {"-add", ARG_TYPE_NONE, parse_none, MODE_SET, 0, false, .range.int_range = {0, 0}},
    {"-del", ARG_TYPE_NONE, parse_none, MODE_SET, 0, false, .range.int_range = {0, 0}},
    {"-ip", ARG_TYPE_IP, parse_ip, MODE_SET, MODE_SET, false, .range.int_range = {0, 0}},
    {"-mac", ARG_TYPE_MAC, parse_mac, MODE_SET, 0, false, .range.int_range = {0, 0}},
};

STATIC void get_arp_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = arp_opts_param;
    *count = ARRAY_SIZE_COMPUTE(arp_opts_param);
}

STATIC void *alloc_arp_args_init(void)
{
    return calloc(1, sizeof(struct arp_cmd_args));
}

STATIC int arp_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct arp_cmd_args *arp_args = (struct arp_cmd_args *)args;

    if (strcmp(opt->name, "-add") == 0) {
        if (arp_args->mode != ARP_SET_MODE_NONE) {
            goto arp_set_cmd_conflict;
        }
        arp_args->mode = ARP_SET_MODE_ADD;
        return 0;
    }

    if (strcmp(opt->name, "-del") == 0) {
        if (arp_args->mode != ARP_SET_MODE_NONE) {
            goto arp_set_cmd_conflict;
        }
        arp_args->mode = ARP_SET_MODE_DEL;
        return 0;
    }

    if (strcmp(opt->name, "-ip") == 0) {
        (void)memcpy_s(&arp_args->ip, sizeof(arp_args->ip), &type_val->ip, sizeof(type_val->ip));
        return 0;
    }

    if (strcmp(opt->name, "-mac") == 0) {
        (void)memcpy_s(&arp_args->mac, sizeof(arp_args->mac), &type_val->mac, sizeof(type_val->mac));
        return 0;
    }
    return 0;

arp_set_cmd_conflict:
    hccn_err("Invalid input: Option -add and -del conflict with each other.");
    return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
}

STATIC int tool_arp_exec(struct command_context *ctx)
{
    int ret;
    if (tool_is_uboe_mainboard(ctx->npu_info.mainboard_id) != true) {
        hccn_info("only server UBoE board support arp cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }

    CHECK_BOND_DEV_RETURN(ctx->dev_name, ctx->slot_id);

    if (ctx->mode == MODE_GET) {
        return tool_arp_get(ctx);
    }

    ret = tool_arp_set(ctx);
    if (ret == 0) {
        ret = tool_update_arp_table_cfg(ctx);
        CHK_PRT_RETURN(ret != 0,
                       hccn_err("update arp table cfg failed, ret:%d, slot_id:%d, logic_id:%d", ret, ctx->slot_id,
                                ctx->npu_info.logic_id),
                       ret);
    }
    return ret;
}

STATIC void tool_arp_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_arp_print_help(ctx, MODE_GET);
            tool_arp_print_help(ctx, MODE_SET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-arp", "get arp table");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            break;
        case MODE_SET:
            TOOL_PRINT_CMD("-s", "-arp", "set arp table");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            TOOL_PRINT_OPT("-add", "add arp table");
            TOOL_PRINT_OPT("-ip <ip_address>", "specify ip address for arp table, such as x.x.x.x");
            TOOL_PRINT_OPT("-mac <mac_address>", "specify mac address for arp table, such as xx:xx:xx:xx:xx:xx");

            TOOL_PRINT_CMD("-s", "-arp", "set arp table");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            TOOL_PRINT_OPT("-del", "delete arp table");
            TOOL_PRINT_OPT("-ip <ip_address>", "specify ip address for arp table, such as x.x.x.x");
            break;
        default:
            break;
    }
}

static struct sub_option_entry mac_opts_param[] = {
    {"-mac", ARG_TYPE_MAC, parse_mac, MODE_SET, MODE_SET, false, .range.int_range = {0, 0}},
};

STATIC void get_mac_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = mac_opts_param;
    *count = ARRAY_SIZE_COMPUTE(mac_opts_param);
}

STATIC void *alloc_mac_args_init(void)
{
    return calloc(1, sizeof(struct mac_val));
}

STATIC int set_mac_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct mac_val *mac_args = (struct mac_val *)args;

    if (strcmp(opt->name, "-mac") == 0) {
        (void)memcpy_s(mac_args, sizeof(struct mac_val), &type_val->mac, sizeof(type_val->mac));
    }

    return 0;
}

STATIC int tool_mac_exec(struct command_context *ctx)
{
    if (tool_is_uboe_mainboard(ctx->npu_info.mainboard_id) != true) {
        hccn_info("only server UBoE board support mac cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }

    CHECK_BOND_DEV_RETURN(ctx->dev_name, ctx->slot_id);

    if (ctx->mode == MODE_GET) {
        return (tool_get_mac_exec(ctx));
    } else {
        return (tool_set_mac_exec(ctx));
    }
}

STATIC void tool_mac_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_mac_print_help(ctx, MODE_GET);
            tool_mac_print_help(ctx, MODE_SET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-mac", "get bond netdev mac address");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            break;
        case MODE_SET:
            TOOL_PRINT_CMD("-s", "-mac", "set mac address for bond netdev");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            TOOL_PRINT_OPT("-mac <mac_address>", "mac address, such as xx:xx:xx:xx:xx:xx");
            break;
        default:
            break;
    }
}

STATIC struct sub_option_entry ip_opts_param[] = {
    {"-address", ARG_TYPE_IP, parse_ip, MODE_SET, MODE_SET, false, .range.int_range = {0, 0}},
    {"-netmask", ARG_TYPE_IP, parse_ip, MODE_SET, MODE_SET, false, .range.int_range = {0, 0}},
};

STATIC void get_ip_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = ip_opts_param;
    *count = ARRAY_SIZE_COMPUTE(ip_opts_param);
}

STATIC void *alloc_ip_args_init(void)
{
    // Use IPv4 address by default
    struct ip_cmd_args *ip_args = (struct ip_cmd_args *)calloc(1, sizeof(struct ip_cmd_args));
    return (void *)ip_args;
}

STATIC int ip_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct ip_cmd_args *ip_args = (struct ip_cmd_args *)args;
    int ret = 0;

    if (strcmp(opt->name, "-address") == 0) {
        ret = memcpy_s(&ip_args->ip, sizeof(ip_args->ip), &type_val->ip, sizeof(type_val->ip));
    } else if (strcmp(opt->name, "-netmask") == 0) {
        ret = memcpy_s(&ip_args->netmask, sizeof(ip_args->netmask), &type_val->ip, sizeof(type_val->ip));
    } else {
        return -EINVAL;
    }

    return ret;
}

STATIC int tool_ip_exec(struct command_context *ctx)
{
    if (tool_is_uboe_mainboard(ctx->npu_info.mainboard_id) != true) {
        hccn_info("only server UBoE board support ip cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }

    CHECK_BOND_DEV_RETURN(ctx->dev_name, ctx->slot_id);

    if (ctx->mode == MODE_GET) {
        return tool_get_ip_exec(ctx);
    } else {
        return tool_set_ip_exec(ctx);
    }
}

STATIC void tool_ip_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_ip_print_help(ctx, MODE_GET);
            tool_ip_print_help(ctx, MODE_SET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-ip", "get ip address and netmask");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            break;
        case MODE_SET:
            TOOL_PRINT_CMD("-s", "-ip", "set ip cfg");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            TOOL_PRINT_OPT("-address <ip>", "set IPv4 address, such as x.x.x.x");
            TOOL_PRINT_OPT("-netmask <netmask>", "set IPv4 netmask, such as x.x.x.x");
            break;
        default:
            break;
    }
}

STATIC struct sub_option_entry prio_tc_opts_param[] = {
    {"-map", ARG_TYPE_STR, parse_str, MODE_SET, MODE_SET, false, .range.int_range = {0, 0}},
};

STATIC void get_prio_tc_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = prio_tc_opts_param;
    *count = ARRAY_SIZE_COMPUTE(prio_tc_opts_param);
}

STATIC void *alloc_prio_tc_args_init(void)
{
    return calloc(1, sizeof(struct prio_tc_cmd_args));
}

STATIC int prio_tc_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct prio_tc_cmd_args *prio_tc_args = (struct prio_tc_cmd_args *)args;
    int ret = 0;

    if (strcmp(opt->name, "-map") == 0) {
        CHK_PRT_RETURN(strlen(type_val->str_val) != PFC_CFG_STR_LEN,
                       hccn_err("input prio_tc map length %zu, expect %d", strlen(type_val->str_val), PFC_CFG_STR_LEN),
                       TOOL_PRIVATE_ARGS_NUM_ERR);

        ret = strncpy_s(prio_tc_args->map, PFC_CFG_STR_LEN + 1, type_val->str_val, strlen(type_val->str_val));
        CHK_PRT_RETURN(ret != 0,
                       hccn_err("strncpy_s prio_tc map failed! ret:%d, str_len:%zu", ret, strlen(type_val->str_val)),
                       TOOL_PRIVATE_ARGS_PARSE_ERR);
    }
    return 0;
}

STATIC int tool_prio_tc_exec(struct command_context *ctx)
{
    struct prio_tc_cmd_args *prio_tc_args = (struct prio_tc_cmd_args *)ctx->cmd_args;
    int ret = 0;

    if (tool_is_uboe_mainboard(ctx->npu_info.mainboard_id) != true) {
        hccn_info("only server UBoE board support prio_tc cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }

    CHECK_BOND_DEV_RETURN(ctx->dev_name, ctx->slot_id);

    if (ctx->mode == MODE_GET) {
        return tool_get_prio_tc_exec(ctx);
    } else {
        ret = tool_exec_with_link_status(ctx, tool_set_prio_tc_exec, true);
        CHK_PRT_RETURN(ret != 0, hccn_err("tool_exec_with_link_status for setting prio_tc failed!"), ret);

        ret = tool_write_conf(ctx->slot_id, "prio_tc", prio_tc_args->map);
        CHK_PRT_RETURN(
            ret != 0,
            hccn_err("write cfg error, ret:%d slot_id:%d logic_id:%d)", ret, ctx->slot_id, ctx->npu_info.logic_id),
            ret);
    }

    return 0;
}

STATIC void tool_prio_tc_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_prio_tc_print_help(ctx, MODE_GET);
            tool_prio_tc_print_help(ctx, MODE_SET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-prio_tc", "get the mapping between priority and TC");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            break;
        case MODE_SET:
            TOOL_PRINT_CMD("-s", "-prio_tc", "set the mapping between each priority and TC, TC range [0, 3]");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            TOOL_PRINT_OPT("-map <tc_arr>", "each number corresponds to one TC, such as 0,0,0,0,0,0,0,0");
            break;
        default:
            break;
    }
}

STATIC struct sub_option_entry udhcpc_opts_param[] = {
    {"-timeout", ARG_TYPE_INT, parse_int, MODE_SET, 0, true, .range.int_range = {1, MAX_UDHCPC_TIMEOUT}},
    {"-quit", ARG_TYPE_NONE, parse_none, MODE_SET, 0, false, .range.int_range = {0, 0}},
    {"-release", ARG_TYPE_NONE, parse_none, MODE_SET, 0, false, .range.int_range = {0, 0}},
};

STATIC void get_udhcpc_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = udhcpc_opts_param;
    *count = ARRAY_SIZE_COMPUTE(udhcpc_opts_param);
}

STATIC void *alloc_udhcpc_args_init(void)
{
    return calloc(1, sizeof(struct udhcpc_cmd_args));
}

STATIC int udhcpc_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    bool is_get_ip_opt = (strcmp(opt->name, "-timeout") == 0 || strcmp(opt->name, "-quit") == 0);
    struct udhcpc_cmd_args *udhcpc = (struct udhcpc_cmd_args *)args;
    bool is_release = (strcmp(opt->name, "-release") == 0);
    enum udhcp_set_mode mode = udhcpc->mode;

    /* -release conflicts with -timeout/-quit */
    if (is_release && mode == UDHCPC_SET_GET_IP) {
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }
    if (is_get_ip_opt && mode == UDHCPC_SET_RELEASE_IP) {
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }

    if (is_release) {
        mode = UDHCPC_SET_RELEASE_IP;
    } else if (is_get_ip_opt) {
        mode = UDHCPC_SET_GET_IP;
        if (strcmp(opt->name, "-timeout") == 0) {
            udhcpc->timeout = type_val->int_val;
        } else {
            udhcpc->proc_type = UDHCP_PROC_QUIT;
        }
    }

    udhcpc->mode = mode;
    return 0;
}

STATIC int tool_udhcpc_exec(struct command_context *ctx)
{
    if (tool_is_uboe_mainboard(ctx->npu_info.mainboard_id) != true) {
        hccn_info("only server UBoE board support udhcpc cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }

    CHECK_BOND_DEV_RETURN(ctx->dev_name, ctx->slot_id);
    struct udhcpc_cmd_args *udhcpc_args = (struct udhcpc_cmd_args *)ctx->cmd_args;
    int ret = 0;

    if (udhcpc_args == NULL) {
        udhcpc_args = calloc(1, sizeof(struct udhcpc_cmd_args));
        CHK_PRT_RETURN(udhcpc_args == NULL, hccn_err("udhcpc_cmd_args calloc failed"), -ENOMEM);
        ctx->cmd_args = (char *)udhcpc_args;
    }

    if (udhcpc_args->mode == UDHCPC_SET_GET_IP || udhcpc_args->mode == UDHCPC_SET_NONE) {
        ret = tool_set_udhcpc_get_exec(ctx);
        CHK_PRT_GOTO(ret != 0, hccn_err("tool_set_udhcpc_get_exec failed, ret:%d", ret), out);

        ret = tool_add_udhcpc_conf(ctx);
        CHK_PRT_GOTO(ret != 0, hccn_err("tool_add_udhcpc_conf failed, ret:%d", ret), out);
    } else { // udhcpc_args->mode == UDHCPC_SET_RELEASE_IP
        ret = tool_set_udhcpc_release_exec(ctx);
        CHK_PRT_GOTO(ret != 0, hccn_err("tool_set_udhcpc_release_exec failed, ret:%d", ret), out);

        ret = tool_del_udhcpc_conf(ctx);
        CHK_PRT_GOTO(ret != 0, hccn_err("tool_del_udhcpc_conf failed, ret:%d", ret), out);
    }

out:
    FREE_BUF(udhcpc_args);
    ctx->cmd_args = NULL;
    return ret;
}

STATIC void tool_udhcpc_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_udhcpc_print_help(ctx, MODE_SET);
            break;
        case MODE_SET:
            TOOL_PRINT_CMD("-s", "-udhcpc", "acquire dhcp ip");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            TOOL_PRINT_OPT("[-timeout <timeout>]", "default is 3 seconds, range [1, 25] seconds");
            TOOL_PRINT_OPT("[-quit]", "exit after obtaining lease, default not exit");
            TOOL_PRINT_CMD("-s", "-udhcpc", "release dhcp ip");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            TOOL_PRINT_OPT("-release", "release dhcp ip");
            break;
        default:
            break;
    }
}

STATIC struct sub_option_entry dscp_tc_opts_param[] = {
    {"-dscp", ARG_TYPE_INT, parse_int, MODE_GET, 0, true, .range.int_range = {0, 63}},
};

STATIC void get_dscp_to_tc_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = dscp_tc_opts_param;
    *count = ARRAY_SIZE_COMPUTE(dscp_tc_opts_param);
}

STATIC void *alloc_dscp_to_tc_args_init(void)
{
    return calloc(1, sizeof(struct dscp_to_tc_args));
}

STATIC int dscp_to_tc_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct dscp_to_tc_args *dscp_tc_args = (struct dscp_to_tc_args *)args;

    if (strcmp(opt->name, "-dscp") == 0) {
        dscp_tc_args->dscp_val = type_val->int_val;
    }

    return 0;
}

STATIC int tool_dscp_to_tc_exec(struct command_context *ctx)
{
    struct netdev_info ndev_info = {0};
    int ret = 0;

    if (tool_is_uboe_mainboard(ctx->npu_info.mainboard_id) != true) {
        hccn_info("only server UBoE board support dscp_to_tc cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }

    CHECK_BOND_DEV_RETURN(ctx->dev_name, ctx->slot_id);

    ret = tool_get_bond_slaves(ctx, &ndev_info);
    CHK_PRT_RETURN(ret != 0, hccn_err("get bond slaves failed, ret:%d", ret), TOOL_INNER_ERR);

    return tool_get_dscp_to_tc_exec(ctx, &ndev_info);
}

STATIC void tool_dscp_to_tc_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_dscp_to_tc_print_help(ctx, MODE_GET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-dscp_to_tc", "get dscp to tc map info");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            TOOL_PRINT_OPT("[-dscp <dscp_val>]", "get the specify dscp of tc map info, range [0, 63]");
            break;
        default:
            break;
    }
}

STATIC struct sub_option_entry tc_stat_opts_param[] = {
    {"-tc_id", ARG_TYPE_INT, parse_int, MODE_SET, 0, true, .range.int_range = {0, 7}},
    {"-clear", ARG_TYPE_NONE, parse_none, MODE_SET, 0, false, .range.int_range = {0, 0}},
};

STATIC void get_tc_stat_sub_opts(struct sub_option_entry **sub_opts, unsigned int *count)
{
    *sub_opts = tc_stat_opts_param;
    *count = ARRAY_SIZE_COMPUTE(tc_stat_opts_param);
}

STATIC void *alloc_tc_stat_args_init(void)
{
    return calloc(1, sizeof(struct tc_stat_cmd_args));
}

STATIC int tc_stat_assign(void *args, struct sub_option_entry *opt, value_union *type_val)
{
    struct tc_stat_cmd_args *tc_args = (struct tc_stat_cmd_args *)args;

    if (strcmp(opt->name, "-clear") == 0 && tc_args->mode == TC_SET_NONE) {
        tc_args->mode = TC_SET_CLEAR;
    } else if (strcmp(opt->name, "-tc_id") == 0 && tc_args->mode == TC_SET_NONE) {
        tc_args->mode = TC_SET_ENABLE;
        tc_args->tc_id = (unsigned int)type_val->int_val;
    } else {
        hccn_err("Invalid input: Option -tc_id and -clear conflict with each other.");
        return TOOL_PRIVATE_ARGS_CONFLICT_ERR;
    }

    return 0;
}

STATIC int tool_tc_stat_exec(struct command_context *ctx)
{
    int ret;

    if (tool_is_uboe_mainboard(ctx->npu_info.mainboard_id) != true) {
        hccn_info("only server UBoE board support tc_stat cmd. (mainboard_id=0x%x)", ctx->npu_info.mainboard_id);
        return TOOL_UNSUPPORT_BOARD;
    }

    CHECK_BOND_DEV_RETURN(ctx->dev_name, ctx->slot_id);

    if (ctx->mode == MODE_GET) {
        return tool_get_tc_stat_exec(ctx);
    } else {
        ret = hccn_check_usr_identify();
        CHK_PRT_RETURN(
            ret != 0,
            hccn_err("permission denied: only root user is allowed, ret:%d logic_id:%d", ret, ctx->npu_info.logic_id),
            TOOL_PUBLIC_ROOT_UNSUPPORT);

        return tool_set_tc_stat_exec(ctx);
    }

    return 0;
}

STATIC void tool_tc_stat_print_help(struct command_context *ctx, unsigned int mode)
{
    switch (mode) {
        case MODE_ALL:
            tool_tc_stat_print_help(ctx, MODE_GET);
            tool_tc_stat_print_help(ctx, MODE_SET);
            break;
        case MODE_GET:
            TOOL_PRINT_CMD("-g", "-tc_stat", "get tc packet statistics");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            break;
        case MODE_SET:
            TOOL_PRINT_CMD("-s", "-tc_stat", "set tc packet statistics");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            TOOL_PRINT_OPT("-tc_id <tc_id>", "specify the tc id to enable statistics, range [0, 7]");

            TOOL_PRINT_CMD("-s", "-tc_stat", "set tc packet statistics");
            tool_print_npu_info(DEV_DEV_ATTR);
            tool_print_dev_info(DEV_BOND_DEV);
            TOOL_PRINT_OPT("-clear", "clear tc packet statistics");

            break;
        default:
            break;
    }
}

STATIC struct cmd_entry g_shell_cmds[] = {
    {"-link",
     get_link_sub_opts,
     MODE_BOTH,
     alloc_link_args_init,
     set_link_assign,
     tool_link_exec,
     {DEV_PORT_TYPE, DEV_DEV_ATTR},
     tool_link_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-process",
     NULL,
     MODE_GET,
     NULL,
     NULL,
     tool_process_exec,
     {DEV_NPU_ATTR},
     tool_process_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-bit_err",
     NULL,
     MODE_GET,
     NULL,
     NULL,
     tool_bit_err_exec,
     {DEV_PORT_TYPE},
     tool_bit_err_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-show_res",
     get_show_res_sub_opts,
     MODE_GET,
     alloc_show_res_args_init,
     show_res_assign,
     tool_show_res_exec,
     {DEV_DEV_ATTR},
     tool_show_res_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-show_list",
     NULL,
     MODE_GET,
     NULL,
     NULL,
     tool_show_list_exec,
     {DEV_DEV_ATTR},
     tool_show_list_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-context",
     get_context_sub_opts,
     MODE_GET,
     alloc_context_args_init,
     context_assign,
     tool_context_exec,
     {DEV_DEV_ATTR},
     tool_context_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-version",
     NULL,
     MODE_GET,
     NULL,
     NULL,
     tool_version_exec,
     {DEV_NPU_ATTR},
     tool_version_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-status",
     NULL,
     MODE_GET,
     NULL,
     NULL,
     tool_status_exec,
     {DEV_DEV_ATTR},
     tool_status_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-port_info",
     NULL,
     MODE_GET,
     NULL,
     NULL,
     tool_port_info_exec,
     {DEV_PORT_TYPE},
     tool_port_info_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-eth_test",
     get_eth_test_sub_opts,
     MODE_TEST,
     alloc_eth_test_init,
     eth_test_assign,
     tool_eth_test_exec,
     {DEV_DEV_ATTR},
     tool_eth_test_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-stat",
     get_stat_sub_opts,
     MODE_BOTH,
     alloc_stat_args_init,
     stat_assign,
     tool_stat_exec,
     {DEV_PORT_TYPE},
     tool_stat_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-peak_bw",
     get_bandwidth_sub_opts,
     MODE_GET,
     alloc_bandwidth_args_init,
     bandwidth_assign,
     tool_peak_bw_exec,
     {DEV_PORT_TYPE},
     tool_peak_bw_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-mtu",
     get_mtu_sub_opts,
     MODE_BOTH,
     alloc_mtu_args_init,
     set_mtu_assign,
     tool_mtu_exec,
     {DEV_DEV_ATTR},
     tool_mtu_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-ip",
     get_ip_sub_opts,
     MODE_BOTH,
     alloc_ip_args_init,
     ip_assign,
     tool_ip_exec,
     {DEV_DEV_ATTR},
     tool_ip_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-gateway",
     get_gateway_sub_opts,
     MODE_BOTH,
     alloc_gateway_args_init,
     gateway_assign,
     tool_gateway_exec,
     {DEV_DEV_ATTR},
     tool_gateway_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-loopback",
     get_lb_sub_opts,
     MODE_BOTH,
     alloc_lb_args_init,
     lb_assign,
     tool_lb_exec,
     {DEV_PORT_TYPE},
     tool_lb_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-arp",
     get_arp_sub_opts,
     MODE_BOTH,
     alloc_arp_args_init,
     arp_assign,
     tool_arp_exec,
     {DEV_DEV_ATTR},
     tool_arp_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-mac",
     get_mac_sub_opts,
     MODE_BOTH,
     alloc_mac_args_init,
     set_mac_assign,
     tool_mac_exec,
     {DEV_DEV_ATTR},
     tool_mac_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-bond_attr",
     get_bond_attr_sub_opts,
     MODE_BOTH,
     alloc_bond_attr_args_init,
     bond_attr_assign,
     tool_bond_attr_exec,
     {DEV_DEV_ATTR},
     tool_bond_attr_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-lldp",
     NULL,
     MODE_GET,
     NULL,
     NULL,
     tool_lldp_exec,
     {DEV_DEV_ATTR},
     tool_lldp_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-prio_tc",
     get_prio_tc_sub_opts,
     MODE_BOTH,
     alloc_prio_tc_args_init,
     prio_tc_assign,
     tool_prio_tc_exec,
     {DEV_DEV_ATTR},
     tool_prio_tc_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-udhcpc",
     get_udhcpc_sub_opts,
     MODE_SET,
     alloc_udhcpc_args_init,
     udhcpc_assign,
     tool_udhcpc_exec,
     {DEV_DEV_ATTR},
     tool_udhcpc_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-dscp_to_tc",
     get_dscp_to_tc_sub_opts,
     MODE_GET,
     alloc_dscp_to_tc_args_init,
     dscp_to_tc_assign,
     tool_dscp_to_tc_exec,
     {DEV_DEV_ATTR},
     tool_dscp_to_tc_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
    {"-tc_stat",
     get_tc_stat_sub_opts,
     MODE_BOTH,
     alloc_tc_stat_args_init,
     tc_stat_assign,
     tool_tc_stat_exec,
     {DEV_DEV_ATTR},
     tool_tc_stat_print_help,
     NULL,
     0,
     0,
     {{0}},
     NULL},
};

void tool_get_shell_cmds(struct cmd_entry **cmds, unsigned int *count)
{
    *cmds = g_shell_cmds;
    *count = ARRAY_SIZE_COMPUTE(g_shell_cmds);
}
