# ------------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ------------------------------------------------------------------------------------------------------------
set(dsmi_list
    lib/dsmi_network.c
    lib/dsmi_cfg_ops.c
    lib/ds_net_interface.c
    lib/dsmi_common.c
    lib/dsmi_network_stub.c
    udma/dsmi_ubping.c
    xsfp/dsmi_optical.c
    ${DRIVER_CUST_DIR}/network/common_net/file_opt/file_opt.c
)
add_library(dsmi_network SHARED ${dsmi_list})
add_dependencies(dsmi_network extract_driver_device_custom)

target_include_directories(dsmi_network PRIVATE
    ${DRIVER_HAL_INC_DIR}
    ${DRIVER_CUST_INC_DIR}
    ${DRIVER_CUST_DIR}/network/common_net
    ${DRIVER_CUST_DIR}/network/common_net/include/private
    ${DRIVER_CUST_DIR}/network/common_net/include/private/utils
    ${DRIVER_CUST_DIR}/network/common_net/include/private/network
    ${DRIVER_CUST_DIR}/network/common_net/include/private/network/log/v2
    ${DRIVER_CUST_DIR}/network/common_net/file_opt
    ${DRIVER_CUST_DIR}/network/tls_product
    ${DRIVER_CUST_DIR}/network/tls_product/core
    ${DRIVER_CUST_DIR}/network/tls_product/utils
    ${DRIVER_CUST_DIR}/network/david/inc
    ${DRIVER_CUST_DIR}/network/david/inc/urma
    ${DRIVER_CUST_DIR}/network/david/common
    ${DRIVER_CUST_DIR}/network/david/hccn/common
    ${DRIVER_CUST_DIR}/network/david/hccn/host/tool/lib
    ${DRIVER_CUST_DIR}/network/david/hccn/host/tool/npu
    ${DRIVER_CUST_DIR}/network/david/hccn/host/tool/port
    ${DRIVER_CUST_DIR}/network/david/hccn/host/tool/udma
    ${DRIVER_CUST_DIR}/network/david/hccn/host/tool/xsfp
    ${DRIVER_CUST_DIR}/network/david/hccn/host/dsmi/lib
    $<IF:$<STREQUAL:${ENABLE_UBE},true>,/usr/include/ub/umdk/urma,${DRIVER_CUST_DIR}/network/inc/ascend950/urma>
    ${DRIVER_USER_DIR}/inc
    ${DRIVER_USER_DIR}/inc/dmc
    ${DRIVER_USER_DIR}/inc/mmpa/
    ${DRIVER_USER_DIR}/dmc/dsmi/include
    ${DRIVER_USER_DIR}/dmc/device_monitor/include/
    ${DRIVER_USER_DIR}/dmc/device_monitor/lib/include/
    ${DRIVER_USER_DIR}/msnpureport/inc/slog
    ${DRIVER_KERNEL_DIR}/dms/command/ioctl/
)

target_compile_definitions(dsmi_network PRIVATE
    DRV_HOST
    COMM_ERR_FULL
)

target_compile_options(dsmi_network PRIVATE
    -fvisibility=hidden -fPIC -fstack-protector-strong
)

target_link_options(dsmi_network PRIVATE
    -s -Wl,-z-relro,-z,now,-z,noexecstack
)

target_link_libraries(dsmi_network PRIVATE
    c_sec
    drvdsmi_host
    ascend_hal
    cmscbb
    mbedcrypto
    mbedx509
    mbedtls
    -Wl,--no-whole-archive
    -lrt
    -ldl
)

target_link_directories(dsmi_network PRIVATE 
    ${CMAKE_BINARY_DIR}/lib/lib64/common
    ${CMAKE_BINARY_DIR}/lib/lib64/driver
)

install(TARGETS dsmi_network
    LIBRARY DESTINATION ${INSTALL_LIBRARY_DIR} OPTIONAL
)