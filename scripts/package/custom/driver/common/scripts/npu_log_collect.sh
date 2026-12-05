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

# NPU log collect script.
# Copyright (c) Huawei Technologies Co., Ltd. 2022-2022. All rights reserved.

ORIGINAL_ARGS=("$@")
SCRIPT_START_TS=$(date +%s)
COLLECT_START_TS=0
CURRENT_DIR="$(pwd)"
OUTPUT_DIR="$(pwd)"
START_TIME=$(date +"%Y-%m-%d %H:%M:%S")
DIR_DATE=$(echo "$START_TIME" | tr -cd "[0-9]")
COLLECT_FOLDER="npu_log_collect_${DIR_DATE}"
COLLECT_SCRIPTS_RUNNING_LOG="collect_scripts_running_log"
LOG_COLLECT_DIR="${OUTPUT_DIR}/${COLLECT_FOLDER}"
LOG_COLLECT_RUNING_INFO="${LOG_COLLECT_DIR}/${COLLECT_SCRIPTS_RUNNING_LOG}"
COLLECT_MODE="default"
Driver_Install_Path_Param=$(awk -F '=' '/Driver_Install_Path_Param/ {print $2}' /etc/ascend_install.info)

dev_list=$(npu-smi info -l | grep "NPU ID" | awk -F ":" '{ print $2 }')
card_cnt=0

all_pci_dev_types="d100|d500|d801|d802|d803|d806"
allow_mcu_type="d100|d500|d801|d802|d803"
allow_ao_type="d806|ub"
allow_lingqu_type="d803"

dev_type=""
docker_flag=""
MCU_LOG_MODE=true
AO_LOG_MODE=true
init_product_info()
{
    # 检查是否pci设备
    for tmp_dev_type in $(lspci | grep -Eo "$all_pci_dev_types" | sort -u); do
        if [[ $(lspci | grep -E "$tmp_dev_type" | wc -l) -gt 0 ]]; then
            dev_type="$tmp_dev_type"
            card_cnt=$(lspci | grep -E "$tmp_dev_type" | wc -l)
            break
        fi
    done

    # 若不是pci设备，检查是否ub设备
    if [[ -z "${dev_type}" ]]; then
        if lsub 2>/dev/null | grep -q "UB bus controller"; then
            dev_type="ub"
            card_cnt=$(awk 'NR==1 {for(i=1;i<=NF;i++) if($i=="dev_num") print $(i+1)}' /proc/uda/namespace_node)
        fi
    fi
}

check_environment()
{
    echo "-----------environment information---------------" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
    # 检查是否容器环境
    if cat /proc/self/cgroup | grep "docker" > /dev/null 2>&1 || [[ -f "/.dockerenv" ]]; then
        local cap_eff=$(grep CapEff /proc/self/status | awk '{print $2}')
        local seccomp_mode=$(grep '^Seccomp:' /proc/self/status | awk '{print $2}')
        if [[ "$cap_eff" =~ ^0+[13]f{9,}$ ]] && [[ "$seccomp_mode" == "0" ]]; then
            docker_flag="--docker"
            green_echo "The system is running on privileged docker"
            return 0
        else
            red_echo "Error: regular docker does not support, please run $(basename $0) on physical machine, virtual machine, or privileged docker"
            exit 1
        fi
    fi

    if ! command -v dmidecode &>/dev/null; then
        green_echo "No dmidecode tool! Cannot check physical or virtual machine"
        return 0
    fi

    # 检查是否虚拟机环境
    local virt_result=$(/usr/bin/systemd-detect-virt 2>/dev/null)
    if dmidecode -t system | grep -E "Manufacturer: QEMU|Manufacturer: qemu|xen|Xen|VMware|OpenStack|KVM Virtual Machine" &>/dev/null || \
        [[ "$virt_result" != "none" ]]; then
        green_echo "The system is running on virtual machine"
    else
        green_echo "The system is running on physical machine"
    fi
}

usage()
{
    echo "Usage: $(basename $0)"
    echo "  or   $(basename $0) [OPTION]"
    echo "Example:"
    echo "$(basename $0)                    Collect the default content."
    echo "$(basename $0) -p /home/tmp       Specify a path to store the generated content."
    echo "$(basename $0) --off host_info     Disable host os info."
if [[ "${dev_type}" =~ ^(${allow_mcu_type})$ ]]; then
    echo "$(basename $0) -m                 Collect the mcu logs."
fi
if [[ "${dev_type}" =~ ^(${allow_ao_type})$ ]]; then
    echo "$(basename $0) -o                 Collect the ao logs."
fi
    echo "$(basename $0) -l                 Collect the link_down logs."
    echo "$(basename $0) -f                 Collect the full logs."
    echo "Options:"
    echo "    -h, --help        Help."
    echo "    -p, --path        Specify a path to store the generated content. If the path is inexistent, this tool will create the directory."
    echo "    --off             Disable collecting specified content."
    echo "                      <host_info>: disable collecting host os info, including environment info, pcie config, proc info, and so on."
    echo "                      <host_log>: disable collecting host log, including dmesg, messages, kern.log, syslog."
    echo "                      <device_log>: disable collecting device dump log."
    echo "                      <driver_info>: disable collecting driver info."
    echo "                      <install_info>: disable collecting ascend driver install info."
    echo "                      <network_info>: disable collecting ascend driver network configuration."
if [[ "${dev_type}" =~ ^(${allow_mcu_type})$ ]]; then
    echo "                      <mcu_log>: disable collecting mcu log."
fi
if [[ "${dev_type}" =~ ^(${allow_ao_type})$ ]]; then
    echo "                      <ao_log>: disable collecting ao log."
fi
}

green_echo()
{
    local what="$*"
    echo -e "\e[1;32m ${what} \e[0m"
    echo "${what}" >> "$LOG_COLLECT_RUNING_INFO"
}

red_echo()
{
    local what="$*"
    echo -e "\e[1;31m ${what} \e[0m"
    if [[ -d "$LOG_COLLECT_DIR" ]]; then
        rm -rf "$LOG_COLLECT_DIR"
    fi
}

start_echo()
{
    COLLECT_START_TS=$(date +%s)
    local what="$(date) $(basename "$0"): ${FUNCNAME[1]} start"
    echo "-------------------------------------------------" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
    echo -e "\e[1;32m ${what} \e[0m"
    echo "${what}" >> "$LOG_COLLECT_RUNING_INFO"
}

end_echo ()
{
    local end_ts=$(date +%s)
    local cost_time=$((end_ts - $1))
    local cost_mins=$((cost_time / 60))
    local cost_secs=$((cost_time % 60))
    local what="$(date) $(basename "$0"): ${FUNCNAME[1]} end (Cost: ${cost_mins}m ${cost_secs}s)"

    echo -e "\e[1;32m ${what} \e[0m"
    echo "${what}" >> "$LOG_COLLECT_RUNING_INFO"
    echo "-------------------------------------------------" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
}

conflict_check() {
    local pid=$$
    local getpid=$(pgrep -f "npu_log_collect.sh|ascend_bug_report.sh")

    for loop in $getpid; do
        # 排除当前脚本自身的进程
        if [[ "$loop" == "$pid" ]]; then
            continue
        fi
        local cmd_line
        cmd_line=$(cat /proc/$loop/cmdline 2>/dev/null | tr '\0' ' ')
        # 排除通容器时挂载造成的影响
        if echo "$cmd_line" | grep -q "\-v /usr/local/Ascend/driver/tools/npu_log_collect.sh"; then
            continue
        fi
        if echo "$cmd_line" | grep -q "\-v /usr/local/Ascend/driver/tools/ascend_bug_report.sh"; then
            continue
        fi
        red_echo "Error: Other npu_log_collect.sh or ascend_bug_report.sh task is running (PID: $loop)."
        exit 1
    done
}

check_path_validity()
{
    local target_path="$1"

    if [[ -z "$target_path" ]]; then
        echo "Error: Path argument is empty."
        usage; exit 1
    fi

    if [[ -e "$target_path" ]] || [[ -L "$target_path" ]]; then
        if [[ ! -d "$target_path" ]]; then
            echo "Error: '$target_path' exists and is not a directory."
            usage; exit 1
        fi
    else
        if ! mkdir -p "$target_path"; then
            echo "Error: Failed to create directory '$target_path'."
            usage; exit 1
        fi
    fi
}


parse_args()
{
    while [[ $# -gt 0 ]]; do
        case "$1" in
            -p | --path)
                check_path_validity "$2"
                if [[ "$2" == /* ]]; then
                    OUTPUT_DIR="$2"
                else
                    OUTPUT_DIR="$(pwd)/$2"
                fi
                shift
                ;;
            --off )
                 # 定义包含目标元素的数组（可直接扩展/修改元素）
                VALID_ARGS=("mcu_log" "ao_log" "host_info" "host_log" "device_log" "driver_info" "install_info" "network_info")
 
                # 检查第二个参数是否为空
                if [[ -z "$2" ]]; then
                    usage
                    exit 1
                elif [[ "$2" = "mcu_log" ]]; then
                    MCU_LOG_MODE=false
                elif [[ "$2" = "ao_log" ]]; then
                    AO_LOG_MODE=false
                fi

                # 标记是否匹配到合法参数（0=未匹配，1=匹配）
                MATCH_FLAG=0

                # 遍历数组，对比第二个入参和数组元素
                for arg in "${VALID_ARGS[@]}"; do
                    if [[ "$2" = "$arg" ]]; then
                        MATCH_FLAG=1  # 匹配到合法参数，置为1
                        break         # 匹配成功后退出循环，提升效率
                    fi
                done

                # 非法参数处理
                if [[ $MATCH_FLAG -eq 0 ]]; then
                    echo "The second argument is illegal."
                    usage
                    exit 1
                fi
                shift
                ;;
            -m | --mcu)
                if [[ ! "${dev_type}" =~ ^(${allow_mcu_type})$ ]]; then
                    red_echo "Error: ${dev_type} does not support MCU log collection."
                    exit 1
                fi
                COLLECT_MODE="mcu"
                ;;
            -o | --ao)
                if [[ ! "${dev_type}" =~ ^(${allow_ao_type})$ ]]; then
                    red_echo "Error: ${dev_type} does not support ao log collection."
                    exit 1
                fi
                COLLECT_MODE="ao"
                ;;
            -l | --linkdown)
                COLLECT_MODE="linkdown"
                ;;
            -f | --full)
                COLLECT_MODE="full"
                ;;
            -h | --help)
                usage; exit 0
                ;;
            *)
                usage; exit 1
                ;;
        esac
        shift
    done
}

create_log_collect_dir()
{
    LOG_COLLECT_DIR="$OUTPUT_DIR/$COLLECT_FOLDER"
    if [[ ! -d "$LOG_COLLECT_DIR" ]]; then
        if ! mkdir -p "$LOG_COLLECT_DIR"; then
            echo "Error: Create log collect directory failed. Please check." 
            exit 1
        fi
    fi
    LOG_COLLECT_RUNING_INFO="$LOG_COLLECT_DIR/$COLLECT_SCRIPTS_RUNNING_LOG"
}

collect_ascend_bug_log()
{
    start_echo
    local filtered_args=()
    for arg in "${ORIGINAL_ARGS[@]}"; do
        case "$arg" in
            -f|--full)
                continue
                ;;
        esac
        filtered_args+=("$arg")
    done
    $Driver_Install_Path_Param/driver/tools/ascend_bug_report.sh "${filtered_args[@]}"
    mv "$OUTPUT_DIR"/ascend_log_* "$LOG_COLLECT_DIR/"
    end_echo "$COLLECT_START_TS"
}

collect_nputools_run_log()
{
    start_echo
    mkdir -p "$LOG_COLLECT_DIR/nputools_log/root"
    cp "/var/log/nputools_LOG_ERR.log"* "$LOG_COLLECT_DIR/nputools_log/root" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
    cp "/var/log/nputools_LOG_INFO.log"* "$LOG_COLLECT_DIR/nputools_log/root" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
    cp "/var/log/nputools_LOG_OP.log"* "$LOG_COLLECT_DIR/nputools_log/root" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
    user_name_list=$(dir /home)
    for user_name in $user_name_list
    do
        if [[ ! -d "/home/$user_name/var/log" ]]; then
            continue
        else
            mkdir -p "$LOG_COLLECT_DIR/nputools_log/$user_name"
            cp "/home/$user_name/var/log/nputools_LOG_ERR.log"* "$LOG_COLLECT_DIR/nputools_log/$user_name" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
            cp "/home/$user_name/var/log/nputools_LOG_INFO.log"* "$LOG_COLLECT_DIR/nputools_log/$user_name" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
            cp "/home/$user_name/var/log/nputools_LOG_OP.log"* "$LOG_COLLECT_DIR/nputools_log/$user_name" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
        fi
    done
    end_echo "$COLLECT_START_TS"
}

collect_npu_info_log_v2()
{
    local j=0
    for dev_id in $dev_list
    do
        echo "########### collect npu id $dev_id product info ###########" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
        echo "npu-smi info -t product -i $dev_id" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
        timeout 10s npu-smi info -t product -i "$dev_id" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log" 2>> "$LOG_COLLECT_RUNING_INFO"

        if [[ $j -lt $card_cnt ]]; then
            echo "############ collect npu id $dev_id board info ############" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
            echo "npu-smi info -t board -i $dev_id" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
            timeout 10s npu-smi info -t board -i "$dev_id" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log" 2>> "$LOG_COLLECT_RUNING_INFO"

            echo "########### collect npu id $dev_id health info #############" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
            echo "npu-smi info -t health -i $dev_id" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
            timeout 10s npu-smi info -t health -i "$dev_id" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log" 2>> "$LOG_COLLECT_RUNING_INFO"

            echo "########### collect npu id $dev_id ecc info #############" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
            echo "npu-smi info -t ecc -i $dev_id" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
            timeout 10s npu-smi info -t ecc -i "$dev_id" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log" 2>> "$LOG_COLLECT_RUNING_INFO"
        else
            break
        fi

        ((j++))
    done
}

collect_npu_info_log_v1()
{
    local chip_list=$(npu-smi info -l | grep "Chip Count" | awk -F ":" '{ print $2 }')

    OLD_IFS="$IFS"
    IFS=" "
    chip_count_list=($chip_list)
    IFS="$OLD_IFS"
    local j=0
    for dev_id in $dev_list
    do
        echo "########### collect npu id $dev_id product info ###########" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
        echo "npu-smi info -t product -i $dev_id -c 0 1" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
        timeout 10s npu-smi info -t product -i "$dev_id" -c 0 >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log" 2>> "$LOG_COLLECT_RUNING_INFO"

        echo "############ collect npu id $dev_id board info ############" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
        echo "npu-smi info -t board -i $dev_id" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
        timeout 10s npu-smi info -t board -i "$dev_id" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log" 2>> "$LOG_COLLECT_RUNING_INFO"

        for ((i=0;i<${chip_count_list[j]};i++))
        do
            if [[ $j -lt $card_cnt ]]; then
                echo "############ collect npu id $dev_id chip id $i board info ############" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
                echo "npu-smi info -t board -i $dev_id -c $i" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
                timeout 10s npu-smi info -t board -i "$dev_id" -c "$i" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log" 2>> "$LOG_COLLECT_RUNING_INFO"

                echo "########### collect npu id $dev_id chip id $i health info #############" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
                echo "npu-smi info -t health -i $dev_id -c $i" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
                timeout 10s npu-smi info -t health -i "$dev_id" -c "$i" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log" 2>> "$LOG_COLLECT_RUNING_INFO"

                echo "########### collect npu id $dev_id chip id $i ecc info #############" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
                echo "npu-smi info -t ecc -i $dev_id -c $i" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
                timeout 10s npu-smi info -t ecc -i "$dev_id" -c "$i" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log" 2>> "$LOG_COLLECT_RUNING_INFO"

                echo "########### collect npu id $dev_id chip id $i hccs info #############" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
                echo "npu-smi info -t hccs -i $dev_id -c $i" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
                timeout 10s npu-smi info -t hccs -i "$dev_id" -c "$i" >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log" 2>> "$LOG_COLLECT_RUNING_INFO"
            else
                break
            fi
        done
        ((j++))
    done
}

collect_npu_info_log()
{
    start_echo

    mkdir -p "$LOG_COLLECT_DIR/npu_info_log"
    touch "$LOG_COLLECT_DIR/npu_info_log/card_info.log"
    timeout 10s npu-smi info >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log" 2>> "$LOG_COLLECT_RUNING_INFO"
    timeout 10s npu-smi info -l >> "$LOG_COLLECT_DIR/npu_info_log/card_info.log" 2>> "$LOG_COLLECT_RUNING_INFO"

    if [[ "${dev_type}" =~ ^(d806|ub)$ ]]; then
        collect_npu_info_log_v2
    else
        collect_npu_info_log_v1
    fi
    end_echo "$COLLECT_START_TS"
}

collect_mcu_log()
{
    start_echo
    if [[ -d "/run/mcu_log" ]]; then
        rm -f /run/mcu_log/error_log*.log /run/mcu_log/maintaince_log*.log /run/mcu_log/operate_log*.log >> "$LOG_COLLECT_RUNING_INFO" 2>&1
    fi

    for dev_id in $dev_list
    do
        (
            npu-smi set -t collect-log -i "$dev_id" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
            mkdir -p "$LOG_COLLECT_DIR/mcu_log/card_${dev_id}_mcu_log"
            cp -f /run/mcu_log/error_log_${dev_id}_*.log /run/mcu_log/maintaince_log_${dev_id}_*.log /run/mcu_log/operate_log_${dev_id}_*.log "$LOG_COLLECT_DIR/mcu_log/card_${dev_id}_mcu_log/" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
        ) &
    done
    wait
    end_echo "$COLLECT_START_TS"
}

collect_ao_log()
{
    start_echo

    mkdir -p "${LOG_COLLECT_DIR}/ao_log"
    cd "${LOG_COLLECT_DIR}/ao_log" || return
    mkdir -p msnpureport_report_-t_7 && cd msnpureport_report_-t_7
    msnpureport report -t 7 $docker_flag >> "${LOG_COLLECT_DIR}/ao_log/npureportlog.log"
    cd ..
    mkdir -p msnpureport_report_-t_8 && cd msnpureport_report_-t_8
    msnpureport report -t 8 $docker_flag >> "${LOG_COLLECT_DIR}/ao_log/npureportlog.log"
    cd ..
    mkdir -p msnpureport_report_-t_9 && cd msnpureport_report_-t_9
    msnpureport report -t 9 $docker_flag >> "${LOG_COLLECT_DIR}/ao_log/npureportlog.log"
    cd "$CURRENT_DIR"

    end_echo "$COLLECT_START_TS"
}

collect_lingqu_log()
{
    start_echo
    mkdir -p "$LOG_COLLECT_DIR/lingqu/root"
    cp -f /var/log/lqdcmitools* "$LOG_COLLECT_DIR/lingqu/root" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
    cp -f /var/log/lingqu/* "$LOG_COLLECT_DIR/lingqu/root" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
    user_name_list=$(dir /home)
    for user_name in ${user_name_list[@]}
    do
        if [[ ! -d "/home/${user_name}/var/log" ]]
        then
            continue
        else
            mkdir -p "$LOG_COLLECT_DIR/lingqu/${user_name}"
            cp /home/${user_name}/var/log/lqdcmitools_LOG_* "$LOG_COLLECT_DIR/lingqu/${user_name}" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
        fi
    done
    end_echo "$COLLECT_START_TS"
}

get_version_info()
{
    start_echo
    local FILE_VERSION_LOG="${LOG_COLLECT_DIR}/version_info.log"

    echo "--------------- cat drvier version.info ---------------" >> "${FILE_VERSION_LOG}"
    if command -v npu-smi > /dev/null 2>&1; then
        timeout 20s npu-smi info >> "${FILE_VERSION_LOG}"
    else
        echo "npu-smi not found" >> "${FILE_VERSION_LOG}"
    fi
    if [[ -f "${Driver_Install_Path_Param}/driver/tools/upgrade-tool" ]]; then
        timeout 20s "${Driver_Install_Path_Param}/driver/tools/upgrade-tool" --device_index -1 --system_version >> "${FILE_VERSION_LOG}"
    fi

    echo "--------------- firmware version ---------------" >> "${FILE_VERSION_LOG}"
    if [[ -f "${Driver_Install_Path_Param}/driver/tools/upgrade-tool" ]]; then
        timeout 20s "${Driver_Install_Path_Param}/driver/tools/upgrade-tool" --device_index -1 --component -1 --version >> "${FILE_VERSION_LOG}"
    fi

    if [[ "${dev_type}" =~ ^(${all_pci_dev_types})$ ]]; then
        bdf_list=$(lspci | grep -E "$all_pci_dev_types" | awk '{print $1}')
        for bdf in $bdf_list ;do lspci -vvvs "$bdf" -xxx 2>/dev/null | grep 4e0 >> "${FILE_VERSION_LOG}";done
        for bdf in $bdf_list ;do lspci -vvvs "$bdf" -xxxx 2>/dev/null | grep 300 >> "${FILE_VERSION_LOG}"; lspci -vvvs "$bdf" -xxxx 2>/dev/null | grep 320 >> "${FILE_VERSION_LOG}"; lspci -vvvs "$bdf" -xxxx 2>/dev/null | grep 450 >> "${FILE_VERSION_LOG}";done
        lspci | grep -E "$all_pci_dev_types"  | awk '{print $1}' | xargs -i lspci -xxxx -s {} | grep 300 >> "${FILE_VERSION_LOG}"
        lspci | grep -E "$all_pci_dev_types"  | awk '{print $1}' | xargs -i lspci -xxxx -s {} | grep 320 >> "${FILE_VERSION_LOG}"
        lspci | grep -E "$all_pci_dev_types"  | awk '{print $1}' | xargs -i lspci -xxxx -s {} | grep 450 >> "${FILE_VERSION_LOG}"
    fi

    if [[ "${dev_type}" =~ ^(${allow_mcu_type})$ ]]; then
        echo "--------------- cat mcu version ---------------" >> "${FILE_VERSION_LOG}"
        for id in $(seq 0 $((card_cnt-1))) ;do echo "====$id====" >> "${FILE_VERSION_LOG}"; npu-smi upgrade -b mcu -i "$id" >> "${FILE_VERSION_LOG}"; done
    fi

    echo "--------------- cat vrd version ---------------" >> "${FILE_VERSION_LOG}"
	for id in $(seq 0 $((card_cnt-1))) ;do echo "====$id====" >> "${FILE_VERSION_LOG}"; npu-smi upgrade -b vrd -i "$id" >> "${FILE_VERSION_LOG}"; done
    end_echo "$COLLECT_START_TS"
}

get_pcie_log()
{
    start_echo
    local FILE_PCIE_LOG="$LOG_COLLECT_DIR/pcie_info.log"
    date >> "${FILE_PCIE_LOG}"
    echo "--------------- lspci ---------------" 		>> "${FILE_PCIE_LOG}"
	lspci | grep -E "$all_pci_dev_types" 				>> "${FILE_PCIE_LOG}"

	echo "--------------- bdf_to_devid ---------------" 					>> "${FILE_PCIE_LOG}"
	bdf_list=($(lspci | grep -E "$all_pci_dev_types" | awk '{print $1}'))
	cat /sys/bus/pci/devices/0000:${bdf_list[0]}/devdrv_sysfs_bdf_to_devid 	>> "${FILE_PCIE_LOG}" 2>&1
	bdf_list=$(lspci | grep -E "$all_pci_dev_types" | awk '{print $1}') 
    echo "--------------- firmware version ---------------" 				>> "${FILE_PCIE_LOG}"
	for bdf in $bdf_list ;do lspci -vvvs $bdf -xxx 2>/dev/null | grep 4e0;done			>> "${FILE_PCIE_LOG}"
	for bdf in $bdf_list ;do lspci -vvvs $bdf -xxxx 2>/dev/null | grep 300 >> "${FILE_PCIE_LOG}"; lspci -vvvs $bdf -xxxx 2>/dev/null | grep 320 >> "${FILE_PCIE_LOG}"; lspci -vvvs $bdf -xxxx 2>/dev/null | grep 450 >> "${FILE_PCIE_LOG}";done
	lspci | grep -E "$all_pci_dev_types"  | awk '{print $1}' | xargs -i lspci -xxxx -s {} 2>/dev/null | grep 300 >> "${FILE_PCIE_LOG}"
	lspci | grep -E "$all_pci_dev_types"  | awk '{print $1}' | xargs -i lspci -xxxx -s {} 2>/dev/null | grep 320 >> "${FILE_PCIE_LOG}"
	lspci | grep -E "$all_pci_dev_types"  | awk '{print $1}' | xargs -i lspci -xxxx -s {} 2>/dev/null | grep 450 >> "${FILE_PCIE_LOG}"

	echo "--------------- LnkSta ---------------" >> "${FILE_PCIE_LOG}"
	lspci | grep -E "$all_pci_dev_types" | awk '{print $1}'|xargs -i lspci -vvvvs {} 2>/dev/null | grep -E 'LnkSta:'  >> "${FILE_PCIE_LOG}"
	
	echo "--------------- NUMA ---------------" >> "${FILE_PCIE_LOG}"
	for bdf in $bdf_list ;do echo ====$bdf====;lspci -vvvs $bdf 2>/dev/null | grep -E "Lnk|NUMA";done >> "${FILE_PCIE_LOG}"
	for bdf in $bdf_list ;do echo ====$bdf====;lspci -vvvs $bdf 2>/dev/null | grep -E "NUMA";done >> "${FILE_PCIE_LOG}"

	echo "--------------- lspci -tv ---------------" >> "${FILE_PCIE_LOG}"
	lspci -tv >> "${FILE_PCIE_LOG}"

	echo "--------------- lspci -d 19e5:xxx -k ---------------" >> "${FILE_PCIE_LOG}"
    lspci -d 19e5: -k  2>/dev/null | grep -E "$all_pci_dev_types" >> "${FILE_PCIE_LOG}"

    end_echo "$COLLECT_START_TS"
}

get_path_env()
{
    start_echo
    local LOG_FILE_PATH="${LOG_COLLECT_DIR}"
	env > $LOG_FILE_PATH/env.log
	echo "PATH=${PATH}" >> $LOG_FILE_PATH/env.log
	echo "LD_LIBRARY_PATH=${LD_LIBRARY_PATH}" >> $LOG_FILE_PATH/env.log
    end_echo "$COLLECT_START_TS"
}

get_driver_log()
{
    start_echo
    cp -rf /var/log/npu "${LOG_COLLECT_DIR}" > /dev/null 2>&1 
    cp -rf ~/ascend "${LOG_COLLECT_DIR}" > /dev/null 2>&1
    end_echo "$COLLECT_START_TS"
}

get_os_info()
{
    start_echo
    local FILE_OS_LOG=$LOG_COLLECT_DIR/OS_info.log
    echo "uname -a output:" >> "${FILE_OS_LOG}"
    uname -a >> "${FILE_OS_LOG}"
    echo "uname -r output:" >> "${FILE_OS_LOG}"
    uname -r >> "${FILE_OS_LOG}"
	cat /proc/cmdline >> "${FILE_OS_LOG}"
    hostnamectl	2>/dev/null >> "${FILE_OS_LOG}"
	for file in /etc/*release*; do
        if [[ -f "$file" ]]; then
            echo "Content of $file:" >> "${FILE_OS_LOG}"
            cat "$file" >> "${FILE_OS_LOG}" 2>> "${FILE_OS_LOG}"
        else
            echo "File $file not found." >> "${FILE_OS_LOG}"
        fi
    done
    for file in /etc/*version*; do
        if [[ -f "$file" ]]; then
            echo "Content of $file:" >> "${FILE_OS_LOG}"
            cat "$file" >> "${FILE_OS_LOG}" 2>> "${FILE_OS_LOG}"
        else
            echo "File $file not found." >> "${FILE_OS_LOG}"
        fi
    done
    free -g >> "${FILE_OS_LOG}"
	echo "--------------- meminfo ---------------" >> "${FILE_OS_LOG}"
	cat /proc/meminfo >> "${FILE_OS_LOG}"
	free -h >> "${FILE_OS_LOG}"
    if command -v dmidecode &> /dev/null; then
        echo "--------------- dmidecode ---------------" >> "${FILE_OS_LOG}"
        dmidecode -t slot >> "${FILE_OS_LOG}"
    fi
	echo "--------------- ps -ef ---------------" >> "${FILE_OS_LOG}"
	ps -ef >> "${FILE_OS_LOG}"
	echo "--------------- ls -l /boot ---------------" >> "${FILE_OS_LOG}"
    if [ -d /boot ]; then
        ls -l /boot >> "${FILE_OS_LOG}"
    fi
	echo "--------------- cpuinfo ---------------" >> "${FILE_OS_LOG}"
	cat /proc/cpuinfo >> "${FILE_OS_LOG}"
	echo "--------------- interrupts ---------------" >> "${FILE_OS_LOG}"
	cat /proc/interrupts >> "${FILE_OS_LOG}"
    echo "--------------- cmdline ---------------" >> "${FILE_OS_LOG}"
	cat /proc/cmdline >> "${FILE_OS_LOG}"
	echo "--------------- last reboot ---------------" >> "${FILE_OS_LOG}"
	last reboot >> "${FILE_OS_LOG}"
    if command -v lsmod &> /dev/null; then
        echo "--------------- lsmod ko info ---------------" >> "${FILE_OS_LOG}"
        lsmod >> "${FILE_OS_LOG}"
    fi

    mkdir -p $LOG_COLLECT_DIR/mod_info
    if command -v lsmod &> /dev/null; then
        lsmod > "$LOG_COLLECT_DIR/mod_info/lsmod.log"
    fi
    cp /lib/modules/$(uname -r)/modules* "$LOG_COLLECT_DIR/mod_info" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
    cp -rn /lib/modules/$(uname -r)/updates/ "$LOG_COLLECT_DIR/mod_info" >> "$LOG_COLLECT_RUNING_INFO" 2>&1
    end_echo "$COLLECT_START_TS"
}

get_qemu_log()
{
    start_echo
    cp -rf /var/log/libvirt/qemu ${LOG_COLLECT_DIR}/qemu_log >> "$LOG_COLLECT_RUNING_INFO" 2>&1
    end_echo "$COLLECT_START_TS"
}

get_device_log()
{
    start_echo
    cd $LOG_COLLECT_DIR
	msnpureport report -f $docker_flag >> "$LOG_COLLECT_RUNING_INFO" 2>&1
    for d in 0 1 2 3 4 5 6 7; do
        msnpureport -r -d $d $docker_flag >> "$LOG_COLLECT_RUNING_INFO" 2>&1
    done
    cd $CURRENT_DIR
    end_echo "$COLLECT_START_TS"
}

collect_network_log()
{
    start_echo
    $Driver_Install_Path_Param/driver/tools/ascend_bug_report.sh -l
    mv "$OUTPUT_DIR"/ascend_log_* "$LOG_COLLECT_DIR/"
    end_echo "$COLLECT_START_TS"
}

collect_default_log()
{
    collect_ascend_bug_log
    collect_nputools_run_log
    collect_npu_info_log
    if [[ "${dev_type}" =~ ^(${allow_mcu_type})$ ]]; then
        if $MCU_LOG_MODE; then
            collect_mcu_log
        fi
    fi
    if [[ "${dev_type}" =~ ^(${allow_ao_type})$ ]]; then
        if $AO_LOG_MODE; then
            collect_ao_log
        fi
    fi
    if [[ "${dev_type}" =~ ^(${allow_lingqu_type})$ ]]; then
        collect_lingqu_log
    fi
}

collect_full_log()
{
    collect_default_log
    get_version_info
    if [[ "${dev_type}" =~ ^(${all_pci_dev_types})$ ]]; then
        get_pcie_log
    fi
    get_path_env
    get_driver_log
    get_os_info
    get_qemu_log
    get_device_log
}

compress_file()
{
    local os_name=$(cat /etc/*release | grep -w 'NAME' | awk -F "=" '{ print $2 }')
    echo "compressing files into a tar package" >> "$LOG_COLLECT_RUNING_INFO"
    cd $OUTPUT_DIR
    if [[ "$os_name" == "SLES" ]]; then
        tar --format=gnu -czf "${COLLECT_FOLDER}.tar.gz" "$COLLECT_FOLDER"
    else
        tar -czf "${COLLECT_FOLDER}.tar.gz" "$COLLECT_FOLDER"
    fi
    if [[ $? -eq 0 ]]; then
        chmod 440 "${COLLECT_FOLDER}.tar.gz"
        rm -rf "$COLLECT_FOLDER"
        echo "The collected logs are stored in ${OUTPUT_DIR}/${COLLECT_FOLDER}.tar.gz"
    else
        echo "Error: Failed to create tar package. Original files preserved at ${LOG_COLLECT_DIR}"
    fi
    cd $CURRENT_DIR
}

conflict_check
init_product_info
parse_args "$@"
create_log_collect_dir
check_environment
case "$COLLECT_MODE" in
    default)  collect_default_log  ;;
    full)     collect_full_log     ;;
    mcu)      collect_mcu_log      ;;
    ao)       collect_ao_log       ;;
    linkdown) collect_network_log  ;;
esac
end_echo "$SCRIPT_START_TS"
compress_file