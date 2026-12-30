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

COLLECT_START_TS=0
TOP_DIR=$(pwd)
LOG_DIR_NAME="ascend_log"
LOG_DIR="$TOP_DIR/$LOG_DIR_NAME"
RUNNING_LOG="script_running.log"

TARGET_FILE_NAME="ascend_log.tar.gz"
PCI_BASE_PATH="/sys/bus/pci/devices"
INSTALL_PATH="/usr/local/Ascend"

# 0x0001: 310, 0x0010: 310p, 0x0100: 910, 0x1000: 910B
CHIP_TYPE=0
PCIE_BDF_310="19e5:d100"
PCIE_BDF_310P="19e5:d500"
PCIE_BDF_910="19e5:d801"
PCIE_BDF_910B="19e5:d802"
PCIE_BDF_910_93="19e5:d803"
PCIE_BDF_950="19e5:d806"
DEVICE_LIST="0"
MAX_NETWORK_ID=7

HOST_INFO_DIR="host_info"
DRIVER_INFO_DIR="driver_info"
HOST_LOG_DIR="host_log"
DUMP_DIR="device_log"
INSTALL_INFO_DIR="install_info"
NETWORK_INFO_DIR="network_info"

msnpureport_report_flag=0
HOST_INFO_MODE=1
HOST_LOG_MODE=1
DEVICE_LOG_MODE=1
DRIVER_INFO_MODE=1
INSTALL_INFO_MODE=1
NETWORK_INFO_MODE=1

CHIP_NUM_910=$(lspci | grep -E "d801" | wc -l)
CHIP_NUM_910B=$(lspci | grep -E "d802" | wc -l)
CHIP_NUM_910_93=$(lspci | grep -E "d803" | wc -l)
CHIP_NUM_950=$(lspci | grep -E "d806" | wc -l)

CHIP_MAIN_BOARD_ID=0
#additional functions in this list
g_func_list=(
            ""
            )
docker_flag=""
usage() {
    echo "Usage: $(basename $0)"
    echo "  or   $(basename $0) [OPTION]"
    echo "Example:"
    echo "$(basename $0)                    Collect the default content."
    echo "$(basename $0) -p /home/tmp       Specify a path to store the generated content."
    echo "$(basename $0) --off host_info    Disable host os info."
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
}

start_echo()
{
    COLLECT_START_TS=$(date +%s)
    local what="$(date) $(basename "$0"): ${FUNCNAME[1]} start"
    echo "-------------------------------------------------" 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
    echo -e "\e[1;32m ${what} \e[0m"
    echo "${what}" 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
}

end_echo ()
{
    local end_ts=$(date +%s)
    local cost_time=$((end_ts - $1))
    local cost_mins=$((cost_time / 60))
    local cost_secs=$((cost_time % 60))
    local what="$(date) $(basename "$0"): ${FUNCNAME[1]} end (Cost: ${cost_mins}m ${cost_secs}s)"

    echo -e "\e[1;32m ${what} \e[0m"
    echo "${what}" 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
    echo "-------------------------------------------------" 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
}

set_off_mode() {
    case $1 in
        host_info )
            HOST_INFO_MODE=0
            ;;
        host_log )
            HOST_LOG_MODE=0
            ;;
        device_log )
            DEVICE_LOG_MODE=0
            ;;
        driver_info )
            DRIVER_INFO_MODE=0
            ;;
        install_info )
            INSTALL_INFO_MODE=0
            ;;
        network_info )
            NETWORK_INFO_MODE=0
            ;;
        * )
            echo "$1 cannot set off" 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
            ;;
    esac
}

parse_args() {
    while [ "$1" != "" ]; do
        case "$1" in
            -p | --path )
                if [ -z "$2" ]; then
                    usage
                    exit 1
                elif [ ! -d "$2" ]; then
                    echo "Warning: The specified path is inexistent, this tool will create the directory." 
                    mkdir -p "$2"
                fi
                cd "$2"
                TOP_DIR=$(pwd)
                shift
                ;;
            --off )
            if [ -z "$2" ]; then
                usage
                exit 1
            fi
            set_off_mode "$2"
            shift
            ;;
            -l | --linkdown)
                collect_init
                get_network_info
                collect_exit
                exit 0
            ;;
            -h | --help )
                usage
                exit
                ;;
            * )
                usage
                exit 1
        esac
        shift
    done
}

show_info() {
    echo
    echo "You are now running "$(basename $0)". This is a tool which will collect necessery information"
    echo "about your system, Linux kernel and ascend kernel module. This will help our support team diagnose"
    echo "the issue you are facing while using the product. The infomation collection process may take several"
    echo "minutes and it will generate the tar file named with timestamp under the assigned directory. Please"
    echo "download and send the file to the support team, thanks."
    echo
}

create_log_path() {
    START_TIME=$(date +"%Y-%m-%d %H:%M:%S")
    echo "$(basename $0): Start time: $START_TIME"

    DIR_DATE=$(echo $START_TIME | tr -cd "[0-9]")
    LOG_DIR_NAME="ascend_log_$DIR_DATE"
    TARGET_FILE_NAME="ascend_log_$DIR_DATE.tar.gz"

    LOG_DIR=$TOP_DIR/$LOG_DIR_NAME
    mkdir -p $LOG_DIR 2> /dev/null
    if [ ! -d $LOG_DIR ]; then
        echo "ERROR: The assigned directory is not writable. please cd to a directory"
        echo "       where you have write permission so that the $LOG_DIR_NAME dir"
        echo "       can be created."
        echo
        abnormal_exit
        exit 1
    fi
}

save_running_log() {
    touch $TOP_DIR/$RUNNING_LOG
    chmod 640 $TOP_DIR/$RUNNING_LOG
}

get_chip_type() {
    CHIP_NUM_310=$(lspci | grep d100 | wc -l)
    if [ $CHIP_NUM_310 -ne 0 ]; then
        let "CHIP_TYPE=$CHIP_TYPE|1"
        return 0
    fi

    CHIP_NUM_310P=$(lspci | grep d500 | wc -l)
    if [ $CHIP_NUM_310P -ne 0 ]; then
        let "CHIP_TYPE=$CHIP_TYPE|2"
        return 0
    fi

    CHIP_NUM_910=$(lspci | grep d801 | wc -l)
    if [ $CHIP_NUM_910 -ne 0 ]; then
        let "CHIP_TYPE=$CHIP_TYPE|4"
        return 0
    fi

    CHIP_NUM_910B=$(lspci | grep d802 | wc -l)
    if [ $CHIP_NUM_910B -ne 0 ]; then
        let "CHIP_TYPE=$CHIP_TYPE|8"
        return 0
    fi

    CHIP_NUM_910_93=$(lspci | grep d803 | wc -l)
    if [ $CHIP_NUM_910_93 -ne 0 ]; then
        let "CHIP_TYPE=$CHIP_TYPE|16"
        return 0
    fi

    CHIP_NUM_950=$(lspci | grep d806 | wc -l)
    if [ $CHIP_NUM_950 -ne 0 ]; then
        let "CHIP_TYPE=$CHIP_TYPE|32"
        return 0
    fi
}

get_install_variable() {
    if [[ -f "/lib/davinci.conf" ]]; then
        INSTALL_PATH=$(cat /lib/davinci.conf | awk -F '=' '{print $2}' | head -1)
    fi
    if [[ -f "$INSTALL_PATH/driver/tools/upgrade-tool" ]]; then
        DEVICE_LIST=$($INSTALL_PATH/driver/tools/upgrade-tool --mini_devices | tr -cs "[0-9]" " ")
    fi
    DEVICE_BDFS_310=$(lspci -D -d $PCIE_BDF_310 | awk '{print $1}')
    DEVICE_BDFS_310P=$(lspci -D -d $PCIE_BDF_310P | awk '{print $1}')
    DEVICE_BDFS_910=$(lspci -D -d $PCIE_BDF_910 | awk '{print $1}')
    DEVICE_BDFS_910B=$(lspci -D -d $PCIE_BDF_910B | awk '{print $1}')
    DEVICE_BDFS_910_93=$(lspci -D -d $PCIE_BDF_910_93 | awk '{print $1}')
    DEVICE_BDFS_950=$(lspci -D -d $PCIE_BDF_950 | awk '{print $1}')
}

show_title() {
    echo
    if [ $1 -eq 1 ]; then
        echo "# $2"
    elif [ $1 -eq 2 ]; then
        echo "## $2"
    elif [ $1 -eq 3 ]; then
        echo "### $2"
    fi
    echo "---"
}

get_os_info() {
    show_title 1 "PATH"
    echo "\`\`\`"
    echo "PATH=${PATH}"
    echo "LD_LIBRARY_PATH=${LD_LIBRARY_PATH}"
    echo "\`\`\`"

    show_title 1 "OS info"
    echo "\`\`\`"
    uname -a
    uname -r
    cat /etc/*release* 2> /dev/null
    cat /etc/*version* 2> /dev/null
    echo "\`\`\`"

    show_title 1 "last reboot"
    echo "\`\`\`"
    last reboot
    echo "\`\`\`"

    if command -v dmidecode &> /dev/null; then
        show_title 1 "dmidecode"
        echo "\`\`\`"
        dmidecode -t slot
        echo "\`\`\`"
    fi

    show_title 1 "ps"
    echo "\`\`\`"
    ps -ef
    echo "\`\`\`"

    show_title 1 "/boot"
    echo "\`\`\`"
    if [ -d /boot ]; then
        ls -l /boot
    fi
    echo "\`\`\`"

    cp /proc/meminfo $LOG_DIR/$HOST_INFO_DIR/
    cp /proc/cpuinfo $LOG_DIR/$HOST_INFO_DIR/
    cp /proc/interrupts $LOG_DIR/$HOST_INFO_DIR/
    cp /proc/buddyinfo $LOG_DIR/$HOST_INFO_DIR/
}

get_pcie_info() {
    show_title 1 "ascend chip"
    echo "\`\`\`"
    let "tmp=$CHIP_TYPE&1"
    if [ $tmp -ne 0 ]; then
        echo "Asecnd310 nums: $CHIP_NUM_310"
        lspci | grep d100
    fi

    let "tmp=$CHIP_TYPE&2"
    if [ $tmp -ne 0 ]; then
        echo "Asecnd310P nums: $CHIP_NUM_310P"
        lspci | grep d500
    fi

    let "tmp=$CHIP_TYPE&4"
    if [ $tmp -ne 0 ]; then
        echo "Asecnd910 nums: $CHIP_NUM_910"
        lspci | grep d801
    fi

    let "tmp=$CHIP_TYPE&8"
    if [ $tmp -ne 0 ]; then
        echo "Asecnd910B nums: $CHIP_NUM_910B"
        lspci | grep d802
    fi

    let "tmp=$CHIP_TYPE&16"
    if [ $tmp -ne 0 ]; then
        echo "Asecnd910_93 nums: $CHIP_NUM_910_93"
        lspci | grep d803
    fi

    let "tmp=$CHIP_TYPE&32"
    if [ $tmp -ne 0 ]; then
        echo "Asecnd950 nums: $CHIP_NUM_950"
        lspci | grep d806
    fi

    echo "\`\`\`"

    lspci -tv >> $LOG_DIR/$HOST_INFO_DIR/pcie_topology.log 2> /dev/null
    lspci -vvv >> $LOG_DIR/$HOST_INFO_DIR/pcie_config.log 2> /dev/null
}

get_host_info() {
    if [ $HOST_INFO_MODE -eq 0 ]; then
        return 0
    fi
    start_echo
    mkdir -p $LOG_DIR/$HOST_INFO_DIR
    cd $LOG_DIR/$HOST_INFO_DIR
    (
        echo [toc]
        get_pcie_info
        get_os_info
    ) >> env_info.md
    end_echo "$COLLECT_START_TS"
}

get_ubctl_log() {
    local COMMANDS_WITH_P=(
        # "ubctl -c {c} -d {d} -p {p}"
        # Add more with -p command templates here
        "ubctl -c {c} -d {d} -m dump -p {p}"
        "ubctl -c {c} -d {d} -m tp -p {p}"
        "ubctl -c {c} -d {d} -m nl -p {p}"
        "ubctl -c {c} -d {d} -m ba -p {p}"
        "ubctl -c {c} -d {d} -m dl -p {p}"
    )

    # Command templates without -p (supports placeholders {c} {d})
    local COMMANDS_WITHOUT_P=(
        # "ubctl -c {c} -d {d}"
        # Add more without -p command templates here
        "ubctl -c {c} -d {d} -m ta"
    )
    local UBCTL_LOG="ubctl_log.txt"
    # Log function with timestamp (writes to both terminal and output file)
    log() {
        echo "[$(date +%Y-%m-%d_%H:%M:%S)] [INFO] $*" >> "$UBCTL_LOG" 2>&1
    }

    # Execute a command and append its output to the output file (not printed to terminal)
    exec_cmd() {
        local cmd="$1"
        {
            echo \"Command: $cmd\"
            eval "$cmd" 2>&1 || {
                local rc=$?
                echo \"Command exited with code $rc\"
            }
            echo
        } >> "$UBCTL_LOG"
    }

    echo "==========================Start to collect ubctl log==============================" >> "$UBCTL_LOG" 2>&1
    # 1. Run ubctl ls and save raw output
    log "Executing: ubctl ls"
    ubctl_ls_output=$(ubctl ls 2>&1) || {
        log "ERROR: ubctl ls failed"
        return 0
    }
    {
        echo \"=== ubctl ls output ===\"
        echo \"$ubctl_ls_output\"
        echo
    } >> "$UBCTL_LOG"

    # 2. Parse ubctl ls output to extract all (chip, die, port) combinations and unique (chip, die) pairs
    # Use pure Bash line-by-line parsing (compatible with all environments)
    all_combs=()      # store "c,d,p" strings
    unique_cd=()      # store unique "c,d" strings

    chip=""
    die=""
    while IFS= read -r line; do
        # Trim leading/trailing whitespace
        line=$(echo "$line" | sed -e 's/^[[:space:]]*//' -e 's/[[:space:]]*$//')
        if [[ "$line" =~ ^chip_id:[[:space:]]*([0-9]+)$ ]]; then
            chip="${BASH_REMATCH[1]}"
        elif [[ "$line" =~ ^die_id:[[:space:]]*([0-9]+)$ ]]; then
            die="${BASH_REMATCH[1]}"
        elif [[ "$line" =~ ^port_id:[[:space:]]*(0x[0-9a-fA-F]+)$ ]]; then
            port_hex="${BASH_REMATCH[1]}"
            # Convert hex to decimal using bash arithmetic
            port=$((port_hex))
            if [ -n "$chip" ] && [ -n "$die" ]; then
                all_combs+=("$chip,$die,$port")
                # Add unique (c,d) pair
                cd_key="$chip,$die"
                found=0
                for item in "${unique_cd[@]}"; do
                    if [ "$item" = "$cd_key" ]; then
                        found=1
                        break
                    fi
                done
                if [ $found -eq 0 ]; then
                    unique_cd+=("$cd_key")
                fi
            fi
        fi
    done <<< "$ubctl_ls_output"

    if [ ${#all_combs[@]} -eq 0 ]; then
        log "ERROR: Failed to parse any (c,d,p) combination from ubctl ls output"
        return 0
    fi

    log "Parsed ${#all_combs[@]} (c,d,p) combinations"
    log "Parsed ${#unique_cd[@]} unique (c,d) pairs"

    # 3. Execute commands with -p
    if [ ${#COMMANDS_WITH_P[@]} -gt 0 ]; then
        log "Will execute ${#COMMANDS_WITH_P[@]} command template(s) with -p for ${#all_combs[@]} combination(s)"
        {
            echo
            echo "=== Commands with -p ==="
        } >> "$UBCTL_LOG"

        for ((idx=0; idx<${#COMMANDS_WITH_P[@]}; idx++)); do
            cmd_template="${COMMANDS_WITH_P[idx]}"
            cleaned_command=$(echo "$cmd_template" | sed "s/^echo '[^']*' | su - root -c //")
            log "Executing with -p command template [$((idx+1))/${#COMMANDS_WITH_P[@]}]: $cleaned_command"
            for comb in "${all_combs[@]}"; do
                IFS=',' read -r c d p <<< "$comb"
                cmd="${cmd_template//\{c\}/$c}"
                cmd="${cmd//\{d\}/$d}"
                cmd="${cmd//\{p\}/$p}"
                exec_cmd "$cmd"
                sleep 0.1
            done
        done
    else
        log "No with -p command templates configured, skipping"
    fi

    # 4. Execute commands without -p
    if [ ${#COMMANDS_WITHOUT_P[@]} -gt 0 ]; then
        log "Will execute ${#COMMANDS_WITHOUT_P[@]} command template(s) without -p for ${#unique_cd[@]} (c,d) pair(s)"
        {
            echo
            echo "=== Commands without -p ==="
        } >> "$UBCTL_LOG"

        for ((idx=0; idx<${#COMMANDS_WITHOUT_P[@]}; idx++)); do
            cmd_template="${COMMANDS_WITHOUT_P[idx]}"
            cleaned_command=$(echo "$cmd_template" | sed "s/^echo '[^']*' | su - root -c //")
            log "Executing without -p command template [$((idx+1))/${#COMMANDS_WITHOUT_P[@]}]: $cleaned_command"
            for cd in "${unique_cd[@]}"; do
                IFS=',' read -r c d <<< "$cd"
                cmd="${cmd_template//\{c\}/$c}"
                cmd="${cmd//\{d\}/$d}"
                exec_cmd "$cmd"
                sleep 0.1
            done
        done
    else
        log "No without -p command templates configured, skipping"
    fi
    log "ubctl log collection finished, output saved to: $UBCTL_LOG"
}

get_host_log() {
    if [ $HOST_LOG_MODE -eq 0 ]; then
        return 0
    fi
    start_echo
    mkdir -p $LOG_DIR/$HOST_LOG_DIR
    cd $LOG_DIR/$HOST_LOG_DIR

    cp -rf /var/log/messages* ./ 2> /dev/null
    cp -rf /var/log/kern.log* ./ 2> /dev/null
    cp -rf /var/log/syslog* ./ 2> /dev/null
    dmesg >> dmesg.log
    dmesg -T >> dmesg_T.log 
    if [ -f /etc/ascend_mode/ascend_ub_mode ]; then
        if command -v ubctl &> /dev/null; then
            get_ubctl_log
        else
            echo "no ubctl tool! get_ubctl_log failed!" >> ubctl_log.txt
        fi
    fi
    end_echo "$COLLECT_START_TS"
}

get_device_log() {
    if [ $DEVICE_LOG_MODE -eq 0 ]; then
        return 0
    fi
    start_echo
    if command -v msnpureport &> /dev/null; then
        mkdir -p $LOG_DIR/$DUMP_DIR
        cd $LOG_DIR/$DUMP_DIR
        mkdir msnpureport_report_-f && cd msnpureport_report_-f
        msnpureport report -f $docker_flag >> "$LOG_DIR/$DUMP_DIR/npureportlog.log"
        msnpureport_report_flag=1
        cd ..
        mkdir msnpureport_report_-t_4 && cd msnpureport_report_-t_4
        msnpureport report -t 4 $docker_flag >> "$LOG_DIR/$DUMP_DIR/npureportlog.log"
        cd ..
        mkdir msnpureport_report_-t_5 && cd msnpureport_report_-t_5
        msnpureport report -t 5 $docker_flag >> "$LOG_DIR/$DUMP_DIR/npureportlog.log"
        cd ..
        mkdir msnpureport_report_-t_6 && cd msnpureport_report_-t_6
        msnpureport report -t 6 $docker_flag >> "$LOG_DIR/$DUMP_DIR/npureportlog.log"
        cd ..
    fi
    end_echo "$COLLECT_START_TS"
}

get_install_info() {
    if [ $INSTALL_INFO_MODE -eq 0 ]; then
        return 0
    fi
    start_echo
    mkdir -p $LOG_DIR/$INSTALL_INFO_DIR
    cd $LOG_DIR/$INSTALL_INFO_DIR

    cp -rf /var/log/ascend_seclog ./ > /dev/null 2>&1
    cp -rf /var/log/upgradetool ./ > /dev/null 2>&1

    (
        echo "[toc]"
        show_title 1 "install path"
        echo "\`\`\`"
        if [[ -f "/lib/davinci.conf" ]]; then
            cat /lib/davinci.conf
        fi
        echo "\`\`\`"

        show_title 1 "driver info"
        echo "\`\`\`"
        cat /etc/ascend_install.info
        cat /etc/ascend_filelist.info 2>&1
        echo "\`\`\`"

        if [[ -f "$INSTALL_PATH/driver/tools/upgrade-tool" ]]; then
            show_title 1 "driver version"
            echo "\`\`\`"
            $INSTALL_PATH/driver/tools/upgrade-tool --device_index -1 --system_version
            echo "\`\`\`"

            echo "\`\`\`"
            $INSTALL_PATH/driver/tools/upgrade-tool --device_index -1 --component -1 --version
            echo "\`\`\`"
        fi

        if command -v lsmod &> /dev/null; then
            show_title 1 "module info"
            echo "\`\`\`"
            lsmod | grep drv
            echo "\`\`\`"
            MODULES=$(lsmod | grep drv | awk '{print $1}')
            if command -v modinfo &> /dev/null; then
                for i in $MODULES
                do
                    echo "\`\`\`"
                    modinfo $i 2> /dev/null
                    echo "\`\`\`"
                done
            fi
        fi
    ) >> install_info.md
    end_echo "$COLLECT_START_TS"
}

get_file_content() {
    if [ $1 = "config" ]; then
        echo "\`\`\`"
        echo "file: $1"
        command -v hexdump > /dev/null 2>&1 && hexdump $1
        echo "\`\`\`"
        echo
        return 0
    fi

    TMP_STR=$(cat $1 2> /dev/null)
    if [ $? -eq 0 ]; then
        echo "\`\`\`"
        echo "file: $1"
        echo "$TMP_STR"
        echo "\`\`\`"
        echo
    fi
}

get_path_dir() {
    if [ -L $1 ]; then
        return 0
    fi

    echo "## $1"
    cd $1
    for i in $(ls)
    do
        if [ -f $i ] && [ -r $i ]; then
            get_file_content $i
        fi
    done
    echo
    cd ../
}

get_sysfs_info() {
    echo "[toc]"
    DEVICE_BDFS=${DEVICE_BDFS_310}${DEVICE_BDFS_310P}${DEVICE_BDFS_910}${DEVICE_BDFS_910B}${DEVICE_BDFS_910_93}${DEVICE_BDFS_950}
    for i in $DEVICE_BDFS
    do
        show_title 1 "pci_bdf --> $i"
        cd $PCI_BASE_PATH/$i
        for j in $(ls)
        do
            if [ -f $j ] && [ -r $j ]; then
                get_file_content $j
            fi
        done
        cd $PCI_BASE_PATH/$i
        for j in $(ls)
        do
            if [ -d $j ]; then
                get_path_dir $j
            fi
        done
    done
}

get_driver_info() {
    if [ $DRIVER_INFO_MODE -eq 0 ]; then
        return 0
    fi
    start_echo
    mkdir -p $LOG_DIR/$DRIVER_INFO_DIR
    get_sysfs_info >> $LOG_DIR/$DRIVER_INFO_DIR/driver_info.md
    end_echo "$COLLECT_START_TS"
}

run_hccn_tool_get() {
    echo "\`\`\`"
    echo "cmd: hccn_tool -i $1 -$2 -g"
    hccn_tool -i $1 -$2 -g
    echo "\`\`\`"
}

get_hccn_tool_info() {
    HCCN_TOOL_GET_ITEM="ip gateway netdetect lldp mac link dscp_to_tc shaping mtu net_health arp route pci reg
        optical stat tls version vnic process udp speed duplex backpressure serdes fec pcs ip_rule ip_route"

    for i in $HCCN_TOOL_GET_ITEM
    do
        run_hccn_tool_get $1 $i >> network.md 2>&1
    done
}

get_device_network_info() {
    echo [toc]
    show_title 1 "network link info"
    echo "\`\`\`"
    for i in $(seq 0 $npu_nums)
    do
        echo "hccn_tool -i $i -link -g"
        hccn_tool -i $i -link -g >> network.md 2>&1
        echo
    done
    echo "\`\`\`"

    for i in $(seq 0 $npu_nums)
    do
        hccn_tool -i $i -link -g 2> /dev/null > /dev/null 2>&1
        
        show_title 1 "devid: $i"
        get_hccn_tool_info $i
        
    done
}

get_build_os_info() {
    #查看驱动构建时间
    echo -e "\n--------------------- v1.70 ---------------------" >> build_info.log
    echo -e "\n-----------build info---------------" >> build_info.log
    if [[ -f "/usr/local/Ascend/driver/build.info" ]]; then
        cat /usr/local/Ascend/driver/build.info >> build_info.log
    fi
    if command -v who &> /dev/null; then
        echo -e "\n-----------system up time---------------" >> build_info.log
        who -b >> build_info.log
    fi

    if command -v ifconfig &> /dev/null; then
        echo -e "\n-----------local ip info---------------" >> ifconfig.log
        ifconfig >> ifconfig.log
    fi

    #获取os信息
    echo -e "\n-----------OS info---------------" >> npu-smi.log
    cat /etc/os-release &>> npu-smi.log
    cat /etc/centos-release &>> npu-smi.log
    echo "-----------collect OS info info success---------------" 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
    cat /usr/local/Ascend/firmware/version.info &>> npu-smi.log
    echo "-----------collect npu-smi info success---------------" 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
}

is_950_ub() {
    [ -f /etc/ascend_mode/ascend_ub_mode ]
}

get_main_board_id()
{
    local max_cards=8
    for (( i=0; i<max_cards; i++ )); do 
        board_id=$(timeout 10 npu-smi info -t board -i "$i" 2>/dev/null | grep "Main Board ID" | awk '{print $NF}')
        if [[ -n "$board_id" ]]; then
            CHIP_MAIN_BOARD_ID=$(echo "$board_id" | tr '[:upper:]' '[:lower:]')
            return 0
        fi 
    done
    return 1
}

function is_950_server() {
    case "$CHIP_MAIN_BOARD_ID" in
        "0x25"|"0x27"|"0x29"|"0x2b")
            return 0
            ;;
        *)
            return 1
            ;;
    esac
}

function is_950_pod() {
    case "$CHIP_MAIN_BOARD_ID" in
        "0x03")
            return 0
            ;;
        *)
            return 1
            ;;
    esac
}

function is_pc16() {
    case "$CHIP_MAIN_BOARD_ID" in
        "0x2d"|"0x2f")
            return 0
            ;;
        *)
            return 1
            ;;
    esac
}

function is_950_server_pod(){
    if is_950_pod || is_950_server || is_pc16; then
        return 0
    else
        return 1
    fi
}

function loop_by_dev_950()
{
    local npu_index=$1
    local cmd=$2
    local args=$3
    local file=$4
    echo "====> dev $npu_index" >> $file
    timeout 20s hccn_tool $cmd -i $npu_index $args &>> $file
}
 
function loop_by_port_950_card()
{
    local npu_index=$1
    local cmd=$2
    local args=$3
    local file=$4
    local PORTS_950=(4 5 6 8)
    local PORTS_950_SERVER=(0 1 2 3 4 5 6 7 8)
    local -a current_ports
    local -a current_udies
    if is_950_server_pod; then
        current_ports=("${PORTS_950_SERVER[@]}")
        current_udies=(0 1)
    else
        current_ports=("${PORTS_950[@]}")
        current_udies=(0)
    fi
    for udie in "${current_udies[@]}"; do
        for port in "${current_ports[@]}"; do
            echo "====> dev $npu_index udie $udie port $port" >> $file
            timeout 10s hccn_tool $cmd -i $npu_index -u $udie -p $port $args &>> $file
        done
    done
}

function loop_by_bond_950_card()
{
    local npu_index=$1
    local cmd=$2
    local args=$3
    local file=$4
    echo "====> dev $npu_index bond $cmd $args" >> $file
    timeout 10s hccn_tool $cmd -i $npu_index -d bond$npu_index $args &>> $file
}

function loop_by_uboe_port_950_card()
{
    local npu_index=$1
    local cmd=$2
    local args=$3
    local file=$4
    echo "====> dev $npu_index uboe $cmd" >> $file
    for j in {8..9}; do
        echo "====> dev $npu_index udie 1 port $j" >> $file
        timeout 10s hccn_tool $cmd -i $npu_index -u 1 -p $j $args &>> $file
    done
}


function loop_optical_id_by_dev_950()
{
    local npu_index=$1
    local cmd=$2
    local args=$3
    local file=$4
    echo "====> dev $npu_index" >> $file
    for j in {0..4}; do
        echo "====> optical_id $j" >> $file
        timeout 10s hccn_tool $cmd -i $npu_index -optical_id $j $args &>> $file
    done
}
 
function hccn_tool_port_info_collect_950_task()
{
    local npu_index=$1
    mkdir -p "port_info"
    local port_file_path="./port_info/port_info_dev_$npu_index.log"
    # get_port_info
    echo -e "\n" >> $port_file_path
    #查询所有卡的驱动包和固件版本号信息
    echo -e "\n-----------version---------------" >> $port_file_path
    loop_by_dev_950 $npu_index "-g -version" "" $port_file_path
    #查询所有卡的端口互联或断开状态信息
    echo -e "\n-----------ub connect---------------" >> $port_file_path
    loop_by_dev_950 $npu_index "-g -ub_connect" "" $port_file_path
    #查询所有卡的头版头条信息
    echo -e "\n-----------dev info---------------" >> $port_file_path
    loop_by_dev_950 $npu_index "-g -dev_info" "" $port_file_path
    #查询所有卡的tls证书信息
    echo -e "\n-----------tls---------------" >> $port_file_path
    loop_by_dev_950 $npu_index "-g -tls" "" $port_file_path
    #查询所有卡的配置恢复状态信息
    echo -e "\n-----------cfg recovery---------------" >> $port_file_path
    loop_by_dev_950 $npu_index "-g -cfg_recovery" "" $port_file_path
    #查询所有卡的port口的状态信息
    echo -e "\n-----------port info---------------" >> $port_file_path
    loop_by_port_950_card $npu_index "-g -port_info" "" $port_file_path
    #查询所有卡的port口的speed信息
    echo -e "\n-----------speed info---------------" >> $port_file_path
    loop_by_port_950_card $npu_index "-g -speed" "" $port_file_path
    #查询所有卡的port口的收发包状态
    echo -e "\n-----------stat---------------" >> $port_file_path
    loop_by_port_950_card $npu_index "-g -stat" "" $port_file_path
    #查询所有卡的port口的serdes的信号质量
    echo -e "\n-----------serdes quaility---------------" >> $port_file_path
    loop_by_port_950_card $npu_index "-g -serdes" "" $port_file_path
    #查询所有卡的port口的link stat状态
    echo -e "\n-----------link---------------" >> $port_file_path
    loop_by_port_950_card $npu_index "-g -link" "" $port_file_path
    #查询所有卡的port口的link stat状态
    echo -e "\n-----------link stat---------------" >> $port_file_path
    loop_by_port_950_card $npu_index "-g -link_stat" "" $port_file_path
    #查询所有卡的port口的历史建链信息
    echo -e "\n-----------adapt status---------------" >> $port_file_path
    loop_by_port_950_card $npu_index "-g -adapt_status" "" $port_file_path
    #查询所有卡的port口的link down时链路相关信息
    echo -e "\n-----------down data---------------" >> $port_file_path
    loop_by_port_950_card $npu_index "-g -down_data" "" $port_file_path
    #查询所有卡的port口的信用证信息
    echo -e "\n-----------credit info---------------" >> $port_file_path
    loop_by_port_950_card $npu_index "-g -credit" "" $port_file_path
    #查询所有卡的port口的FEC信息
    echo -e "\n-----------fec---------------" >> $port_file_path
    loop_by_port_950_card $npu_index "-g -fec" "" $port_file_path
    #查询所有卡的port口的SU误码信息
    echo -e "\n-----------su_ber---------------" >> $port_file_path
    loop_by_port_950_card $npu_index "-g -su_ber" "" $port_file_path
    #查询所有卡的业务优先级（HCCL_QoS）与DSCP的映射关系
    echo -e "\n-----------qos_to_dscp---------------" >> $port_file_path
    loop_by_dev_950 $npu_index "-g -qos_to_dscp" "" $port_file_path
}

function hccn_tool_uboe_info_collect_950_task()
{
    local npu_index=$1
    mkdir -p "uboe_info"
    local uboe_file_path="./uboe_info/uboe_info_dev_$npu_index.log"
    echo -e "\n" >> $uboe_file_path
    #查询所有卡的UBOE的IP地址和子网掩码信息
    echo -e "\n-----------ip info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -ip" "" $uboe_file_path
    #查询所有卡的UBOE的默认网关信息
    echo -e "\n-----------gateway info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -gateway" "" $uboe_file_path
    #查询所有卡的UBOE的mac地址信息
    echo -e "\n-----------mac info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -mac" "" $uboe_file_path
    #查询所有卡的UBOE的LLDP信息
    echo -e "\n-----------lldp info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -lldp" "" $uboe_file_path
    #查询所有卡的UBOE的mtu
    echo -e "\n-----------mtu info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -mtu" "" $uboe_file_path
    #查询所有卡的UBOE的队列优先级与TC的映射
    echo -e "\n-----------prio_tc info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -prio_tc" "" $uboe_file_path
    #查询所有卡的UBOE的PFC优先级队列启用状态
    echo -e "\n-----------pfc info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -pfc" "" $uboe_file_path
    #查询所有卡的UBOE的TC Buffer和PFC水线信息。
    echo -e "\n-----------tc_cfg info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -tc_cfg" "" $uboe_file_path
    #查询所有卡的UBOE的最大TC Buffer信息
    echo -e "\n-----------cur_tc_buf info---------------" >> $uboe_file_path
    for i in {0..7}; do
        loop_by_bond_950_card $npu_index "-g -cur_tc_buf" "-tc $i" $uboe_file_path
    done
    #查询所有卡的UBOE的ARP表信息
    echo -e "\n-----------arp info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -arp" "" $uboe_file_path
    #查询所有卡的UBOE的限速信息
    echo -e "\n-----------shaping info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -shaping" "" $uboe_file_path
    #查询所有卡的UBOE的状态信息
    echo -e "\n-----------status info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -status" "" $uboe_file_path
    #查询所有卡的UBOE的bond属性信息
    echo -e "\n-----------bond_attr info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -bond_attr" "" $uboe_file_path
    #查询所有卡的UBOE的DSCP与TC的映射关系
    echo -e "\n-----------dscp_to_tc info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -dscp_to_tc" "" $uboe_file_path
    #查询所有卡的UBOE的基于TC粒度报文统计
    echo -e "\n-----------tc_stat info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -tc_stat" "" $uboe_file_path
    #查询所有卡的UBOE的PFC反压持续累计时间以及检测计数信息
    echo -e "\n-----------pfc_stat info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -pfc_stat" "" $uboe_file_path
    #查询所有卡的UBOE的免费ARP报文配置信息
    echo -e "\n-----------send_arp info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -send_arp" "" $uboe_file_path
    #查询所有卡的UBOE的IP Rule
    echo -e "\n-----------ip_rule info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -ip_rule" "" $uboe_file_path
    #查询所有卡的UBOE的IP Route
    echo -e "\n-----------ip_route info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -ip_route" "" $uboe_file_path
    #查询所有卡的UBOE的源端口号模式
    echo -e "\n-----------udp info---------------" >> $uboe_file_path
    loop_by_bond_950_card $npu_index "-g -udp" "" $uboe_file_path
    #查询所有卡的port口的loopback信息
    echo -e "\n-----------loopback---------------" >> $uboe_file_path
    loop_by_uboe_port_950_card $npu_index "-g -loopback" "" $uboe_file_path
}

function hccn_tool_optical_info_collect_950_task()
{
    local npu_index=$1
    mkdir -p "optical"
    local optical_file_path="./optical/optical_dev_$npu_index.log"
    echo -e "\n" >> $optical_file_path
    #查询光模块的基础信息
    echo -e "\n-----------optical info---------------" >> $optical_file_path
    loop_optical_id_by_dev_950 $npu_index "-g -optical" "" $optical_file_path
    #查询光模块的DFX配置信息
    echo -e "\n-----------optical cfg_status---------------" >> $optical_file_path
    loop_optical_id_by_dev_950 $npu_index "-g -optical" "-cfg_status" $optical_file_path
    #查询光模块的头版头条信息
    echo -e "\n-----------all optical info---------------" >> $optical_file_path
    loop_by_dev_950 $npu_index "-g -optical" "" $optical_file_path
    #dumo光模块的寄存器信息
    echo -e "\n-----------optical dump page---------------" >> $optical_file_path
    loop_optical_id_by_dev_950 $npu_index "-t -optical" "-dump_page all" $optical_file_path
}

function hccn_tool_info_collect_950_task()
{
    local npu_index=$1
    hccn_tool_port_info_collect_950_task $npu_index
    if is_950_server || is_pc16; then
        local pids=()
        if is_950_server; then
            hccn_tool_uboe_info_collect_950_task $npu_index &
            pids+=("$!")
        fi
        hccn_tool_optical_info_collect_950_task $npu_index
        wait "${pids[@]}"
    fi
}

function hccn_tool_info_collect_950_dump_task()
{
    local npu_index=$1
    local port_file_path="./port_info/port_info_dev_$npu_index.log"
    msnpureport -m IMP:debug -d $npu_index $docker_flag &>> set_log_level.log;
    msnpureport -m NET:debug -d $npu_index $docker_flag &>> set_log_level.log;
    #查询所有卡的port口的寄存器信息
    echo -e "\n-----------dump info---------------" >> $port_file_path
    loop_by_port_950_card $npu_index "-t -dump" "" $port_file_path
    msnpureport -m IMP:info -d $npu_index $docker_flag &>> set_log_level.log;
    msnpureport -m NET:error -d $npu_index $docker_flag &>> set_log_level.log;
}

function hccn_tool_info_collect_950()
{
    local pids=()
    for i in $(seq 0 $npu_nums); do
        hccn_tool_info_collect_950_task $i &
        pids+=("$!")
    done
    wait "${pids[@]}"

    # dump命令需要开启debug日志单独收集
    pids=()
    for i in $(seq 0 $npu_nums); do
        hccn_tool_info_collect_950_dump_task $i &
        pids+=("$!")
    done
    wait "${pids[@]}"

    echo "-----------collect port info success---------------" 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
}

function hccn_tool_info_collect()
{
    # get_optical_info
    echo -e "\n" >> optical.log
    #查询所有卡的网口up信息，重定向输出到optical.log
    echo "-----------link info---------------" >> optical.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> optical.log;timeout 10s hccn_tool -i $i -link -g &>> optical.log;done
    #查询所有卡的网口ip信息，重定向输出到optical.log
    echo "-----------ip info---------------" >> optical.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> optical.log;timeout 10s hccn_tool -i $i -ip -g &>> optical.log;done
    #查询所有卡的光模块信息，重定向输出到optical.log
    echo "-----------optical---------------" >> optical.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> optical.log;timeout 10s hccn_tool -i $i -optical -g &>> optical.log;done
    #查询所有卡的link状态，重定向输出到optical.log
    echo -e "\n-----------link stat---------------" >> optical.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> optical.log;timeout 10s hccn_tool -i $i -link_stat -g &>> optical.log;done
    echo -e "\n-----------optical reg info---------------" >> optical.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> optical.log;timeout 10s hccn_tool -i $i -optical -dump all &>> optical.log;done
    echo -e "\n-----------optical v2---------------" >> optical.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> optical.log;timeout 10s hccn_tool -i $i -optical -g v2 &>> optical.log;done
    #查询所有卡的speed、shaping信息，结果重定向输出到optical.log
    echo -e "\n-----------speed info---------------" >> optical.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> optical.log;timeout 10s hccn_tool -i $i -speed -g &>> optical.log;done
    echo -e "\n-----------shaping info---------------" >> optical.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> optical.log;timeout 10s hccn_tool -i $i -shaping -g &>> optical.log;done

    # get_reg_info
    #查询所有卡的pcs link状态，重定向输出到optical.log
    echo -e "\n-----------pcs link---------------" >> optical.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> optical.log;timeout 10s hccn_tool -i $i -reg -a 0x106040f0 &>> optical.log;done
    #查询所有卡的mac link状态，重定向输出到optical.log
    echo -e "\n-----------mac link---------------" >> optical.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> optical.log;timeout 10s hccn_tool -i $i -reg -a 0x10600420 &>> optical.log;done
    #查询所有卡是否有本端错误，重定向输出到optical.log
    echo -e "\n-----------rf lf---------------" >> optical.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> optical.log;timeout 10s hccn_tool -i $i -reg -a 0x10600460 &>> optical.log;done

    # get_cdr_info
    #dump cdr寄存器
    echo -e "\n-----------scdr snr 1 times---------------" >> cdr_reg.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> cdr_reg.log;timeout 10s hccn_tool -i $i -scdr -t 4 &>> cdr_reg.log;done
    #查询cdr snr是否有异常，重定向输出到cdr.log
    echo -e "\n-----------scdr snr 1 times---------------" >> cdr1.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> cdr1.log;timeout 10s hccn_tool -i $i -scdr -t 5 &>> cdr1.log;done
    echo -e "\n-----------scdr snr 2 times---------------" >> cdr2.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> cdr2.log;timeout 10s hccn_tool -i $i -scdr -t 5 &>> cdr2.log;done
    echo -e "\n-----------scdr snr 3 times---------------" >> cdr3.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> cdr3.log;timeout 10s hccn_tool -i $i -scdr -t 5 &>> cdr3.log;done

    # get_stat_info
    #查询lldp，重定向输出到lldp.log
    echo -e "\n-----------lldp---------------" >> lldp.log
    for i in $(seq 0 $npu_nums);do echo "====> $i" >> lldp.log;timeout 10s hccn_tool -i $i -lldp -g &>> lldp.log;done;
    #查询网卡侧收发包状态，重定向输出到stat.log
    echo -e "\n-----------stat---------------" >> stat.log
    for i in $(seq 0 $npu_nums); do echo "====> $i" >> stat.log;timeout 10s hccn_tool -i $i -stat -g &>> stat.log;done
    #查询hilink serdes info，重定向输出到hilink.log
    echo -e "\n-----------hilink stable register---------------" >> hilink.log
    for i in $(seq 0 $npu_nums); do echo -e "\n\n\n====> $i" >> hilink.log;timeout 10s hccn_tool -i $i -hilink_info -t 0 &>> hilink.log;done
    #查询hilink serdes info，重定向输出到hilink.log
    echo -e "\n-----------link down hilink register---------------" >> hilink.log
    for i in $(seq 0 $npu_nums); do echo -e "\n\n\n====> $i" >> hilink.log;timeout 10s hccn_tool -i $i -hilink_info -t 1 &>> hilink.log;done
    #查询serdes的信号质量，重定向输出到serdes.log
    echo -e "\n-----------serdes quaility---------------" >> serdes.log
    for i in $(seq 0 $npu_nums); do echo "====> $i" >> serdes.log; ascend-dmi --sq -t roce -d $i &>> serdes.log;done
    #考虑到，部分服务器没有ascend-dmi，补充一条-serdes -g
    for i in $(seq 0 $npu_nums); do echo "====> $i" >> serdes.log; timeout 10s hccn_tool -i $i -serdes -g &>> serdes.log;done
    #查询buffer的水线，重定向输出到roce.log
    echo -e "\n-----------TC buffer and PFC threshold---------------" >> roce.log
    for i in $(seq 0 $npu_nums); do echo "====> $i" >> roce.log;timeout 10s hccn_tool -i $i -tc_cfg -g &>> roce.log;done
    #查询tx收发数据，重定向输出到roce.log
    echo -e "\n-----------collect TX end receives and transmits data.---------------" >> roce.log
    for i in $(seq 0 $npu_nums); do echo "====> $i" >> roce.log;timeout 10s hccn_tool -i $i -tc_stat -g &>> roce.log;done
    #查询buffer最大值，重定向输出到roce.log
    echo -e "\n-----------Maximum size of the buffer---------------" >> roce.log
    for i in $(seq 0 $npu_nums); do
        echo "====> $i" >> roce.log
        for tc in 0 1 2 3; do
            timeout 10s hccn_tool -i $i -cur_tc_buf -g tc $tc &>> roce.log
        done
    done
    #查询pfc的数据包，重定向输出到roce.log
    echo -e "\n-----------collect pfc data packet---------------" >> roce.log
    for i in $(seq 0 $npu_nums); do echo "====> $i" >> roce.log;timeout 10s hccn_tool -i $i -pfc_stat -g &>> roce.log;done
    #查询网卡侧收发包状态，重定向输出到stat.log
    echo -e "\n-----------stat_extra---------------" >> stat.log
    for i in $(seq 0 $npu_nums); do echo "====> $i" >> stat.log;timeout 10s hccn_tool -i $i -stat_extra -g &>> stat.log;done
}

get_network_info() {
    if [ $NETWORK_INFO_MODE -eq 0 ] ; then
        return 0
    fi

    if command -v hccn_tool &> /dev/null; then
        if [ $CHIP_NUM_950 -eq 0 ] && ! is_950_server_pod;then
            mkdir -p "$LOG_DIR/$NETWORK_INFO_DIR"
            cd "$LOG_DIR/$NETWORK_INFO_DIR"
            get_device_network_info >> network.md
        fi
    fi

    if [ $CHIP_NUM_910 -ne 0 ]; then
        return 0
    fi
    start_echo

    product=$CHIP_NUM_910B
    product_803=$CHIP_NUM_910_93
    product_806=$CHIP_NUM_950
    #查询NPU卡的数量， 默认A+X 16张卡，A+K 8张卡
    if [ $product -ne 0 ];then
        npu_nums=$((8+$( uname -a | grep x86 | wc -l )*8));
    elif [ $product_803 -ne 0 ];then
        npu_nums=16
    elif [ $product_806 -ne 0 ] || is_950_ub;then
        npu_nums=($(ls -1d /dev/davinci[0-9]* | wc -l))
        if [ $npu_nums -eq 0 ];then
            return 0
        fi
        get_main_board_id
    else
        return 0
    fi
    npu_nums=$((npu_nums - 1))

    #创建文件夹并进入
    current_time=$(date +%Y%m%d%H%M%S)
    mkdir -p $LOG_DIR/network_info_data_$current_time
    cd $LOG_DIR/network_info_data_$current_time

    # get_device_error_log
    # 开info前收集一次日志
    ##开启所有卡的imp、roce的info等级日志
    if [ $msnpureport_report_flag -eq 0 ]; then
        echo "$(date)-----------collect device error log start..." 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
        (msnpureport report -f $docker_flag | grep "Export finished." 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1;
        for i in $(seq 0 $npu_nums);do msnpureport -m IMP:info -d $i $docker_flag &>> set_log_level.log;done;
        for i in $(seq 0 $npu_nums);do msnpureport -m ROCE:info -d $i $docker_flag &>> set_log_level.log;done;
        echo "-----------collect device error log success---------------" 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1)&
    else
        (for i in $(seq 0 $npu_nums);do msnpureport -m IMP:info -d $i $docker_flag &>> set_log_level.log;done;
        for i in $(seq 0 $npu_nums);do msnpureport -m ROCE:info -d $i $docker_flag &>> set_log_level.log;done;)&
    fi

    get_build_os_info

    #获取hccn_tool查询信息
    if [ $product_806 -ne 0 ] || is_950_server_pod;then
        hccn_tool_info_collect_950
    else
        hccn_tool_info_collect
    fi

    wait
    # get_device_info_log
    #收集device os、host os的日志
    cd "$LOG_DIR/network_info_data_$current_time"
    echo "-----------collect device info log start..." 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
    msnpureport report -f $docker_flag | grep finish 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
    echo "-----------collect device info log success---------------" 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
    # get_device_startup_log
    #收集device启动日志
    echo "-----------collect device startup log start..." 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
    msnpureport report -t 11 --print=1 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
    echo "-----------collect device startup log success---------------" 1>> "$TOP_DIR/$RUNNING_LOG" 2>&1
    ##恢复imp、roce日志等级为error
    echo "" >> set_log_level.log
    for i in $(seq 0 $npu_nums);do msnpureport -m IMP:error -d $i $docker_flag &>> set_log_level.log;done;
    for i in $(seq 0 $npu_nums);do msnpureport -m ROCE:error -d $i $docker_flag &>> set_log_level.log;done;

    # get_os_info
    tail -20000 /var/log/messages  &>> host_messages.log
    tail -20000 /var/log/syslog &>> host_syslog.log
    #拷贝网口配置类信息
    if [[ -f "/etc/hccn.conf" ]]; then
        cp /etc/hccn.conf ./
    fi
    #拷贝hccn_tool操作日志
    if [[ -d "/var/log/hccn_tool" ]]; then
        cp -rf /var/log/hccn_tool ./
    fi
    #拷贝ascend_seclog日志
    if [[ -d "/var/log/ascend_seclog" ]]; then
        cp -rf /var/log/ascend_seclog ./
    fi
    #拷贝npu-smi相关日志
    mkdir nputools_log
    cp /var/log/nputools_LOG_* ./nputools_log/
    end_echo "$COLLECT_START_TS"
}

get_additional_info() {
    start_echo
    cd $LOG_DIR
    for i in ${g_func_list[*]}
    do
        $i
    done
    end_echo "$COLLECT_START_TS"
}

collect_init() {
    show_info
    create_log_path
    save_running_log
    get_chip_type
    get_install_variable
}

collect_exit() {
    cd $TOP_DIR
    cp $RUNNING_LOG $LOG_DIR/
    chmod -R 400 $LOG_DIR
    tar -zcPf $TARGET_FILE_NAME $LOG_DIR_NAME
    chmod 640 $TARGET_FILE_NAME
    rm -f $RUNNING_LOG
    rm -rf $LOG_DIR
    echo "$(basename $0): End time: $(date +"%Y-%m-%d %H:%M:%S")"
}

abnormal_exit() {
    rm -f $TOP_DIR/$RUNNING_LOG
    echo "$(basename $0): End time: $(date +"%Y-%m-%d %H:%M:%S")"
}

main() {
    collect_init
    get_host_info
    get_host_log
    get_device_log
    get_install_info
    get_driver_info
    get_network_info
    get_additional_info
    collect_exit
}

if [ `id -u` -ne 0 ]; then
    echo "ERROR: Please run $(basename $0) as root."
    exit 1
fi

if cat /proc/self/cgroup | grep "docker" > /dev/null 2>&1 || [[ -f "/.dockerenv" ]]; then
    cap_eff=$(grep CapEff /proc/self/status | awk '{print $2}')
    seccomp_mode=$(grep '^Seccomp:' /proc/self/status | awk '{print $2}')
    if [[ "$cap_eff" =~ ^0+[13]f{9,}$ ]] && [[ "$seccomp_mode" == "0" ]]; then
        docker_flag="--docker"
    fi
fi

parse_args "$@"
main
