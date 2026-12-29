/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or
 * modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 *
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS
 * SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT
 * NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of
 * the software repository for the full text of the License.
 */
/*
 * Description: hccn_tool -> rdfx.so -> IMP
 * Create: 2026-08-23
 */
#ifndef COMM_DIAGNOSTIC_H
#define COMM_DIAGNOSTIC_H

#include "comm_channel.h"

enum diagnostic_mode_op_t {
    DIAGNOSTIC_OP_INVALID = 0,
    DIAGNOSTIC_DISABLE = 1,
    DIAGNOSTIC_ENABLE = 2,
};
enum diagnostic_obj_op_t {
    DIAGNOSTIC_OBJ_OP_INVALID = 0,
    DIAGNOSTIC_OBJ_READ = 1,
    DIAGNOSTIC_OBJ_WRITE = 2,
};

enum diagnostic_obj_t {
    DIAGNOSTIC_OBJ_INVALID = 0,
    DIAGNOSTIC_OBJ_XSFP = 1,
    DIAGNOSTIC_OBJ_CPLD = 2,
};

#define MAX_REG_PAGE (255)
#define MAX_REG_OFF_PAGE_0 (255)
#define MIN_REG_OFF_PAGE_N (128)
#define ELABEL_START_REG_OFF_PAGE_0 (118)
#define ELABEL_END_REG_OFF_PAGE_0 (125)

#define DIAG_MODE_DURATION_MIN_DEFAULT 60
#define DIAG_MODE_ONE_MIN 60
#define TIME_S_2_NS (1000000000ULL)
#define DIAG_INVALID_INDEX (-1)
#define MAX_REG_CNT_READ (128)
#define MIN_REG_CNT_WRITE (1)
#define MAX_REG_CNT_WRITE (4)
#define DIAG_BITS_PER_BYTE (8)
#define MAX_REG_VAL (0xFFFFFFFF)
struct diagnostic_object_cfg_t {
    enum diagnostic_obj_t object;
    int optical_index; // 该入参中间过程会被修改
    unsigned char reg_val[MAX_REG_CNT_WRITE];
    unsigned int reg_val_set;
    enum diagnostic_obj_op_t i2c_mode;
    int reg_page;
    int reg_off;
    int reg_cnt;
};

// 保存命令行参数
struct diagnostic_cfg_t {
    struct diagnostic_object_cfg_t optical_cfg;
    int duration_min;
    enum diagnostic_mode_op_t is_enabled;
};

struct imp_diag_mode_info_t {
    enum diagnostic_mode_op_t is_enabled; // 查询时使用：ON/OFF
    unsigned long long remaining_ns;      // 查询时返回：剩余时间（纳秒）
    int configured_duration_min;          // 查询时返回：配置时长
    unsigned long long last_update_time;
};

// 参考tool_ext.h
// 用于打印读取到的寄存器值
struct xsfp_access_params_t {
    unsigned char page_idx;   // Page Index
    unsigned char reg_offset; // 寄存器偏移
    unsigned char reg_size;   // 读写大小（字节）
    unsigned char guest_mode; // 代理标记，主DIE收到代理的光模块访问请求时，会确认对方的诊断模式
    unsigned char reg_value[XSFP_PAGE_REG_MAX_LENGTH]; // 寄存器值
};

#define DIAG_CPLD_MAX_LEN 25
struct cpld_access_params_t {
    unsigned char val[DIAG_CPLD_MAX_LEN];
};

struct i2c_access_params_t {
    unsigned char i2c_mode;               // I2C 读/写
    unsigned char slave_obj;              // 枚举类型，如 SLAVE_XSFP, SLAVE_CPLD
    unsigned char result;                 // 执行结果
    union {                               // 后续向下扩展cpld、cdr等
        struct xsfp_access_params_t xsfp; // 光模块访问参数
        struct cpld_access_params_t cpld;
    };
};

#define DIAG_MAX_CHIP_NUM (4)

#define DIAG_CMD_STR "-diagnostic"
#define DIAG_OPT_MODE_STR "-enable"
#define DIAG_OPT_DURATION_STR "-duration"
#define DIAG_OPT_I2C_MODE_STR "-i2c_mode"
#define DIAG_OPT_OBJ_STR "-object"
#define DIAG_OPT_OPTICAL_ID_STR "-optical_id"
#define DIAG_OPT_REG_PAGE_STR "-page"
#define DIAG_OPT_REG_OFFSET_STR "-offset"
#define DIAG_OPT_REG_COUNT_STR "-size"
#define DIAG_OPT_REG_VALUE_STR "-value"

#define DIAG_MODE_ON_STR "on"
#define DIAG_MODE_OFF_STR "off"
#define DIAG_I2C_MODE_READ_STR "read"
#define DIAG_I2C_MODE_WRITE_STR "write"
#define DIAG_OBJ_XSFP_STR "xsfp"
#define DIAG_OBJ_CPLD_STR "cpld" // 后续使用

#endif // COMM_DIAGNOSTIC_H