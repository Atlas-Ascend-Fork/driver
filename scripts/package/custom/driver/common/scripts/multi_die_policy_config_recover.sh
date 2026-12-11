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

set +e

log_file="/var/log/device_boot_init.log"
installInfo="/etc/ascend_install.info"
mode=-1
ChipType=""
CmdLineCheck='^npu-smi +set +-t +multi-die-policy +-d +[0-1]$'

function log()
{
    if [ ! -f "$log_file" ]; then
        touch $log_file
        chmod 600 $log_file
    fi
    chmod 600 $log_file
    cur_date=$(date +"%Y-%m-%d %H:%M:%S")
    echo "[aicpu] [$cur_date] "$1 >> $log_file
}

MULTI_DIE_POLICY_CONF="/etc/multi_die_policy.cfg"
phy_id=$1

getInstallParam() {
    local _key="$1"
    local _file="$2"
    local _param

    install_info_key_array=(
        "Driver_Install_Type"
        "UserName"
        "UserGroup"
        "Driver_Install_Path_Param"
        "Driver_Install_Mode"
        "Driver_Install_For_All"
    )

    if [ ! -f "${_file}" ]; then
        echo "Error: Config file '${_file}' not found." >&2
        exit 1
    fi
    for key_param in "${install_info_key_array[@]}"; do
        if [ "${key_param}" == "${_key}" ]; then
            _param=$(grep -E "^${_key}=" "${_file}" | cut -d'=' -f2-)
            break
        fi
    done
    echo "${_param}"
}
UserName=$(getInstallParam "UserName" "${installInfo}")
UserGroup=$(getInstallParam "UserGroup" "${installInfo}")
# read Driver_Install_Path_Param from installInfo
Driver_Install_Path_Param=$(getInstallParam "Driver_Install_Path_Param" "${installInfo}")

targetdir="${Driver_Install_Path_Param}"
targetdir="${targetdir%*/}"
username="$UserName"
usergroup="$UserGroup"
if [ x"$username" = x"" ]; then
    username=HwHiAiUser
    usergroup=HwHiAiUser
fi
if [ -f "${Driver_Install_Path_Param}"/driver/script/specific_func.inc ];then
    . "${Driver_Install_Path_Param}"/driver/script/specific_func.inc
fi

function check_conf_path_and_phy_id()
{
    if [ -L "$MULTI_DIE_POLICY_CONF" ]; then
        log "MULTI_DIE_POLICY_CONF path is soft link, this has security risk, not take effect."
        return 1
    fi

    local user_id=$(stat -c %u ${MULTI_DIE_POLICY_CONF})
    local group_id=$(stat -c %g ${MULTI_DIE_POLICY_CONF})
    
    if [[ $(lspci | grep "d803") != "" ]]; then
        ChipType="910A3"
    else
        log "This device does not support multi_die_policy-config command."
        return 1
    fi

    log "The $ChipType chip check is ok."

    if [ ! -n "${user_id}" ] || [ ! -n "${group_id}" ]; then
        log "user or group not exist, this has security risk, not take effect."
        return 1
    fi

    if [ ${user_id} != "0" ] || [ ${group_id} != "0" ]; then
        log "The owner is not root, this has security risk, not take effect."
        return 1
    fi

    if [[ !"$phy_id" =~ ^|0-9|+$ ]];then
        log "The phy_id is not number."
        return 1
    fi

    return 0
}

function get_pci_info() {
    local bdf="" bdfs=() i=0

    dev_nums=0
    for bdf in $(ls /sys/bus/pci/devices/)
    do
        cat /sys/bus/pci/devices/${bdf}/vendor 2>/dev/null | grep -Ewq "${vendor_bdf}" || continue
        cat /sys/bus/pci/devices/${bdf}/device 2>/dev/null | grep -Ewq "${device_bdf}" || continue
        [ -e /sys/bus/pci/devices/${bdf}/physfn ] && continue
        # 0x0110: it means that the chip is recognized as 1 on the OS PCI bus but 2 on the device management driver.
        cat /sys/bus/pci/devices/${bdf}/subsystem_device 2>/dev/null | grep -wq "0x0110" && dev_nums=$(expr ${dev_nums} + 1)
        dev_nums=$(expr ${dev_nums} + 1)
        # to get all bdfs
        bdfs[${i}]="${bdf}"
        i=$(expr ${i} + 1)
    done
    log "multi_die_policy_recover [${phy_id}]dev_nums=[${dev_nums}] and bdfs=[${bdfs[*]}]"

    return 0
}

function is_device_startup()
{
    local drv_upgrade_tool="${Driver_Install_Path_Param}/driver/tools/upgrade-tool"
    local davinci_ok_count

    [ -e /dev/davinci${phy_id} ] || { log "[${phy_id}] /dev/davinci${phy_id} not exist.";return 1;}

    get_pci_info
    davinci_ok_count=$({ timeout 8s "${drv_upgrade_tool}" --device_index -1 --boot_status 2>/dev/null;}|grep "boot status:16"|wc -l)
    if [ ${dev_nums} -ne ${davinci_ok_count} ]; then
        log "multi_die_policy_recover [${phy_id}]wait device start: ${dev_nums} not equal ${davinci_ok_count}."
        return 1
    fi

    log "multi_die_policy_recover [${phy_id}]wait device start done, device count: ${dev_nums}."
    return 0
}

function wait_for_single_device_ready()
{
    local drv_upgrade_tool="${Driver_Install_Path_Param}/driver/tools/upgrade-tool"
    local i=0 max=32

    if [ ! -f "${drv_upgrade_tool}" ]; then
        log "multi_die_policy_recover.sh [${phy_id}]The [${drv_upgrade_tool}] doesn't exist and skip here."
        return 0
    fi

    # it will wait 5*32=160s for all devices booting into OS.
    # the wait-time is same as firmware-upgrade.
    for i in $(seq 1 ${max})
    do
        # if first times sleep 5s here, it will get reliable dev_nums.
        sleep 5
        log "multi_die_policy_recover [${phy_id}]It is [$i] times for wait_for_single_device_ready."
        if is_device_startup; then
            log "[${phy_id}]wait_for_single_device_ready success."
            return 0
        fi
    done

    log "multi_die_policy_recover [${phy_id}]wait_for_single_device_ready timed out."
    return 1
}

function wait_device_ready()
{
    local dev=$1
    local timeout=$2

    local counter=0
    while [ ${counter} -lt $timeout ]
    do
        counter=$(($counter+1))
        manager_user=$(ls -l "$dev" | awk '{print $3}')
        manager_group=$(ls -l "$dev" | awk '{print $4}')
        if [ x"$username" == x"$manager_user" ] && [ x"$usergroup" == x"$manager_group" ];then
            break
        else
            log "dev $dev $counter times username [${username}] manager_user [${manager_user}] mismatch"
            sleep 5
        fi
    done
    manager_user=$(ls -l "$dev" | awk '{print $3}')
    manager_group=$(ls -l "$dev" | awk '{print $4}')
    if [ x"$username" != x"$manager_user" ];then
        log "dev $dev username [${username}] manager_user [${manager_user}] mismatch, exit"
        return 1
    fi

    if [ x"$usergroup" != x"$manager_group" ];then
        log "dev $dev usergroup [${usergroup}] manager_group [${manager_group}] mismatch, exit"
        return 1
    fi

    return 0
}

function check_config_mode()
{
    while IFS= read -r cfg_line; do
        if [ "$cfg_line" == "multi-die-policy-recover:enable" ]; then
            mode=1
            return 0
        fi
        if [ "$cfg_line" == "multi-die-policy-recover:disable" ]; then
            mode=0
            return 0
        fi
    done < "${MULTI_DIE_POLICY_CONF}"
    log "Warning: error start line or mode, The multi-die-policy recover task will not be executed."
    return 0
}

function cfg_check_before_recover()
{
    local cfg_line=$1
    local policy_value=""

    if [[ ! $cfg_line =~ $CmdLineCheck ]]; then
        log "The multi-die-policy configuration file was modified unexpectedly, please check it!"
        return 1
    fi
    # 命令行格式：npu-smi info -t multi-die-policy -d 0
    policy_value=`echo ${cfg_line} | awk -F ' ' '{print$6}'`

    if [[ ! "$policy_value" =~ ^[0-1]$ ]]; then
        return 1
    fi
    echo "npu-smi set -t multi-die-policy -d ${policy_value}"
    return 0
}

function config_recover()
{
    local ret
    local cmd_info=""
    local card_id_cur=""
    local chip_id_cur=""
    local start=0
    local end=0
    local max_retries=60 # 定义最大重试次数
    local retry_interval=1  # 每次重试间隔 1 秒
    local retry_count=0 # 初始化计数器

    while [ -z "$card_id_cur" ] || [ -z "$chip_id_cur" ]; do
        # 检查是否达到最大重试次数
        if [ $retry_count -ge $max_retries ]; then
            log "Error: Failed to get card_id_cur or chip_id_cur for phy_id ${phy_id} after ${max_retries} retries."
            break  # 超出最大重试次数，退出 while 循环
        fi

        # 尝试获取 card_id_cur 和 chip_id_cur
        card_id_cur=$(/usr/local/sbin/npu-smi info -t phyid-remap -p ${phy_id} | grep "NPU ID" | awk -F ':' '{print $2}' | xargs)
        chip_id_cur=$(/usr/local/sbin/npu-smi info -t phyid-remap -p ${phy_id} | grep "Chip ID" | awk -F ':' '{print $2}' | xargs)
        # 如果仍然为空，记录警告并等待一段时间后重试
        if [ -z "$card_id_cur" ]; then
            log "Warning: card_id_cur is empty for phy_id ${phy_id}. Retrying... (Attempt ${retry_count}/${max_retries})"
            sleep $retry_interval
        fi

        # 增加重试计数器
        retry_count=$((retry_count + 1))
    done

    while IFS= read -r cfg_line; do
        if [ "$cfg_line" == "[multi-die-policy-config start]" ]; then
            start=1
            continue
        fi
        if [ "$cfg_line" == "[multi-die-policy-config end]" ]; then
            end=1
            break
        fi
        if [ ${start} -eq 1 ] && [ ${end} -eq 0 ]; then
            if [ -n "$cfg_line" ]; then
                cmd_info=$(cfg_check_before_recover "$cfg_line")
                ret=$?
                if [ $ret -ne 0 ]; then
                    continue
                fi
                wait_device_ready /dev/davinci${phy_id} 12
                ret=$?
                if [ $ret -ne 0 ];then
                    log "wait_device_ready /dev/davinci${phy_id} failed."
                    continue
                fi
                # device侧tsd任务启动比较慢，失败情况，增加重试
                for ((j = 0; j <= 4; j++))
                do
                    echo y | /usr/local/sbin/${cmd_info}
                    ret=0
                    if [ $ret -eq 0 ];then
                        log "$j times phyid ${phy_id} cmd ${cmd_info} exec result is $ret"
                        break
                    fi
                    log "$j times phyid ${phy_id} cmd ${cmd_info} exec err result is $ret"
                    sleep 10
                done
            fi
        fi
    done < "${MULTI_DIE_POLICY_CONF}"
    if [ ${start} -ne 1 ]; then
        log "Warning: error start line or mode, This task will not be executed."
    fi
}

if [ ! -f "$MULTI_DIE_POLICY_CONF" ]; then
    log "MULTI_DIE_POLICY_CONF path is not exist, restore to default, exit."
    exit 0
fi

check_conf_path_and_phy_id
ret=$?
if [ $ret -ne 0 ];then
    log "check_conf_path failed. ret is $ret"
    exit 1
fi

wait_device_ready /dev/davinci_manager 37
ret=$?
if [ $ret -ne 0 ];then
    log "wait_device_ready /dev/davinci_manager failed."
    exit 1
fi

check_config_mode
if [ $mode -eq -1 ]; then
    exit 1
fi
if [ $mode -eq 1 ]; then
    wait_for_single_device_ready
    config_recover
fi