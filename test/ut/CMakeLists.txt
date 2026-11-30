add_executable(npu_driver_utest
    common/main.cc
    common/boot_status_no_device_test.c
    ${CMAKE_CURRENT_LIST_DIR}/../../src/ascend_hal/dms/board/dms_device_info.c
)

target_include_directories(npu_driver_utest PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/../../pkg_inc
    ${CMAKE_CURRENT_LIST_DIR}/../../src/ascend_hal/msnpureport/inc/libc_sec
    ${CMAKE_CURRENT_LIST_DIR}/../../src/ascend_hal/msnpureport/inc/slog
    ${CMAKE_CURRENT_LIST_DIR}/../../src/ascend_hal/inc
    ${CMAKE_CURRENT_LIST_DIR}/../../src/ascend_hal/inc/dms
    ${CMAKE_CURRENT_LIST_DIR}/../../src/ascend_hal/inc/pbl
    ${CMAKE_CURRENT_LIST_DIR}/../../src/ascend_hal/inc/mmpa_sdk
    ${CMAKE_CURRENT_LIST_DIR}/../../src/ascend_hal/dms/common
    ${CMAKE_CURRENT_LIST_DIR}/../../src/ascend_hal/dms/include
    ${CMAKE_CURRENT_LIST_DIR}/../../src/ascend_hal/dms/drv_devmng
    ${CMAKE_CURRENT_LIST_DIR}/../../src/ascend_hal/dms/drv_devmng/ascend910
    ${CMAKE_CURRENT_LIST_DIR}/../../src/ascend_hal/dmc/dsmi/include
    ${CMAKE_CURRENT_LIST_DIR}/../../src/ascend_hal/inc/config/user_config/cloudv2
    ${CMAKE_CURRENT_LIST_DIR}/../../src/sdk_driver/inc
    ${CMAKE_CURRENT_LIST_DIR}/../../src/sdk_driver/inc/dms
    ${CMAKE_CURRENT_LIST_DIR}/../../src/sdk_driver/inc/mmpa_sdk
    ${CMAKE_CURRENT_LIST_DIR}/../../src/sdk_driver/inc/pbl
    ${CMAKE_CURRENT_LIST_DIR}/../../src/sdk_driver/pbl/dev_urd
    ${CMAKE_CURRENT_LIST_DIR}/../../src/sdk_driver/pbl/uda/command/ioctl
)

target_link_libraries(npu_driver_utest

)

target_compile_definitions(npu_driver_utest PRIVATE
    DMS_UT
    CFG_FEATURE_NO_DEVICE_NO_ERR
    CONFIG_PLATFORM_910B
)

target_compile_options(npu_driver_utest PRIVATE
    -ffunction-sections
    -fdata-sections
)

target_link_options(npu_driver_utest PRIVATE
    -Wl,--gc-sections
)

install(TARGETS npu_driver_utest
    LIBRARY DESTINATION ${INSTALL_LIBRARY_DIR}
)
