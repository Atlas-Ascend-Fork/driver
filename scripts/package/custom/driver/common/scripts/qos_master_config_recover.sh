#!/bin/bash
# ------------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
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
CmdLineCheck='^npu-smi +set +-t +qos-master-config +-i +([0-9]|[1-5][0-9]|6[0-3]) +-c +[0-1] +-s +([1234567]|1[023]) +([0-9]|[1-9][0-9]|1[0-1][0-9]|12[0-7]) +([0-7]) +0x[0-9A-Fa-f]{1,16} +0x[0-9A-Fa-f]{1,16} +0x[0-9A-Fa-f]{1,16} +0x[0-9A-Fa-f]{1,16} +([02])$'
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

QOS_MASTER_CONF="/etc/qos_master.cfg"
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

function check_conf_path_and_phy_id()
{
    if [ -L "$QOS_MASTER_CONF" ]; then
        log "QOS_MASTER_CONF path is soft link, this has security risk, not take effect."
        return 1
    fi

    local user_id=$(stat -c %u ${QOS_MASTER_CONF})
    local group_id=$(stat -c %g ${QOS_MASTER_CONF})
    
    if lsub | grep -q "UB bus controller"; then
        ChipType="950"
        CmdLineCheck='^npu-smi +set +-t +qos-master-config +-i +([0-9]|[1-5][0-9]|6[0-3]) +-s +([1234567]|1[023]) +([0-9]|[1-9][0-9]|1[0-1][0-9]|12[0-7]) +([0-7]) +0x[0-9A-Fa-f]{1,16} +0x[0-9A-Fa-f]{1,16} +0x[0-9A-Fa-f]{1,16} +0x[0-9A-Fa-f]{1,16} +([02])$'
    elif [[ $(lspci | grep "d803") != "" ]]; then
        ChipType="910A3"
    else
        log "This device does not support qos-master-config command."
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

    if [[ ! "$phy_id" =~ ^[0-9]+$ ]];then
        log "The phy_id is not number."
        return 1
    fi

    return 0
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

function cfg_check_before_recover()
{
    local cfg_line=$1
    local card_id_cur=$2
    local chip_id_cur=$3
    local qos_master_card_id=''
    local qos_master_chip_id=''
    local qos_master_master_id=''
    local qos_master_mpamid=''
    local qos_master_qos=''
    local qos_master_bitmap_0=''
    local qos_master_bitmap_1=''
    local qos_master_bitmap_2=''
    local qos_master_bitmap_3=''    
    local qos_master_mode=''

    if [[ ! $cfg_line =~ $CmdLineCheck ]]; then
        log "The qos-master configuration file was modified unexpectedly, please check it!"
        return 1
    fi
    # 命令行格式：npu-smi info -t qos-master-config -i 0 -c 0 -s master_id mpamid qos bitmap0 bitmap1 bitmap2 bitmap3 mode
    qos_master_card_id=`echo ${cfg_line} | awk -F ' ' '{print $6}'`
    if [ "$ChipType" == "950" ]; then
    qos_master_master_id=`echo ${cfg_line} | awk -F ' ' '{print $8}'`
    qos_master_mpamid=`echo ${cfg_line} | awk -F ' ' '{print $9}'`
    qos_master_qos=`echo ${cfg_line} | awk -F ' ' '{print $10}'`
    qos_master_bitmap_0=`echo ${cfg_line} | awk -F ' ' '{print $11}'`
    qos_master_bitmap_1=`echo ${cfg_line} | awk -F ' ' '{print $12}'`
    qos_master_bitmap_2=`echo ${cfg_line} | awk -F ' ' '{print $13}'`
    qos_master_bitmap_3=`echo ${cfg_line} | awk -F ' ' '{print $14}'`
    qos_master_mode=`echo ${cfg_line} | awk -F ' ' '{print $15}'`

        if [ "$qos_master_card_id" -ne "$card_id_cur" ]; then
            return 1
        fi
        printf 'npu-smi set -t qos-master-config -i %s -s %s %s %s %s %s %s %s %s\n' \
            "${qos_master_card_id}" \
            "${qos_master_master_id}" \
            "${qos_master_mpamid}" \
            "${qos_master_qos}" \
            "${qos_master_bitmap_0}" \
            "${qos_master_bitmap_1}" \
            "${qos_master_bitmap_2}" \
            "${qos_master_bitmap_3}" \
            "${qos_master_mode}"
        return 0
    else
        qos_master_chip_id=`echo ${cfg_line} | awk -F ' ' '{print $8}'`
        qos_master_master_id=`echo ${cfg_line} | awk -F ' ' '{print $10}'`
        qos_master_mpamid=`echo ${cfg_line} | awk -F ' ' '{print $11}'`
        qos_master_qos=`echo ${cfg_line} | awk -F ' ' '{print $12}'`
        qos_master_bitmap_0=`echo ${cfg_line} | awk -F ' ' '{print $13}'`
        qos_master_bitmap_1=`echo ${cfg_line} | awk -F ' ' '{print $14}'`
        qos_master_bitmap_2=`echo ${cfg_line} | awk -F ' ' '{print $15}'`
        qos_master_bitmap_3=`echo ${cfg_line} | awk -F ' ' '{print $16}'`
        qos_master_mode=`echo ${cfg_line} | awk -F ' ' '{print $17}'`

        if [ "$qos_master_card_id" -ne "$card_id_cur" ] || [ "${qos_master_chip_id}" -ne "${chip_id_cur}" ]; then
            return 1
        fi
        printf 'npu-smi set -t qos-master-config -i %s -c %s -s %s %s %s %s %s %s %s %s\n' \
            "${qos_master_card_id}" \
            "${qos_master_chip_id}" \
            "${qos_master_master_id}" \
            "${qos_master_mpamid}" \
            "${qos_master_qos}" \
            "${qos_master_bitmap_0}" \
            "${qos_master_bitmap_1}" \
            "${qos_master_bitmap_2}" \
            "${qos_master_bitmap_3}" \
            "${qos_master_mode}"
        return 0
    fi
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

    while [ -z "$card_id_cur" ] || { [ "$ChipType" != "950" ] && [ -z "$chip_id_cur" ]; }; do
        # 检查是否达到最大重试次数
        if [ $retry_count -ge $max_retries ]; then
            log "Error: Failed to get card_id_cur or chip_id_cur for phy_id ${phy_id} after ${max_retries} retries."
            break  # 超出最大重试次数，退出 while 循环
        fi

        # 尝试获取 card_id_cur 和 chip_id_cur
        card_id_cur=$(/usr/local/sbin/npu-smi info -t phyid-remap -p ${phy_id} | grep "NPU ID" | awk -F ':' '{print $2}' | xargs)
        chip_id_cur=$(/usr/local/sbin/npu-smi info -t phyid-remap -p ${phy_id} | grep "Chip ID" | awk -F ':' '{print $2}' | xargs)
        # 如果仍然为空，记录警告并等待一段时间后重试
        if [ -z "$card_id_cur" ] || { [ "$ChipType" != "950" ] && [ -z "$chip_id_cur" ]; }; then
            log "Warning: card_id_cur or chip_id_cur is empty for phy_id ${phy_id}. Retrying... (Attempt ${retry_count}/${max_retries})"
            sleep $retry_interval
        fi

        # 增加重试计数器
        retry_count=$((retry_count + 1))
    done

    while IFS= read -r cfg_line; do
        if [ "$cfg_line" == "[qos-master-config start]" ]; then
            start=1
            continue
        fi
        if [ "$cfg_line" == "[qos-master-config end]" ]; then
            end=1
            break
        fi
        if [ ${start} -eq 1 ] && [ ${end} -eq 0 ]; then
            if [ -n "$cfg_line" ]; then
                cmd_info=$(cfg_check_before_recover "$cfg_line" "$card_id_cur" "$chip_id_cur")
                ret=$?
                if [ $ret -ne 0 ]; then
                    continue
                fi
                wait_device_ready /dev/davinci${card_id_cur} 12
                ret=$?
                if [ $ret -ne 0 ];then
                    log "wait_device_ready /dev/davinci${card_id_cur} failed."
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
    done < "${QOS_MASTER_CONF}"
    if [ ${start} -ne 1 ]; then
        log "Warning: error start line or mode, This task will not be executed."
    fi
}

if [ ! -f "$QOS_MASTER_CONF" ]; then
    log "QOS_MASTER_CONF path is not exist, restore to default, exit."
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

config_recover