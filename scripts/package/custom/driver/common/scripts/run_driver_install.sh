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

ASCEND_SECLOG="/var/log/ascend_seclog"
targetdir=/usr/local/Ascend/driver
crldir="/root/ascend_check"
driverCrlStatusFile="/root/ascend_check/driver_crl_status_tmp"
installInfo="/etc/ascend_install.info"
filelist="/etc/ascend_filelist.info"
logFile="${ASCEND_SECLOG}/ascend_install.log"
hotreset_status_file="/var/log/hotreset_status.log"
SHELL_DIR=$(cd "$(dirname "$0")" || exit; pwd)
PACKAGE_TYPE="run"
if [ "${PACKAGE_TYPE}" = "run" ];then
    sourcedir="$PWD"/driver
else 
    sourcedir="$SHELL_DIR"/..
fi
source $sourcedir/script/log_common.sh
COMMON_SHELL="$SHELL_DIR/common.sh"
KMSAGENT_CONFIG_ITEM="kmsagent"
# load common.sh, get install.info
source "${COMMON_SHELL}"
# read Driver_Install_Path_Param from installInfo
UserName=$(getInstallParam "UserName" "${installInfo}")
UserGroup=$(getInstallParam "UserGroup" "${installInfo}")
# read Driver_Install_Path_Param from installInfo
Driver_Install_Path_Param=$(getInstallParam "Driver_Install_Path_Param" "${installInfo}")
Driver_Install_Mode="$(getInstallParam "Driver_Install_Mode" "${installInfo}")"
# used by dkms source compile
export Driver_Install_Mode
[ "${Driver_Install_Mode}" = "vnpu_guest" ] && feature_hot_reset=n
username="$UserName"
usergroup="$UserGroup"
do_dkms=n
no_kernel_flag=n
first_time=y

check_is_support_dkms() 
{ 
    if [ ! -e $sourcedir/script/os_adapt.sh ]; then 
        export DKMS_SUPPORT=n 
        return 1 
    fi 


    if [ ! -e $sourcedir/script/dkms_check.sh ]; then 
        export DKMS_SUPPORT=n 
        return 1 
    fi 
    if [ ! -e $sourcedir/script/deal_ko.sh ]; then 
        export DKMS_SUPPORT=n 
        return 1 
    fi 
    if [ ! -e $sourcedir/script/run_driver_dkms_install.sh ]; then 
        export DKMS_SUPPORT=n 
        return 1 
    fi 


    if [ ! -e $sourcedir/script/run_driver_map_kernel.sh ]; then 
        export DKMS_SUPPORT=n 
        return 1 
    fi 


    if [ ! -e $sourcedir/script/run_driver_ko_rebuild.sh ]; then 
        export DKMS_SUPPORT=n 
        return 1 
    fi 


    if [ ! -e $sourcedir/script/binary_os_config.sh ]; then 
        export DKMS_SUPPORT=n 
        return 1 
    fi 


    export DKMS_SUPPORT=y 
    return 0 
}
check_ascend_mode()
{
    if cat /proc/self/cgroup | grep "docker" > /dev/null 2>&1 || [[ -f "/.dockerenv" ]]; then
        cp -rf /etc/ascend_mode/* /etc/
        return 0
    fi
    [[ -f "/etc/ascend_ub_mode" ]] && rm -rf /etc/ascend_ub_mode
    [[ -f "/etc/ascend_pcie_mode" ]] && rm -rf /etc/ascend_pcie_mode
    local dmi_output
    if dmi_output=$(dmidecode -t 131 2>/dev/null); then
        hex_data=$(echo "${dmi_output}" | awk '/Header and Data:/{found=1;next} /^Strings:/{found=0} found{for(i=1;i<=NF;i++)printf "%s ",$i}')
        flag=$(echo "${hex_data}" | awk '{print $5}')
        mesh_type=$(echo "${hex_data}" | awk '{print $9}')
    elif dmi_output=$("${sourcedir}/tools/parse_type131" 2>/dev/null); then
        flag=$(echo "${dmi_output}" | grep "Flag" | grep -oE '0x[0-9A-Fa-f]{2}' | head -1 | sed 's/0x//')
        mesh_type=$(echo "${dmi_output}" | grep "Mesh_Type" | grep -oE '0x[0-9A-Fa-f]{2}' | head -1 | sed 's/0x//')
    fi

    if [[ "${flag}" == "FF" ]]; then
        echo "check_ascend_mode: BMC communication failure!"
        exit 1
    fi

    mkdir -p /etc/ascend_mode
    if echo "${dmi_output}" | grep -q "UB INFO" && [[ "${mesh_type}" =~ ^(00|01|02|03|08|09)$ ]]; then
        touch /etc/ascend_ub_mode && chmod 440 /etc/ascend_ub_mode
        touch /etc/ascend_mode/ascend_ub_mode && chmod 440 /etc/ascend_mode/ascend_ub_mode
    else
        touch /etc/ascend_pcie_mode && chmod 440 /etc/ascend_pcie_mode
        touch /etc/ascend_mode/ascend_pcie_mode && chmod 440 /etc/ascend_mode/ascend_pcie_mode
    fi
}
 
deal_pcie_ub_dir() {
    local has_ub=n
    local has_pcie=n
 
    [[ -f "/etc/ascend_ub_mode" ]] && has_ub=y
    [[ -f "/etc/ascend_pcie_mode" ]] && has_pcie=y
 
    if [[ "${has_ub}" = "${has_pcie}" ]]; then
        log "[ERROR]ascend mode conflict: ub=${has_ub}, pcie=${has_pcie}"
        exit 1
    fi
 
    local csv_path="$sourcedir/../filelist.csv"
    if [ "${PACKAGE_TYPE}" != "run" ]; then
        csv_path="$targetdir/script/filelist.csv"
    fi
 
    if [[ "${has_pcie}" = "y" ]]; then
        if [[ -d "$sourcedir/host_driver_binary/pcie" ]]; then
            rm -rf "$sourcedir/host_driver_binary/ub" && find "$sourcedir/host_driver_binary/pcie" -mindepth 1 -maxdepth 1 -exec mv -t "$sourcedir/host_driver_binary/" {} + && rmdir "$sourcedir/host_driver_binary/pcie"
        fi
        if [[ -f "${csv_path}" ]]; then
            sed -i '/copy,driver\/host_ub\//d; /copy,driver\/lib64_ub\//d' "${csv_path}"
            sed -i '/specific_func_ub\.inc/d' "${csv_path}"
        fi
        if grep -q "FEATURE_HD_CONNECT_IS_UB" "$sourcedir"/script/feature.conf; then
            sed -i 's/FEATURE_HD_CONNECT_IS_UB=.*/FEATURE_HD_CONNECT_IS_UB=n/' "$sourcedir/script/feature.conf"
            feature_hd_connect_is_ub=n
        fi
    else
        rm -rf "$sourcedir/host" && cp -r "$sourcedir/host_ub" "$sourcedir/host"
        rm -rf "$sourcedir/lib64" && cp -r "$sourcedir/lib64_ub" "$sourcedir/lib64"
        if [[ -d "$sourcedir/host_driver_binary/ub" ]]; then
            rm -rf "$sourcedir/host_driver_binary/pcie" && find "$sourcedir/host_driver_binary/ub" -mindepth 1 -maxdepth 1 -exec mv -t "$sourcedir/host_driver_binary/" {} + && rmdir "$sourcedir/host_driver_binary/ub"
        fi
        if [[ -f "${csv_path}" ]]; then
            sed -i '/copy,driver\/host\//d; /copy,driver\/lib64\//d' "${csv_path}"
            sed -i 's/driver\/host_ub/driver\/host/g; s/driver\/lib64_ub/driver\/lib64/g' "${csv_path}"
            sed -i '/specific_func_ub\.inc/d' "${csv_path}"
        fi
        if grep -q "FEATURE_HD_CONNECT_IS_UB" "$sourcedir"/script/feature.conf; then
            sed -i 's/FEATURE_HD_CONNECT_IS_UB=.*/FEATURE_HD_CONNECT_IS_UB=y/' "$sourcedir/script/feature.conf"
            feature_hd_connect_is_ub=y
        fi
        rm -rf "$sourcedir/script/specific_func.inc" && cp "$sourcedir/script/specific_func_ub.inc" "$sourcedir/script/specific_func.inc"
    fi
}

create_vnpu_cfg() {
    if [ "$installType"x != "devel"x ] && [ "$installType"x != "docker"x ]; then
        if [ ! -f /etc/vnpu.cfg ]; then
            echo "vnpu_config_recover:enable" >> /etc/vnpu.cfg
            echo "[vnpu-config start]" >> /etc/vnpu.cfg
            echo "[vnpu-config end]" >> /etc/vnpu.cfg
            chmod 600 /etc/vnpu.cfg
        fi
    fi
}

chattrDriver() {
    chattr +i "$Driver_Install_Path_Param"/*.sh > /dev/null 2>&1
    chattr -R +i "$Driver_Install_Path_Param"/driver/* > /dev/null 2>&1
    if [ $installType = "docker" ]; then
        if [ -d "$Driver_Install_Path_Param"/driver/script ];then
            chattr -R +i "$Driver_Install_Path_Param"/driver/script/* > /dev/null 2>&1
        fi
        if [ -d "$Driver_Install_Path_Param"/driver/tools ];then
            chattr -R +i "$Driver_Install_Path_Param"/driver/tools/* > /dev/null 2>&1
        fi
        if [ -d "$Driver_Install_Path_Param"/driver/lib64 ];then
            chattr -R +i "$Driver_Install_Path_Param"/driver/lib64/* > /dev/null 2>&1
        fi
        log "[INFO]add chattr for driver docker mode"
    fi
    log "[INFO]add chattr for driver package"
}

updateVersionInfoVersion() {
    if [ "${PACKAGE_TYPE}" = "run" ]; then
        rm -rf "$Driver_Install_Path_Param"/driver/version.info
        cp $sourcedir/../version.info "$Driver_Install_Path_Param"/driver
    fi
    setFileChmod -f 444 "$Driver_Install_Path_Param"/driver/version.info
}

# to change files' mode or owner
changeMode(){
    if [ -d "${Driver_Install_Path_Param}" ]; then
        # /etc/hccn.conf
        if [ ! -f "/etc/hccn.conf" ]; then
            touch "/etc/hccn.conf"
        fi
        setFileChmod -f 640 /etc/hccn.conf
        chown -fh root:root /etc/hccn.conf

        # /lib/
        if [ -f /lib/davinci.conf ];then
            setFileChmod -f 444 /lib/davinci.conf
        fi

        log "[INFO]some files in /etc/ change success"
    fi

    return 0
}

show_path() {
    log "[INFO]target path : $targetdir"
}

update_targetdir() {
    if [ ! -z "$1" ] && [ -d "$1" ];then
        targetdir="$1"
        targetdir="${targetdir%*/}"/driver
    fi
}


device_crl_create() {
    if [ -e "$crldir/$crlFile" ]; then
        if [ -L "$targetdir"/device ]; then
            rm -f "$targetdir"/device >& /dev/null
        fi
        ln -sf "$crldir/$crlFile" "$targetdir"/device >& /dev/null
        log "[INFO]create softlink for $crldir/$crlFile"
    fi
}

load_file_check() {
    local dst_name

    for dst_name in $dst_names
    do
        if [ ! -f "$1"/$dst_name ]; then
            log "[ERROR]host load file("$1"/$dst_name) is missing, failed"
            return 1
        fi
    done
    return 0
}
load_file_rename() {
    if [ -f $1 ] && [ ! -f $2 ];then
        mv $1 $2
    fi
}

device_pcie_load_file_rename() {
    [ ${no_kernel_flag} = y ] && return 0
    [ ${feature_no_device_kernel} = y ] && return 0
    local i
    cd  "$targetdir"/device
    for i in "${!src_names[@]}";
    do
        load_file_rename "${src_names[$i]}" "${dst_names[$i]}"
    done
    cd - >/dev/null

    if [ $feature_crl_check = y ]; then
        device_crl_create
    fi
    load_file_check "$targetdir"/device
    if [ $? -ne 0 ];then
        log "[ERROR]load_file_check $targetdir/device failed"
        return 1
    fi

    log "[INFO]device pcie load files rename success"
    return 0
}

filelist_remove() {
    if [ ! -f $filelist ];then
        return 0
    fi

    while read file
    do
        file=$(echo $file | grep "\[$1\]" | awk '{print $2}')
        local tmp_file=${file##*/}
        ls $sys_path | grep $tmp_file > /dev/null 2>&1
        if [ $? -eq 0 ];then
            rm -rf ${sys_path}/${tmp_file}*
        fi
    done < $filelist
    if [ -e ${sys_path}/drv_vascend.ko ] || [ -e ${sys_path}/drv_vascend.ko.xz ]; then
        rm -rf ${sys_path}/drv_vascend.ko*
    fi
    return 0
}

# set selinux security context for driver ko
chcon_for_selinux(){
    [ $no_kernel_flag = y ] && return 0
    local single_ko
    if getenforce >/dev/null 2>&1;then
        for single_ko in $(echo "${g_kos}" | grep "ko$")
        do
           if ls ${sys_path}/${single_ko}* >/dev/null 2>&1; then
                chcon -t modules_object_t ${sys_path}/${single_ko}* >>/dev/null 2>&1 || log "[INFO]chcon modules_object_t for ${single_ko}: $?"
                setFileChmod -f 440 ${sys_path}/${single_ko}*
           fi
        done
        log "[INFO]restorecon -Rv start"
        restorecon -Rv "$targetdir"/lib64/* >>/dev/null 2>&1
        log "[INFO]restorecon -Rv end"

        if [ -e "${Driver_Install_Path_Param}/driver/tools/${KMSAGENT_CONFIG_ITEM}" ]; then
            chcon -t usr_t "${Driver_Install_Path_Param}/driver/tools/${KMSAGENT_CONFIG_ITEM}" >>/dev/null 2>&1
            log "[INFO]chcon usr_t for kmsagent: $?"
        fi
    fi
    log "[INFO]chcon_for_selinux success"
    return 0
}

pcie_load_path_set() {
    [ ${no_kernel_flag} = y ] && return 0

    echo DAVINCI_HOME_PATH="${targetdir%/*}" > /lib/davinci.conf
    if [ $? -ne 0 ];then
        log "[ERROR]echo DAVINCI_HOME_PATH=${targetdir%/*} > /lib/davinci.conf failed"
        return 1
    fi

    # just for sw_64
    if [ "$(arch)" == "sw_64" ]; then
        echo "IRQ_RES_GEAR=4" >> /lib/davinci.conf || \
            { log "[ERROR]echo IRQ_RES_GEAR to /lib/davinci.conf failed" && return 1; }
    fi

    log "[INFO]show /lib/davinci.conf :"`cat /lib/davinci.conf` >>$logFile
    log "[INFO]set /lib/davinci.conf success"

    return 0
}

rand() {
    min=$1
    max=$(($2-$min+1))
    which hexdump >/dev/null 2>&1
    if [ $? -eq 0 ]; then
        num=$(hexdump -n 10 /dev/urandom | cksum | awk -F ' ' '{print $1}')
    else
        num=$(head -n 10 /dev/urandom | cksum | awk -F ' ' '{print $1}')
    fi
    echo $(($num%$max+$min))
    return 0
}

rand_mac() {
    mac=$(rand 0 255)
    mac=$(printf "%02x\n" $mac)
    echo $mac
    return 0
}

pcivnic_mac_conflict_check() {
    conflict=$1
    ifconfig -a | grep "$conflict" >>/dev/null 2>&1
    return $?
}

pcivnic_set_udev_rules() {
    udev_rule_file=/etc/udev/rules.d/70-persistent-net.rules
    ifname=$1
    mac=$2

    if [ ! -f $udev_rule_file ];then
        if [ ! -d /etc/udev/rules.d/ ];then
            mkdir -p /etc/udev/rules.d/
            setFileChmod -f 755 /etc/udev/rules.d/
        fi
        echo '# This is a sample udev rules file that demonstrates how to get udev to' >>$udev_rule_file
        echo '# set the name of net interfaces to whatever you wish.  There is a' >>$udev_rule_file
        echo '# 16 character limit on network device names though, so do not go too nuts' >>$udev_rule_file
        echo '#' >>$udev_rule_file
        echo '# Note: as of rhel7, udev is case sensitive on the address field match' >>$udev_rule_file
        echo '# and all addresses need to be in lower case.' >>$udev_rule_file
        echo '#' >>$udev_rule_file
        echo '# SUBSYSTEM=="net", ACTION=="add", DRIVERS=="?*", ATTR{address}=="00:1f:3c:48:70:b1", ATTR{type}=="1", KERNEL=="eth*", NAME="wlan0"' >>$udev_rule_file
    fi

    # del old
    sed -i 's#'$ifname'#PCIVNIC_TMP_VARIABLE_WILL_DEL#;/PCIVNIC_TMP_VARIABLE_WILL_DEL/d' $udev_rule_file

    # add rule
    echo 'SUBSYSTEM=="net", ACTION=="add", DRIVERS=="?*", ATTR{address}=="'$mac'", ATTR{type}=="1", KERNEL=="end*", NAME="'$ifname'"' >>$udev_rule_file
}

pcivnic_mac_set() {
    [ $no_kernel_flag = y ] && return 0
    conf_file=/etc/d-pcivnic.conf
    mac0="10"
    mac1="1b"
    mac2="54"
    mac3=$(rand_mac)
    mac4=$(rand_mac)

    if [ -f $conf_file ];then
        rm -f $conf_file
    fi

    pcivnic_mac_conflict_check "$mac0:$mac1:$mac2:$mac3:$mac4"
    while [ $? -eq 0 ]
    do
        mac3=$(rand_mac)
        mac4=$(rand_mac)
        pcivnic_mac_conflict_check "$mac0:$mac1:$mac2:$mac3:$mac4"
    done

    echo "# Pcie vnic mac address config file" >>$conf_file
    echo "# Format : device_id mac_address" >>$conf_file

    # mac5 is fixed 0xD3
    mac5="d3"

    dev_id=0
    ifname="endvnic"
    mac_addr="$mac0:$mac1:$mac2:$mac3:$mac4:$mac5"

    echo "$dev_id $mac_addr" >>$conf_file
    pcivnic_set_udev_rules $ifname $mac_addr

    log "[INFO]pcivnic default mac address produce finish"
    return 0
}

progress_bar(){
    local parent_progress=$1 weight=$2 child_progress=$3
    local output_progress
    output_progress=`awk 'BEGIN{printf "%d\n",('$parent_progress'+'$weight'*'$child_progress'/100)}'`
    drvEcho "[INFO]upgradePercentage:${output_progress}%"
    log "[INFO]upgradePercentage:${output_progress}%"
}

delete_tmp_ko_dirs() {
    rm -rf ${targetdir}/host
    if [ "${PACKAGE_TYPE}" != "run" ];then
        rm -rf ${targetdir}/host_driver_binary
    fi
}

# set dracut-cfg for omit-drivers from initrd-img, when new driver install or new kernel install.
set_conf_for_dracut() {
    local ret="" drivers=""
    [ "${no_kernel_flag}" = "y" ] && return 0
    drivers=$(echo $(echo "${g_kos}" | grep ko | awk -F [/.] '{print $(NF-1)}'))

    if which dracut > /dev/null 2>&1; then
        if [ -e /etc/dracut.conf.d ]; then
            echo "# Ascend davinci drivers shouldn't be repacked to initrd-img." > /etc/dracut.conf.d/Ascend-dracut.conf
            echo "omit_drivers+=\" ${drivers} \"" >> /etc/dracut.conf.d/Ascend-dracut.conf
            chmod -f 440 /etc/dracut.conf.d/Ascend-dracut.conf
            log "[INFO]make drivers in dracut-cfg success"
        fi
    fi

    return 0
}

set_modprobe_softdep_conf() {
    [ "${no_kernel_flag}" = "y" ] && return 0
 
    if [ ! -f "${targetdir}"/host/ubdevshm.ko ] && ! modinfo ubdevshm > /dev/null 2>&1; then
        log "[INFO]ubdevshm.ko not found, skip set_modprobe_softdep_conf"
        return 0
    fi
 
    local modprobe_dir="/etc/modprobe.d"
    local conf_file="${modprobe_dir}/ubdevshm.conf"
 
    if [ ! -d "${modprobe_dir}" ]; then
        mkdir -p "${modprobe_dir}" 2>/dev/null
        if [ $? -ne 0 ]; then
            log "[WARNING]mkdir -p ${modprobe_dir} failed, skip set_modprobe_softdep_conf"
            return 0
        fi
        setFileChmod -f 755 "${modprobe_dir}"
    fi
 
    # rewrite idempotently so reinstall/upgrade always reflects current state
    cat > "${conf_file}" 2>/dev/null <<EOF
# Generated by Ascend driver install. Do not edit manually.
# asdrv_svm resolves ubdevshm symbols at runtime via __ka_system_symbol_get,
# so an explicit modprobe softdep is required to ensure ubdevshm is loaded
# before asdrv_svm (depmod cannot infer this dependency from modules.dep).
softdep asdrv_svm pre: ubdevshm
EOF
    if [ $? -ne 0 ]; then
        log "[WARNING]write ${conf_file} failed, skip set_modprobe_softdep_conf"
        return 0
    fi
    setFileChmod -f 440 "${conf_file}"
 
    # make kmod/modprobe pick up the new config immediately
    which depmod >/dev/null 2>&1 && depmod -a > /dev/null 2>&1
 
    log "[INFO]set softdep asdrv_svm pre: ubdevshm in ${conf_file} success"
    return 0
}

clr_hdcd_dir() {
    if [ -d /var/log/npu/hdcd ]; then
       rm -rf /var/log/npu/hdcd &
    fi
}

create_white_proc_cfg() {
    local isA2_driver
    local isA3_driver
    local CONFIG_FILE

    source "${sourcedir}"/script/specific_func.inc
    isA2_driver=$(echo $device_bdf | grep d802)
    isA3_driver=$(echo $device_bdf | grep d803)
    if [[ -z "$isA2_driver" && -z "$isA3_driver" ]]; then
        log "[INFO] this type driver need not create white process config"
        return 0
    fi
    
    CONFIG_FILE="/etc/custom_process.cfg"
    if [[ ! -f "$CONFIG_FILE" ]]; then
        touch "$CONFIG_FILE"
        chmod 644 "$CONFIG_FILE"
    fi
}

add_modules_load_conf() {
    source "${sourcedir}"/script/common_func.inc
    get_os_info
    if [ "${HostOsName}" == "CentOS" ]; then
        echo -e "# Load fat and vfat at boot\nfat\nvfat\nxfs\next4\next3\nmsdos" > /etc/modules-load.d/ascend-fat.conf
        chmod 640 /etc/modules-load.d/ascend-fat.conf
    fi
    if [ ! -z "$is_a3_driver" ]; then
        echo -e "# Load modules at boot\ntc_pcidev" > /etc/modules-load.d/ascend_modules.conf
        chmod 640 /etc/modules-load.d/ascend_modules.conf
    fi
}

check_uname_kernel() {
    uname -a | grep $(uname -r) >>/dev/null 2>&1
    uname_kernel=$?
}

load_ub_mgmt() {
    local ube_mgmt_path=""
    local lock_upgrade_ub_mgmt=""
    if [ -f ${installPathParam}/driver/tools/load_ube_mgmt_pack.sh ];then
        #cp load_ube_mgmt_pack.sh to /usr/bin/load_ube_mgmt_pack.sh
        chattr -i /usr/bin/load_ube_mgmt_pack.sh >& /dev/null
        cp -f ${installPathParam}/driver/tools/load_ube_mgmt_pack.sh /usr/bin/
        setFileChmod -f 550 /usr/bin/load_ube_mgmt_pack.sh
        chattr +i /usr/bin/load_ube_mgmt_pack.sh >& /dev/null
        log "[INFO]copy load_ube_mgmt_pack.sh to usr bin ok"
 
        #mkdir ub_mgmt dir & touch lock_upgrade_ub_mgmt
        ube_mgmt_path="${installPathParam}/driver/ube_mgmt"
        lock_upgrade_ub_mgmt="${installPathParam}/driver/ube_mgmt/upgrade_ube_mgmt_lock"
        if [ ! -d "${ube_mgmt_path}" ]; then
            if mkdir "${ube_mgmt_path}"; then
                log "[INFO]mkdir ube mgmt dir ok"
                if [ ! -e ${lock_upgrade_ub_mgmt} ]; then
                    touch "${lock_upgrade_ub_mgmt}" && chmod 600 "${lock_upgrade_ub_mgmt}" >& /dev/null
                else
                    chmod 600 "${lock_upgrade_ub_mgmt}" >& /dev/null
                fi
            fi
        fi
        chmod 700 "${ube_mgmt_path}" >& /dev/null 
    fi
}

get_connect_type() {
    if [ $feature_hd_connect_is_ub = y ]; then
        connect_type="ub"
    else
        connect_type="pcie"
    fi
}

# start!
installPathParam="$1"
installType="$2"
force="$3"
no_rebuild_flag="$4"
no_kernel_flag=n
percent=0
weight=100

check_ascend_mode
deal_pcie_ub_dir
create_vnpu_cfg
. $sourcedir/script/file_copy.sh
update_targetdir "$installPathParam"
if [ "$installType"x = "devel"x ]; then
    driver_file_copy
    if [ $? -ne 0 ];then
        log "[ERROR]Driver devel package install failed"
        exit 1
    fi
    updateVersionInfoVersion
    log "[INFO]Driver devel package install success!"
    exit 0
fi

if [ "$installType"x = "docker"x ]; then
    no_kernel_flag=y
    log "[INFO]no_kernel_flag value is [$no_kernel_flag]"
fi

show_path
. $sourcedir/script/specific_func.inc

check_is_support_dkms

if [ "${DKMS_SUPPORT}" = "y" ]; then
    if [ "$installType"x != "docker"x ]; then
        . $sourcedir/script/os_adapt.sh
    fi
fi

. $sourcedir/script/specific_func.inc

if [ "${DKMS_SUPPORT}" = "y" ]; then
. $sourcedir/script/dkms_check.sh
drv_dkms_env_check
    if [ $? -ne 0 ];then
        drvColorEcho "[ERROR]\033[31mDrv_dkms_env_check failed, details in : $logFile \033[0m"
        changeMode
        exit 1
    fi
fi

get_connect_type
progress_bar $percent $weight 10
driver_file_copy
if [ $? -ne 0 ];then
    drvColorEcho "[ERROR]\033[31mDrv_file_copy failed, details in : $logFile \033[0m"
    changeMode
    exit 1
fi

progress_bar $percent $weight 30
# cp device_boot_init.sh for drv.
if [ -f ${installPathParam}/driver/tools/device_boot_init.sh ];then
    chattr -i /usr/bin/device_boot_init.sh >& /dev/null
    cp -f ${installPathParam}/driver/tools/device_boot_init.sh /usr/bin/
    setFileChmod -f 550 /usr/bin/device_boot_init.sh
    chattr +i /usr/bin/device_boot_init.sh >& /dev/null
fi
load_ub_mgmt
#check CRL of images
if [ $feature_crl_check = y ]; then
    if [ $no_kernel_flag = n ]; then
        . $sourcedir/script/device_crl_check.sh
        device_images_crl_check && ret=$? || ret=$?
        if [ ${ret} -ne 0 ];then
            if [ ${ret} -eq 2 ]; then
                drvColorEcho "[ERROR]\033[31mThe software signature verification failed because the signature mode used by the software is inconsistent with the current configuration. Currently configured is [${native_pkcs_conf}], details in : $logFile \033[0m"
            else
                drvColorEcho "[ERROR]\033[31mDevice_images_crl_check failed, details in : $logFile \033[0m"
            fi
            log "[ERROR]cur device crl check fail, stop upgrade"
            rm -f ${driverCrlStatusFile}
            exit 1
        else
            log "[INFO]cur device crl check success"
            if [ -e $driverCrlStatusFile ]; then
                rm -f $driverCrlStatusFile
                log "[INFO]rm -f $driverCrlStatusFile success"
            fi

            rm -f /etc/pss.cfg >& /dev/null
            log "[INFO]remove /etc/pss.cfg success"
        fi
    fi
fi

# device load files rename
device_pcie_load_file_rename
if [ $? -ne 0 ];then
    drvColorEcho  "[ERROR]\033[31mDevice_pcie_load_file_rename failed, details in : $logFile \033[0m"
    changeMode
    exit 1
fi

# save install path to /lib/davinci.conf
pcie_load_path_set
if [ $? -ne 0 ];then
    drvColorEcho "[ERROR]\033[31mPcie_load_path_set failed, details in : $logFile \033[0m"
    changeMode
    exit 1
fi
progress_bar $percent $weight 40

# drvier ko auto insmod
. $sourcedir/script/deal_ko.sh
driver_ko_install
if [ $? -ne 0 ];then
    drvColorEcho "[ERROR]\033[31mDriver_ko_install failed, details in : $logFile \033[0m"
    delete_tmp_ko_dirs
    changeMode
    exit 1
fi

# make drivers not repack in initrd-img.
set_conf_for_dracut
# write modprobe softdep so asdrv_svm loads after ubdevshm
set_modprobe_softdep_conf
#to set driver ko for selinux
chcon_for_selinux

# to set boot-items for daemons.
if [ $no_kernel_flag = n ]; then
    "${targetdir}"/../host_servers_setup.sh
    if [ $? -ne 0 ]; then
        drvColorEcho  "[ERROR]\033[31mSet boot-items failed, details in : $logFile \033[0m"
        delete_tmp_ko_dirs
        changeMode
        exit 1
    fi
fi

progress_bar $percent $weight 90
# config pcie vnic mac address
pcivnic_mac_set
changeMode

# ensures data flushing
sync
log "[INFO]The sync is executed."
sleep 1

# check whether the uname -a or -r is customized
check_uname_kernel

# if kos aren't in kernel, it will insmod them manually
if [ $force = y ];then
    log "[INFO]The driver is in forcible installation mode."
    delete_tmp_ko_dirs
elif [ $uname_kernel -ne 0 ];then
    log "[INFO]The kernel version of uname -a and uname -r is inconsistent."
    delete_tmp_ko_dirs
else
    driver_ko_install_manually
    if [ $? -ne 0 ];then
        drvColorEcho  "[ERROR]\033[31mDriver_ko_install_manually failed, details in : $logFile \033[0m"
        delete_tmp_ko_dirs
        changeMode
        exit 1
    fi
fi

clr_hdcd_dir
updateVersionInfoVersion
chattrDriver
if [ "$installType"x != "devel"x -a "$installType"x != "docker"x ]; then
    add_modules_load_conf
fi

# ensures data flushing
sync
log "[INFO]The sync is executed."
sleep 1

if [ "${Driver_Install_Mode}" = "debug" ]; then
    if [ -e /proc/debug_switch ]; then
        echo 1 > /proc/debug_switch
    fi
fi

create_white_proc_cfg
progress_bar $percent $weight 100
exit 0