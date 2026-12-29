# ------------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ------------------------------------------------------------------------------------------------------------

set(hccn_tool_list
    main.c
    cmd.c
    cmd_ext.c
    tool_ops.c
    tool_ops_ext.c
    tool_roce.c
    tool_tls.c
    tool_tls_ext.c
    tool_dcqcn.c
    tool.c
    cfg.c
    log.c
    ${DRIVER_CUST_DIR}/network/milan/hccn/host/dsmi/ds_net.c
    ${DRIVER_CUST_DIR}/network/milan/hccn/host/dsmi/ds_net_ext.c
    ${DRIVER_CUST_DIR}/network/milan/hccn/common/hccn_comm.c
    ${DRIVER_CUST_DIR}/network/common_net/file_opt/file_opt.c
    ${DRIVER_CUST_DIR}/network/common_net/network/network_comm.c
)

add_executable(hccn_tool ${hccn_tool_list})
add_dependencies(hccn_tool extract_driver_device_custom)

target_include_directories(hccn_tool PRIVATE
    ${DRIVER_HAL_INC_DIR}
    ${DRIVER_CUST_DIR}/include
    ${DRIVER_CUST_DIR}/network/milan/inc
    ${DRIVER_CUST_DIR}/network/milan/hccn/host/dsmi
    ${DRIVER_CUST_DIR}/network/common_net/include/private/network
    ${DRIVER_CUST_DIR}/network/common_net/include/private/network/log/v1
    ${DRIVER_CUST_DIR}/network/tls_product
    ${DRIVER_CUST_DIR}/network/tls_product/core
    ${DRIVER_CUST_DIR}/network/tls_product/utils
    ${DRIVER_CUST_DIR}/network/milan/hccn/host/tool
    ${DRIVER_CUST_DIR}/network/milan/hccn/host/tool/tool_ext
    ${DRIVER_CUST_DIR}/network/milan/hccn/common
    ${DRIVER_CUST_DIR}/network/common_net
    ${DRIVER_CUST_DIR}/network/common_net/file_opt
    ${DRIVER_CUST_DIR}/network/common_net/network
    ${DRIVER_USER_DIR}/dmc/dsmi/dsmi_product_ext
    ${DRIVER_KERNEL_DIR}/dms/command/ioctl/
    ${DRIVER_USER_DIR}/inc
    ${DRIVER_USER_DIR}/inc/dms
    ${DRIVER_USER_DIR}/msnpureport/inc/slog
)

target_compile_options(hccn_tool PRIVATE
    -fPIC -rdynamic -fno-strict-aliasing -fsigned-char -fno-common)

target_link_libraries(hccn_tool PRIVATE
    $<BUILD_INTERFACE:mmpa_headers>
    c_sec
    drvdsmi_host
    mmpa
    ascend_hal
    -Wl,--no-whole-archive
    tls_product
    ascend_kms
    ssl
    crypto
    rt
    dl
    m
)

target_link_directories(hccn_tool PRIVATE 
    ${CMAKE_BINARY_DIR}/lib/lib64/common
    ${CMAKE_BINARY_DIR}/lib/lib64/driver
)

target_compile_definitions(hccn_tool PRIVATE
    DRV_HOST
    NETWORK_HOST
    HCCN_TOOL_SHOW_EXT
    HCCN_TOOL_ADAPT_IPV6
    HCCN_TOOL_ADAPT_DEV_16P
    HCCN_TOOL_SHOW_EXT_STAT
    $<$<STREQUAL:${ASCEND910_93_EX},true>:HCCN_TOOL_SHOW_EXT_V2>
    OPENSSL_SUPPRESS_DEPRECATED
)

install(TARGETS hccn_tool
    RUNTIME DESTINATION ${INSTALL_RUNTIME_DIR} OPTIONAL
)
