# ------------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ------------------------------------------------------------------------------------------------------------

file(GLOB_RECURSE PRODUCT_TOOL_SRCS "${DRIVER_CUST_DIR}/network/david/hccn/host/tool/*.c")
file(GLOB_RECURSE PRODUCT_DSMI_SRCS "$${DRIVER_CUST_DIR}/network/david/hccn/host/dsmi/*.c")

set(hccn_tool_list
    ${PRODUCT_TOOL_SRCS}
    ${DRIVER_CUST_DIR}/network/david/hccn/host/dsmi/lib/dsmi_common.c
    ${DRIVER_CUST_DIR}/network/david/hccn/host/dsmi/xsfp/dsmi_optical.c
    ${DRIVER_CUST_DIR}/network/david/hccn/host/dsmi/udma/dsmi_ubping.c
    ${DRIVER_CUST_DIR}/network/david/hccn/host/dsmi/lib/ds_net_interface.c
    ${DRIVER_CUST_DIR}/network/david/hccn/host/cmscbb_log_stub.c
    ${DRIVER_CUST_DIR}/network/david/common/comm_product.c
    ${DRIVER_CUST_DIR}/network/david/hccn/common/hccn_media_comm.c
    ${DRIVER_CUST_DIR}/network/common_net/file_opt/file_opt.c
    ${DRIVER_CUST_DIR}/network/common_net/network/network_comm.c
)

add_executable(hccn_tool ${hccn_tool_list})
add_dependencies(hccn_tool extract_driver_device_custom)

target_include_directories(hccn_tool PRIVATE
    ${DRIVER_HAL_INC_DIR}
    ${DRIVER_USER_DIR}/dmc/dsmi/include
    ${DRIVER_USER_DIR}/dmc/device_monitor/lib/include
    ${DRIVER_USER_DIR}/dmc/device_monitor/include
    ${DRIVER_KERNEL_DIR}/dms/command/ioctl
    ${DRIVER_CUST_DIR}/include
    ${DRIVER_CUST_DIR}/network/david/inc
    ${DRIVER_CUST_DIR}/network/david/inc/urma
    ${DRIVER_CUST_DIR}/network/common_net/include/network
    ${DRIVER_CUST_DIR}/network/common_net/include/private
    ${DRIVER_CUST_DIR}/network/common_net/include/private/utils
    ${DRIVER_CUST_DIR}/network/common_net/include/private/network
    ${DRIVER_CUST_DIR}/network/common_net/include/private/network/log/v2
    ${DRIVER_CUST_DIR}/dev_prod/user/dsmi_product_ext
    ${DRIVER_CUST_DIR}/network/tls_product
    ${DRIVER_CUST_DIR}/network/tls_product/core
    ${DRIVER_CUST_DIR}/network/tls_product/utils
    ${DRIVER_CUST_DIR}/network/common_net
    ${DRIVER_CUST_DIR}/network/common_net/file_opt
    ${DRIVER_CUST_DIR}/network/common_net/network
    ${DRIVER_CUST_DIR}/network/david/common/
    ${DRIVER_CUST_DIR}/network/david/hccn/common
    ${DRIVER_CUST_DIR}/network/david/hccn/host/tool/lib
    ${DRIVER_CUST_DIR}/network/david/hccn/host/tool/npu
    ${DRIVER_CUST_DIR}/network/david/hccn/host/tool/port
    ${DRIVER_CUST_DIR}/network/david/hccn/host/tool/udma
    ${DRIVER_CUST_DIR}/network/david/hccn/host/tool/xsfp
    ${DRIVER_CUST_DIR}/network/david/hccn/host/dsmi/lib
    ${DRIVER_CUST_DIR}/network/david/hccn/host/dsmi/xsfp
    ${DRIVER_CUST_DIR}/network/david/hccn/device/rdfx/lib
    ${DRIVER_CUST_DIR}/network/david/hccn/device/kernel/manager/hccn_cdev/include/uapi
    ${DRIVER_CUST_DIR}/network/crypt/inc
    ${DRIVER_CUST_DIR}/network/tls_product
    ${DRIVER_CUST_DIR}/network/inc/private/network
    ${DRIVER_CUST_DIR}/network/inc/private/network/log/v2
    $<IF:$<STREQUAL:${ENABLE_UBE},true>,/usr/include/ub/umdk/urma,${DRIVER_CUST_DIR}/network/david/inc/urma>

    ${DRIVER_HAL_INC_DIR}
    ${DRIVER_USER_DIR}/inc
    ${DRIVER_USER_DIR}/inc/dmc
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
    ascend_kms
    tls_product
    crypto
    cmscbb
    mbedcrypto
    mbedx509
    mbedtls
    -Wl,--no-whole-archive
    -lm
    -lrt
    -ldl
)

target_link_directories(hccn_tool PRIVATE
    # avoid libascend_hal linking urma symbol not found issue
    ${CMAKE_INSTALL_PREFIX}/lib
)

target_compile_definitions(hccn_tool PRIVATE
    DRV_HOST
    NETWORK_HOST
    COMM_ERR_FULL
    OPENSSL_SUPPRESS_DEPRECATED
)

target_link_directories(hccn_tool PRIVATE 
    ${CMAKE_BINARY_DIR}/lib/lib64/common
    ${CMAKE_BINARY_DIR}/lib/lib64/driver
)

set(INSTALL_RUNTIME_DIR bin)
install(TARGETS hccn_tool
    RUNTIME DESTINATION ${INSTALL_RUNTIME_DIR} OPTIONAL
)