/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "tls.h"
#include "hccn_err.h"
#include "tool_comm.h"
#include "tool_log.h"
#include "tool_param.h"
#include "tool_cmd.h"
#include "tool_cmd_err.h"

void tool_print_help_prompt(int argc, char **argv, int err_help_level)
{
    (void)argc;

    switch (err_help_level) {
        case HELP_LEVEL_NONE:
            break;
        case HELP_LEVEL_GLOBAL:
            TOOL_PRINT_ERR("Enter [ hccn_tool -h ] for more details.");
            break;
        case HELP_LEVEL_MODE:
            TOOL_PRINT_ERR("Enter [ hccn_tool -h %s ] for more details.", argv[ARGS_MODE_INDEX]);
            break;
        case HELP_LEVEL_CMD:
            TOOL_PRINT_ERR("Enter [ hccn_tool -h %s ] for more details.", argv[ARGS_MAIN_CMD_INDEX]);
            break;
        default:
            break;
    }
    return;
}

void tool_print_npu_info(unsigned int npu_info)
{
    switch (npu_info) {
        case DEV_PORT_TYPE:
            TOOL_PRINT_OPT("-i <dev_id>", "device id");
            TOOL_PRINT_OPT("-u <udie_id>", "udie id");
            TOOL_PRINT_OPT("-p <port_id>", "port id");
            break;
        case DEV_DEV_ATTR:
            TOOL_PRINT_OPT("-i <dev_id>", "device id");
            break;
        case DEV_NPU_ATTR:
            TOOL_PRINT_OPT("-i <dev_id>", "device id");
            break;
        case DEV_GLOBAL_ATTR:
            TOOL_PRINT_OPT("-all", "all devices");
            break;
        case DEV_OPTICAL_ATTR:
            TOOL_PRINT_OPT("-i <dev_id>", "device id");
            TOOL_PRINT_OPT("-optical_id <optical_id>", "optical id");
            break;
        default:
            break;
    }
}

void tool_print_dev_info(unsigned int dev_info)
{
    switch (dev_info) {
        case DEV_UDMA_DEV:
            TOOL_PRINT_OPT("-d <udma_dev_name>", "udma dev name");
            break;
        case DEV_NET_DEV:
            TOOL_PRINT_OPT("-d <ndev_name>", "netdev name");
            break;
        case DEV_BOND_DEV:
            TOOL_PRINT_OPT("-d <bond_ndev_name>", "bond netdev name");
            break;
        default:
            break;
    }
}

STATIC void tool_print_help_global(void)
{
    const char *modes[] = {"-g", "-s", "-t"};
    unsigned int idx = 0;

    TOOL_PRINT_INFO("Usage");
    TOOL_PRINT_INFO("\thccn_tool -mode -cmd -npu_info [-options]");
    TOOL_PRINT_INFO("mode:");
    for (idx = 0; idx < ARRAY_SIZE_COMPUTE(modes); idx++) {
        TOOL_PRINT_INFO("\t%s\tFor -cmd and -npu_info, enter [ hccn_tool -h %s ] for more details.", modes[idx],
                        modes[idx]);
    }
    TOOL_PRINT_INFO("example:");
    TOOL_PRINT_INFO("\thccn_tool -g -link -i 0 -u 1 -p 0\tquery link status");
}

STATIC void tool_print_help_by_mode(struct command_context *ctx)
{
    if (ctx->match_cmd == NULL || ctx->match_cmd->exec == NULL) {
        tool_print_help_prompt(0, NULL, HELP_LEVEL_GLOBAL);
        return;
    }

    (void)ctx->match_cmd->exec(ctx);
}

STATIC void tool_help_exec_by_mode(struct command_context *ctx, unsigned int mode)
{
    tool_get_cmds_func *cmds_func = NULL;
    unsigned int func_count = 0;
    struct cmd_entry *cmds = NULL;
    unsigned int cmd_count = 0;
    unsigned int func_idx = 0;
    unsigned int cmd_idx = 0;

    // non-help cmds
    tool_get_main_cmds_funcs(&cmds_func, &func_count);
    for (func_idx = 0; func_idx < func_count; func_idx++) {
        cmds_func[func_idx](&cmds, &cmd_count);
        for (cmd_idx = 0; cmd_idx < cmd_count; cmd_idx++) {
            if (cmds[cmd_idx].print_help == NULL) {
                continue;
            }
            cmds[cmd_idx].print_help(ctx, mode);
        }
    }
}

STATIC void tool_print_help_by_cmd(struct command_context *ctx)
{
    if (ctx->match_cmd == NULL || ctx->match_cmd->print_help == NULL) {
        tool_print_help_prompt(0, NULL, HELP_LEVEL_GLOBAL);
        return;
    }

    ctx->match_cmd->print_help(ctx, MODE_ALL);
    return;
}

void tool_exe_help(struct command_context *ctx)
{
    switch (ctx->help_level) {
        case HELP_LEVEL_NONE:
            break;
        case HELP_LEVEL_GLOBAL:
            tool_print_help_global();
            break;
        case HELP_LEVEL_MODE:
            tool_print_help_by_mode(ctx);
            break;
        case HELP_LEVEL_CMD:
            tool_print_help_by_cmd(ctx);
            break;
        default:
            break;
    }
    return;
}

STATIC void tool_handle_err_comm(struct command_context *ctx, int exe_ret, struct tool_err_info *err_list,
                                 unsigned int size, int *err_help_level)
{
    (void)ctx;
    struct tool_err_info *err_info = NULL;
    unsigned int i;

    for (i = 0; i < size; i++) {
        if (err_list[i].err_code != exe_ret) {
            continue;
        }
        err_info = &err_list[i];
        break;
    }

    if (err_info == NULL) {
        TOOL_PRINT_ERR("Other_Error: Please collect logs and contact Huawei engineers.");
        return;
    }

    if (err_info->err_str != NULL) {
        if (err_info->err_level == PRINT_LEVEL_INFO) {
            TOOL_PRINT_INFO("%s", err_info->err_str);
        } else {
            TOOL_PRINT_ERR("%s", err_info->err_str);
        }
    }

    *err_help_level = err_info->help_level;
}

STATIC void tool_handle_user_input_err(struct command_context *ctx, int ret, int *err_help_level)
{
    static struct tool_err_info err_list[] = {
        {TOOL_PUBLIC_MODE_EMPTY_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_GLOBAL,
         "Invalid input: Operation mode not specified. Required: -g(GET)/ -s(SET)/ -t(TEST)"},
        {TOOL_PUBLIC_MODE_TYPE_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_GLOBAL,
         "Invalid input: Invalid operation mode. Required: -g (GET) / -s (SET) / -t (TEST)"},
        {TOOL_PUBLIC_CMD_EMPTY_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_MODE, "Invalid input: Command not specified."},
        {TOOL_PUBLIC_CMD_TYPE_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_MODE, "Invalid input: Invalid command."},
        {TOOL_PUBLIC_CMD_MODE_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Unsupported operation: This command is not support with current mode(-g, -s or -t)."},
        {TOOL_PUBLIC_ARGS_PARSE_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: Invalid value for current command."},
        {TOOL_PUBLIC_ARGS_ID_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD, "Invalid input: Command option is illegal."},
        {TOOL_PUBLIC_ARGS_RANGE_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD, "Invalid input: Command option is out of range."},
        {TOOL_PUBLIC_ARGS_REPEAT_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD, "Invalid input: Command option is duplicated."},
        {TOOL_PUBLIC_ARGS_MISMATCH_CMD_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: Invalid value for current command."},
        {TOOL_PUBLIC_ARGS_CHIP_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: target chip is invalid, please check."},
        {TOOL_PUBLIC_ARGS_UDIE_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: target udie is invalid, please check."},
        {TOOL_PUBLIC_ARGS_PORT_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: target port is invalid, please check."},
        {TOOL_PUBLIC_ARGS_DEV_NAME_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: The device name is invalid, please check."},
        {TOOL_PRIVATE_ARGS_NUM_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: The total count of options is wrong."},
        {TOOL_PRIVATE_ARGS_PARSE_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: Invalid value or empty value for current command."},
        {TOOL_PRIVATE_ARGS_REPEAT_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD, "Invalid input: Option duplicated."},
        {TOOL_PRIVATE_ARGS_CONFLICT_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: Option entered conflicts with other option."},
        {TOOL_PRIVATE_ARGS_MISMATCH_MODE_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: Unknown option or required option is missing."},
        {TOOL_PRIVATE_ARGS_VALUE_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: The option value is invalid, please check."},
        {TOOL_PRIVATE_CONF_TASK_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: Invalid config file parameter or format, please check '/var/log/messages' for details."},
        {TOOL_EXE_USER_ABORT_CMD_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE, "Invalid input: User aborts command."},
        {TOOL_EXE_USER_TRY_ABORT_CMD_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE, "User aborts command."},
    };

    tool_handle_err_comm(ctx, ret, err_list, ARRAY_SIZE_COMPUTE(err_list), err_help_level);
}

STATIC void tool_handle_tls_err(struct command_context *ctx, int ret, int *err_help_level)
{
    static struct tool_err_info err_list[] = {
        {TLS_INPUT_CERT_COUNT_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: The total count of options is wrong."},
        {
            TLS_PWD_COMPLEXITY_ERR,
            PRINT_LEVEL_INFO,
            HELP_LEVEL_NONE,
            "Invalid input: The complexity of password you input is too low, please choose another one!",
        },
        {
            TLS_PWD_LEN_INVALID_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
            "Invalid input: Your input password length is illegal, "
            "length must between [8] and [15]", // PWD_MIN_LEN PWD_MAX_LEN
        },
        {TLS_NO_WEAK_PWD_DICT, PRINT_LEVEL_INFO, HELP_LEVEL_NONE,
         "Invalid input: You have not configured a weak password dictionary, please config to ensure safer"},
        {TLS_WEAK_PWD_DICT_NULL, PRINT_LEVEL_INFO, HELP_LEVEL_NONE,
         "Invalid input: There is nothing in weak password dictionary, please config to ensure safer"},
        {TLS_WEAK_PWD_DICT_TOO_MANY, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Invalid input: You config the weak passwords exceed 10000 entries, invalid!"},
        {TLS_WEAK_PWD_DICT_CHECK_FAIL, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Other_Error: Please collect logs and contact Huawei engineers."},
        {TLS_PWD_TOO_WEAK_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Invalid input: The password you input is too weak, please choose another one!"},
        {TLS_NO_CERT_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: No certificate found, please set certs firstly!"},
        {TLS_CERT_EXPIRED_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE, "Environment error: The Certificate has expired!"},
        {TLS_CERT_ILLEGAL_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE, "Environment error: The certificates are illegal!"},
        {
            TLS_CERT_VERIFY_FAIL,
            PRINT_LEVEL_ERR,
            HELP_LEVEL_NONE,
            "Environment error: Failed to verify the certificate chain, make sure the certificate chain is correct!",
        },
        {TLS_CERT_LEN_INVALID_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Invalid input: The certificate length is invalid!"},
        {TLS_CERT_DISCONTINOUS_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Invalid input: The certificate chain is not continuous!"},
        {TLS_CA_WITHOUT_PRI_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Invalid input: No pri key, cannot assign ca without pri key!"},
    };

    tool_handle_err_comm(ctx, ret, err_list, ARRAY_SIZE_COMPUTE(err_list), err_help_level);
}

STATIC void tool_handle_dev_exe_err(struct command_context *ctx, int ret, int *err_help_level)
{
    static struct tool_err_info err_list[] = {
        {DEV_SYS_BUSY_ERR, PRINT_LEVEL_INFO, HELP_LEVEL_NONE,
         "Environment error: hccn_tool is busy, please try again."},
        {TOOL_PUBLIC_ROOT_UNSUPPORT, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: pls check this cmd run permission."},
        {TOOL_PUBLIC_ENV_UNSUPPORT, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: pls check this cmd run environment."},
        {DEV_EXE_CONFLICT_IP_ADDR_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: The ip address configured is conflicted!"},
        {DEV_EXE_GATEWAY_NOT_PRESET_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: Get gateway failed, because no gateway was preset there!"},
        {DEV_EXE_IP_ADDRESS_NOT_PRESET_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: Get ip failed, because no ip was preset there!"},
        {DEV_EXE_DIFF_SEGMT_GTWY_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: The segment of configured gateway doesn't match that of the configured ip address!"},
        {TOOL_DHCPC_PROCESS_EXIST_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: udhcpc running, don't run again!"},
        {TOOL_DHCPC_CONFIG_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: Cmd execute failed, no ip and router set."},
        {TOOL_TROUTE_PROCESS_EXIST_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Environment error: Traceroute is running, please kill the running process and start a new one."},
        {DEV_EXE_TRACEROUTE_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE, "Environment error: Traceroute execution failed."},
        {DEV_EXE_TRACEROUTE_TIMEOUT, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: Traceroute execution timeout."},
        {TOOL_EXE_DEV_INFO_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE, "Environment error: Get device info failed."},
        {DEV_EXE_ETH_TEST_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Other_Error: Please collect logs and contact Huawei engineers."},
        {DEV_QOS_MAP_CONFLICT_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Invalid input: Cannot map different qos to the same dscp."},
        {DEV_QOS_UNMAP_REPEAT_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: Cannot unmap not configured qos."},
        {TOOL_GATEWAY_OR_ARP_RECOVERY_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: Link up executed, but recovery failed, "
         "please check '/var/log/hccn_tool/hccn_set.log' for details."},
        {TOOL_ACCESS_CONF_FILE_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: Cmd executed successfully, "
         "but the hccn.conf can't access, persistent configuration failed."},
        {TOOL_PARAM_IP_INVALID_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Invalid input: The ip address you configured is invalid!"},
        {DEV_NPU_BUSY_ERR, PRINT_LEVEL_INFO, HELP_LEVEL_NONE,
         "Environment error: The NPU resource is busy, please try again."},
        {TOOL_PERFTEST_RESET, PRINT_LEVEL_ERR, HELP_LEVEL_NONE, "The urma perftest command has been reset."},
        {TOOL_PERFTEST_TIME_OUT, PRINT_LEVEL_ERR, HELP_LEVEL_NONE, "Environment error: The cmd line execute timeout!"},
        {TOOL_PERFTEST_NOMEM, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: There is not enough memory to perform the requested, please decrease your parameters."},
    };

    tool_handle_err_comm(ctx, ret, err_list, ARRAY_SIZE_COMPUTE(err_list), err_help_level);
}

STATIC void tool_handle_product_err(struct command_context *ctx, int ret, int *err_help_level)
{
    static struct tool_err_info err_list[] = {
        {TOOL_UNSUPPORT_BOARD, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Unsupported operation: The command is not supported on this product."},
        {TOOL_DEV_NAME_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD, "Invalid input: target dev_name not found, please check."},
        {TOOL_CONF_NOT_EXIST, PRINT_LEVEL_ERR, HELP_LEVEL_CMD, "Environment error: No configuration found."},
        {TOOL_OPERATE_CONF_FILE_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: Cmd executed successfully, but failed to persist changes to hccn.conf."},
        {TOOL_CONF_ALREADY_EXIST, PRINT_LEVEL_ERR, HELP_LEVEL_CMD, "Environment error: Configuration already exists."},
        {TOOL_ROUTE_NEXT_HOP_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD, "Invalid input: Nexthop has invalid gateway."},
        {TOOL_ROUTE_TABLE_NOT_EXIST_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Environment error: FIB table does not exist!"},
        {TOOL_NO_IP_PRESET_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Environment error: Unable to configure. Please configure ip address firstly!"},
        {TOOL_ROUTE_DEST_NET_ADDR_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: Destination network address is not aligned with subnet mask."},
        {TOOL_PUBLIC_ARGS_OPTICAL_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: target optical is invalid, please check."},
        {TOOL_UNSUPPORT_XSFP, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Unsupported operation: The command is not supported by the optical module."},
        {TOOL_TARGET_OBJECT_BUSY, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Environment error: The target object is busy. Please try again later."},
        {TOOL_TARGET_OBJECT_UNINIT, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Environment error: The target object is uninitialized. Please try again later."},
        {TOOL_TIMEOUT_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Environment error: Command execution timeout. Collect logs and contact Huawei engineers."},
        {TOOL_XSFP_UNPRESENT_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Environment error: Target optical module not present."},
        {TOOL_XSFP_PEER_UNINIT_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Environment error: Target optical module peer not init."},
        {TOOL_XSFP_LOCK_OP_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Environment error: Target optical module lock operation failed."},
        {TOOL_FILE_PATH_ERROR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD, "Invalid input: Target path is invalid, please check."},
        {TOOL_UNSUPPORT_DEV_NAME, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Unsupport operation: The command is not supported on the target dev name."},
        {TOOL_CMD_ALREADY_RUNNING, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Environment error: A task is already running. Please retry later."},
        {TOOL_UNSUPPORT_PORT_TYPE, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Unsupported operation: The command is not supported on the target port."},
        {TOOL_PARAM_MAC_INVALID_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: The mac address you configured is invalid!"},
        {TOOL_PROD_IP_INVALID_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_CMD,
         "Invalid input: The IP address format is invalid, please check."},
        {TOOL_CFG_RECOVERY_ERR, PRINT_LEVEL_ERR, HELP_LEVEL_NONE,
         "Other_Error: Please collect logs and contact Huawei engineers. "
         "check '/var/log/hccn_tool/hccn_set.log' for details."},
    };

    tool_handle_err_comm(ctx, ret, err_list, ARRAY_SIZE_COMPUTE(err_list), err_help_level);
}

void tool_handle_cmd_err(int argc, char **argv, struct command_context *ctx, int ret)
{
    int err_help_level = HELP_LEVEL_NONE;
    unsigned int err_type;

    if (ret == TOOL_EXE_SUCCESS) {
        if (ctx->mode != MODE_GET && ctx->mode != MODE_HELP) {
            TOOL_PRINT_INFO("Cmd executed successfully!");
        }
        LOG_PROMPT(ctx, "hccn tool execution succeed!");
        return;
    } else {
        LOG_PROMPT(ctx, "hccn tool execution failed! ret=0x%x", ret);
    }

    err_type = ((unsigned int)ret & HCCN_ERR_MASK);
    switch (err_type) {
        case TOOL_USER_INPUT_PARAM_ERR:
            tool_handle_user_input_err(ctx, ret, &err_help_level);
            break;
        case DSMI_EXE_ERR:
            TOOL_PRINT_ERR("Other_Error: Please collect logs and contact Huawei engineers.");
            break;
        case DEV_EXE_ERR:
            tool_handle_dev_exe_err(ctx, ret, &err_help_level);
            break;
        case TOOL_TLS_ERR:
            tool_handle_tls_err(ctx, ret, &err_help_level);
            break;
        case TOOL_PRODUCT_ERR_BASE:
            tool_handle_product_err(ctx, ret, &err_help_level);
            break;
        default:
            TOOL_PRINT_ERR("Other_Error: Please collect logs and contact Huawei engineers.");
    }

    tool_print_help_prompt(argc, argv, err_help_level);
    return;
}

STATIC int tool_help_exec_by_get_mode(struct command_context *ctx)
{
    tool_help_exec_by_mode(ctx, MODE_GET);
    return 0;
}

STATIC int tool_help_exec_by_set_mode(struct command_context *ctx)
{
    tool_help_exec_by_mode(ctx, MODE_SET);
    return 0;
}

STATIC int tool_help_exec_by_test_mode(struct command_context *ctx)
{
    tool_help_exec_by_mode(ctx, MODE_TEST);
    return 0;
}

STATIC struct cmd_entry g_help_cmds[] = {
    {"-g", NULL, MODE_HELP, NULL, NULL, tool_help_exec_by_get_mode, {0}, NULL, NULL, 0, 0, {{0}}, NULL},
    {"-s", NULL, MODE_HELP, NULL, NULL, tool_help_exec_by_set_mode, {0}, NULL, NULL, 0, 0, {{0}}, NULL},
    {"-t", NULL, MODE_HELP, NULL, NULL, tool_help_exec_by_test_mode, {0}, NULL, NULL, 0, 0, {{0}}, NULL},
};

void tool_get_help_cmds(struct cmd_entry **cmds, unsigned int *count)
{
    *cmds = g_help_cmds;
    *count = ARRAY_SIZE_COMPUTE(g_help_cmds);
}

int tool_double_check(const char *info)
{
    int echo;

    TOOL_PRINT_INFO("%s(y/n)", info);
    echo = getchar();
    if ((echo == 'n') || (echo == 'N')) {
        return TOOL_EXE_USER_TRY_ABORT_CMD_ERR;
    }
    if ((echo != 'y') && (echo != 'Y')) {
        return TOOL_EXE_USER_ABORT_CMD_ERR;
    }
    echo = getchar();
    if (echo != '\n') {
        return TOOL_EXE_USER_ABORT_CMD_ERR;
    }

    return 0;
}
