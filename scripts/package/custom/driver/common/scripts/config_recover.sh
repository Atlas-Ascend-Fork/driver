#!/bin/bash

# ------------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ------------------------------------------------------------------------------------------------------------

# 新增持久化子系统提供"脚本层恢复"统一入口（unified_recover）。
# 部署时安装到 driver/script/。

# 与 C 侧 dcmi_inner_cfg_unified.h 保持一致
PERSIST_CFG_PATH="/etc/user_persist_cfg"
PERSIST_ENABLE_HEADER="ENABLE_CONFIG_INFO:"

# npu-smi 可执行路径。默认使用生产路径 /usr/local/sbin/npu-smi，
# 亦可通过环境变量 NPUSMI_BIN 指定其他可执行文件。
NPUSMI_BIN="${NPUSMI_BIN:-/usr/local/sbin/npu-smi}"

PERSIST_LOG_FILE="/var/log/device_boot_init.log"

function log()
{
    if [ ! -f "${PERSIST_LOG_FILE}" ]; then
        touch "${PERSIST_LOG_FILE}"
        chmod 600 "${PERSIST_LOG_FILE}"
    fi
    chmod 600 "${PERSIST_LOG_FILE}"
    local cur_date=$(date +"%Y-%m-%d %H:%M:%S")
    echo "[aicpu] [$cur_date] "$1 >> "${PERSIST_LOG_FILE}"
}

# 读取 /etc/ascend_install.info 安装参数；失败时回填默认值
function common_recover_load_install_param()
{
    local installInfo="/etc/ascend_install.info"

    username=$(grep -r "^UserName=" "${installInfo}" 2>/dev/null | cut -d"=" -f2-)
    usergroup=$(grep -r "^UserGroup=" "${installInfo}" 2>/dev/null | cut -d"=" -f2-)
    Driver_Install_Path_Param=$(grep -r "^Driver_Install_Path_Param=" "${installInfo}" 2>/dev/null | cut -d"=" -f2-)

    if [ x"$username" = x"" ]; then
        username=HwHiAiUser
        usergroup=HwHiAiUser
    fi
    Driver_Install_Path_Param="${Driver_Install_Path_Param%*/}"

    if [ -f "${Driver_Install_Path_Param}"/driver/script/specific_func.inc ]; then
        . "${Driver_Install_Path_Param}"/driver/script/specific_func.inc
    fi
}

# 读取统一文件首行 ENABLE_CONFIG_INFO 的 enable 列表
#   输入：$1 = 配置文件路径（默认 PERSIST_CFG_PATH）
#   输出：stdout 返回 enable 列表（以 '|' 分隔，顺序即恢复优先级）；无头部时为空
function parse_enable_header()
{
    local cfg_file="${1:-${PERSIST_CFG_PATH}}"
    local line=""

    line=$(head -1 "${cfg_file}" 2>/dev/null | grep "^${PERSIST_ENABLE_HEADER}")
    if [ -z "$line" ]; then
        return 0
    fi
    echo "${line#${PERSIST_ENABLE_HEADER}}"
}

# 门控：cfg_name 是否在 enable 列表中
#   输入：$1 = cfg_name；$2 = enable 列表（'|' 分隔）
#   返回：0 表示启用；1 表示未启用（或列表为空）
function check_config_mode()
{
    local name="$1"
    local list="$2"

    [ -z "$name" ] && return 1
    [ -z "$list" ] && return 1

    local old_ifs="$IFS"
    IFS='|'
    local m
    for m in $list; do
        if [ "$m" = "$name" ]; then
            IFS="$old_ifs"
            return 0
        fi
    done
    IFS="$old_ifs"
    return 1
}

# 校验配置路径与 phy_id 的绝对安全（防软链接攻击、root 属主、phy_id 合法性）。
#   输入：$1 = 配置文件路径（默认 PERSIST_CFG_PATH）；$2 = phy_id（可空）
#   返回：0 校验通过；非 0 校验失败
function check_conf_path_and_phy_id()
{
    local conf="${1:-${PERSIST_CFG_PATH}}"
    local phy_id="$2"

    if [ -L "$conf" ]; then
        log "${conf} path is soft link, this has security risk, not take effect."
        return 1
    fi

    local user_id=$(stat -c %u "${conf}" 2>/dev/null)
    local group_id=$(stat -c %g "${conf}" 2>/dev/null)
    if [ ! -n "${user_id}" ] || [ ! -n "${group_id}" ]; then
        log "${conf} user or group not exist, this has security risk, not take effect."
        return 1
    fi

    if [ "${user_id}" != "0" ] || [ "${group_id}" != "0" ]; then
        log "${conf} The owner is not root, this has security risk, not take effect."
        return 1
    fi

    if [ -n "$phy_id" ] && [[ ! "$phy_id" =~ ^[0-9]+$ ]]; then
        log "The phy_id [${phy_id}] is not number."
        return 1
    fi

    return 0
}

# 等待 /dev/davinci<id> 就绪（设备属主与安装用户匹配），带超时。
#   输入：$1 = 设备节点（如 /dev/davinci_manager）；$2 = 超时次数（默认 12，每次 5s）
#   返回：0 就绪；非 0 超时未就绪
function wait_device_ready()
{
    local dev="$1"
    local timeout="${2:-12}"

    local counter=0
    local manager_user=""
    local manager_group=""
    while [ ${counter} -lt ${timeout} ]; do
        counter=$(($counter + 1))
        manager_user=$(ls -l "$dev" 2>/dev/null | awk '{print $3}')
        manager_group=$(ls -l "$dev" 2>/dev/null | awk '{print $4}')
        if [ x"${username}" = x"${manager_user}" ] && [ x"${usergroup}" = x"${manager_group}" ]; then
            break
        else
            log "dev $dev ${counter} times username [${username}] manager_user [${manager_user}] mismatch"
            sleep 5
        fi
    done
    manager_user=$(ls -l "$dev" 2>/dev/null | awk '{print $3}')
    manager_group=$(ls -l "$dev" 2>/dev/null | awk '{print $4}')
    if [ x"${username}" != x"${manager_user}" ]; then
        log "dev $dev username [${username}] manager_user [${manager_user}] mismatch, exit"
        return 1
    fi

    if [ x"${usergroup}" != x"${manager_group}" ]; then
        log "dev $dev usergroup [${usergroup}] manager_group [${manager_group}] mismatch, exit"
        return 1
    fi

    return 0
}

# CmdLineCheck：对将要 eval/set 的 cmd 做类型专属严格正则白名单校验。
#   仅允许：npu-smi set -t <type> 及后续由 字母数字 空格 . / - _ : , x 组成的参数。
#   拒绝 ; && || $() 反引号 重定向 换行 等注入向量。
#   输入：$1 = cmd；$2 = 允许的 -t 类型名（可空，为空则跳过类型校验）
#   返回：0 通过；非 0 拒绝
function CmdLineCheck()
{
    local cmd="$1"
    local type_allow="$2"

    [ -z "$cmd" ] && return 1
    # 拒绝注入向量：; && || $() 反引号 重定向 管道
    if echo "$cmd" | grep -qE '[;&|<>$`]|&&|\|\|'; then
        return 1
    fi
    # 仅允许 npu-smi set 打头
    case "$cmd" in
        "npu-smi set -t"*) ;;
        *) return 1 ;;
    esac
    # 参数白名单：字母 数字 空格 . / - _ : , x
    if ! echo "$cmd" | grep -qE '^npu-smi set -t [A-Za-z0-9./_-]+ [A-Za-z0-9./_:,x -]*$'; then
        return 1
    fi
    # 类型匹配（可选）
    if [ -n "$type_allow" ]; then
        case "$cmd" in
            "npu-smi set -t ${type_allow}"*) ;;
            *) return 1 ;;
        esac
    fi
    return 0
}

# phyid_remap：通过 npu-smi info -t phyid-remap 把 phy_id 映射为
#   NPU ID(逻辑 id) / Chip ID / Slot ID(物理 slot)。
#   输入：$1 = phy_id
#   输出：stdout "NPU_ID CHIP_ID SLOT_ID"；返回 0 成功；非 0 失败
function phyid_remap()
{
    local phy_id="$1"
    [ -z "$phy_id" ] && return 1

    local npu_id=""
    local chip_id=""
    local slot_id=""
    local map_out
    map_out=$("${NPUSMI_BIN}" info -t phyid-remap -p "${phy_id}" 2>/dev/null)
    npu_id=$(echo "${map_out}" | grep "NPU ID" | awk -F ':' '{print $2}' | xargs)
    chip_id=$(echo "${map_out}" | grep "Chip ID" | awk -F ':' '{print $2}' | xargs)
    slot_id=$(echo "${map_out}" | grep "Slot ID" | awk -F ':' '{print $2}' | xargs)
    if [ -z "$npu_id" ]; then
        return 1
    fi
    echo "${npu_id} ${chip_id} ${slot_id}"
    return 0
}

# 读取统一文件前用共享(读)锁与 C 侧写锁互斥。当前读端不加锁：
# C 侧写文件采用 rename 原子替换（先写 .bak 再换名），读端总是读到完整旧/新文件，
# 不会读到写一半的数据，故无需读锁。
# =================== unified recovery ===================

# === unified recovery: 从 /etc/user_persist_cfg 读取并执行启用类型的 cmd 列 ===
#
# 恢复入口：被调用时按 cfg 文件行序，逐行执行启用类型的 cmd 列（原样下发）。
# 恢复按子系统(cfg_name)划分；新增命令属于已有子系统时复用其恢复；脚本侧不做 slot
# 匹配——cmd 内 -i 已决定作用于哪个 slot，直接执行即对其生效；无 -i 的全局命令
# (slot 记 -1)同样原样执行。
# 流程：
#   1. 检查统一文件存在
#   2. 校验路径/属主安全 (check_conf_path_and_phy_id)
#   3. 等待设备就绪 (wait_device_ready)
#   4. 解析首行 enable 列表 (parse_enable_header)
#   5. 逐行读取统一文件，仅对 cfg_name 在 enable 列表中的行下发 cmd
#   6. CmdLineCheck 防注入 → 带重试的 npu-smi set 执行
#
# 返回值：0 表示执行完毕；非 0 表示出错
# unified_recover
#   从 /etc/user_persist_cfg 恢复所有启用类型的配置行。
#   每行 cmd 为完整可执行的 npu-smi 命令。cfg 中 slot_id 与 cmd 的 -i 均为物理 id。
#   恢复本设备：仅执行 slot_id == 本设备物理 Slot ID 的行(或全局 -1 行)；
#   执行前把 cmd 的 -i(物理) 改写为逻辑 id(NPU ID)；全局(-1)行不改写、原样执行。
#   仅执行 cfg_name 处于首行 ENABLE_CONFIG_INFO enable 列表中的行。
function unified_recover()
{
    local phy_id_local="${phy_id}"
    local phys_slot=""
    local logic_id=""

    # 读取安装参数(设置 username/usergroup)，供 wait_device_ready 比对设备属主
    common_recover_load_install_param

    if [ ! -f "${PERSIST_CFG_PATH}" ]; then
        log "unified_recover: ${PERSIST_CFG_PATH} not found, skip"
        return 2
    fi

    check_conf_path_and_phy_id "${PERSIST_CFG_PATH}" "${phy_id_local}" || return 1
    wait_device_ready /dev/davinci_manager 37 || return 1

    local remap_out
    local remap_try=0
    while [ -z "${remap_out}" ] && [ ${remap_try} -lt 20 ]; do
        remap_out=$(phyid_remap "${phy_id_local}")
        if [ -z "${remap_out}" ]; then
            remap_try=$((remap_try + 1))
            log "unified_recover phyid-remap retry ${remap_try}/20"
            sleep 1
        fi
    done
    if [ -z "${remap_out}" ]; then
        log "Error: Failed to get phyid-remap info for phy_id ${phy_id_local} after 20 retries."
    fi
    if [ -n "$remap_out" ]; then
        logic_id=$(echo "${remap_out}" | awk '{print $1}')
        phys_slot=$(echo "${remap_out}" | awk '{print $3}')
    fi
    log "unified_recover start: phy_id=${phy_id_local}, logic_id=${logic_id}, phys_slot=${phys_slot}"

    local enable_list
    enable_list=$(parse_enable_header "${PERSIST_CFG_PATH}")

    local parsed_cfg=0
    local restored=0
    local actual_cmd=""
    while IFS='|' read -r cfg_name slot_id cmd; do
        [ -z "${cfg_name}" ] && continue
        # 跳过首行 enable 头部及注释/空行
        case "${cfg_name}" in
            \#*) continue ;;
            ENABLE_CONFIG_INFO:*) continue ;;
        esac

        # 仅恢复启用列表中的类型
        check_config_mode "${cfg_name}" "${enable_list}" || { log "unified_recover disabled type: ${cfg_name}, skip"; continue; }

        actual_cmd="${cmd}"
        [ -z "${actual_cmd}" ] && continue

        # 物理 slot 匹配：-1 为全局(本设备执行)；否则须等于本设备物理 slot
        if [ "${slot_id}" != "-1" ]; then
            [ -n "${phys_slot}" ] && [ "${slot_id}" = "${phys_slot}" ] || { log "unified_recover slot mismatch: cfg_slot=${slot_id}, phys_slot=${phys_slot:-NA}, skip"; continue; }
            # 执行前把 cmd 的 -i(物理) 改写为逻辑 id
            [ -n "${logic_id}" ] && actual_cmd=$(persist_rewrite_i_value "${actual_cmd}" "${logic_id}")
        else
            # 全局行：不改写 -i，原样执行
            :
        fi
        parsed_cfg=$((parsed_cfg + 1))

        # 防注入白名单校验（cmd 须为合法 npu-smi set 命令）
        CmdLineCheck "${actual_cmd}" "" || { log "unified_recover illegal cmd: ${actual_cmd}"; continue; }

        wait_device_ready "/dev/davinci${phy_id_local}" 12
        # actual_cmd 形如 "npu-smi set -t ..."：剥离 "npu-smi " 前缀得到参数，
        # 由 NPUSMI_BIN 指定实际二进制（默认 /usr/local/sbin/npu-smi）。
        local cmd_args="${actual_cmd#npu-smi }"
        local j
        for j in 0 1 2 3 4; do
            "${NPUSMI_BIN}" ${cmd_args}
            local ret=$?
            if [ ${ret} -eq 0 ]; then
                log "unified_recover ok: ${actual_cmd}"
                restored=$((restored + 1))
                break
            fi
            log "unified_recover retry ${j}: ${ret}"
            sleep 10
        done
    done < "${PERSIST_CFG_PATH}"

    log "unified_recover done: parsed=${parsed_cfg}, restored=${restored}"
    return 0
}

# 把 cmd 中 "-i <值>" 的值改写为 new_value；无 -i 则原样返回。用于恢复时物理→逻辑转换。
#   输入：$1 = cmd；$2 = new_value
#   输出：stdout 改写后的 cmd
function persist_rewrite_i_value()
{
    local cmd="$1"
    local new_value="$2"
    [ -z "$new_value" ] && { echo "$cmd"; return; }

    case "$cmd" in
        *"-i "*) ;;
        *) echo "$cmd"; return ;;
    esac
    # 定位 "-i " 及其后的值(到下一个空白为止)，替换为 new_value
    local head="${cmd%%-i *}"
    local tail="${cmd#*-i }"
    local val="${tail%% *}"
    if [ -z "$val" ]; then
        echo "$cmd"; return
    fi
    echo "${head}-i ${new_value}${tail#${val}}"
}

# =================== 独立执行入口 ===================
# 作为统一持久化恢复脚本被 driver 启动接线触发：$1 = phy_id。
# 执行 unified_recover 恢复 /etc/user_persist_cfg 中所有启用类型。
phy_id="${1}"
unified_recover
exit $?

