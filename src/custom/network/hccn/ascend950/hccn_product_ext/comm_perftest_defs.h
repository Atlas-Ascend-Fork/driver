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
 * Description: Perftest related definitions for common channel
 * Author: huawei
 * Create: 2026-08-03
 */
#ifndef COMM_PERFTEST_DEFS_H
#define COMM_PERFTEST_DEFS_H

#include <limits.h>

#define SERVER_TYPE 0
#define CLIENT_TYPE 1
#define RESET_TYPE 0
#define TEST_TYPE 1
#define CMD_TYPE_INVALID 0xFF // cmd_type(unsigned char) 的无效值
#define CMD_MAX_LEN 1000
#define PERFTEST_START_SUCCESS 1
#define PERFTEST_START_FAIL 2
#define NUMBER_BASE 10
#define TYPE_NAME_LEN 10
#define DEV_NAME_LEN 64
#define MAX_REPORT_LEN 30000
#define MAX_PERFTEST_TASK_NUM 22        // 最大并发任务数
#define MAX_TASK_CONF_PATH_LEN PATH_MAX // 配置文件路径最大长度
#define TASK_ID_LEN 4                   // task_id 字符串最大长度
#define RESULT_FILE_NAME_LEN 128        // 结果文件名最大长度
#define URMA_PERFTEST_RUN_TIME_MIN 4    // 配置文件中任务执行时间最小值（秒）
#define URMA_PERFTEST_RUN_TIME_MAX 600  // 配置文件中任务执行时间最大值（秒）
#define CONF_S_MIN 1                    // 配置文件中 -s 参数最小值（字节），多任务模式下限制
#define CONF_S_MAX 16777216             // 配置文件中 -s 参数最大值（字节），多任务模式下限制
#define PERFTEST_Y_DEFAULT 2            // 持续打流间隔打印数据默认时间（秒）

enum perftest_cmd_type {
    PERFTEST_CMD_SINGLE = 0, // 单任务模式（原有命令行参数方式）
    PERFTEST_CMD_MULTI = 1,  // 多任务模式（配置文件方式）
    PERFTEST_CMD_RESET = 2,  // 重置模式
};

typedef struct {
    char cmd[CMD_MAX_LEN];
    char type[TYPE_NAME_LEN];
    char dev_name[DEV_NAME_LEN];
    unsigned char cs_type; // client or server
    unsigned char have_param;
    unsigned char ub_type;
    unsigned char cmd_type;
    unsigned int urma_id;
    unsigned int task_id;        // 任务编号（0~17），用于结果文件命名
    enum perftest_cmd_type mode; // 单任务/多任务/重置 模式标识
    unsigned char mode_set;      // 标记 -mode 是否已被设置，用于互斥校验
    unsigned int run_time;       // 全局任务执行时间（秒）
    unsigned int conf_d_val; // 配置文件中用户显式配置的 -D 值（秒），0 表示未显式配置，用于与 run_time 取最小值
} perftest_param_t;

enum perftest_status {
    PERFTEST_STATUS_DONE = 1,
    PERFTEST_STATUS_DOING = 2,
    PERFTEST_STATUS_ERROR = 3,
    PERFTEST_STATUS_RESET = 4,
    PERFTEST_STATUS_FINISH = 5,
};

typedef struct {
    unsigned int server_task_num;                              // server 任务数量
    enum perftest_status server_status[MAX_PERFTEST_TASK_NUM]; // server 任务状态
    unsigned int client_task_num;                              // client 任务数量
    enum perftest_status client_status[MAX_PERFTEST_TASK_NUM]; // client 任务状态
    unsigned int free_mem;                                     // 系统剩余内存（MB）
} perftest_status_t;

typedef struct {
    unsigned int task_num;                         // 实际任务数量（1~18）
    perftest_param_t tasks[MAX_PERFTEST_TASK_NUM]; // 任务参数数组
    unsigned char cs_type;                         // 整体的 cs_type（server/client）
    unsigned int urma_perftest_run_time;           // 全局任务执行时间（秒），参与 -D 最小值计算
} perftest_multi_param_t;

#define MAX_PRIORITY_CNT 16

typedef struct {
    unsigned int max_jetty;
    unsigned int max_jfr;
    unsigned int max_jfs_depth;
    unsigned int max_jfc_depth;
    unsigned int max_jfs_sge;
    unsigned int max_jfr_sge;
    unsigned int max_jfs_rsge;
    unsigned int tp_type[MAX_PRIORITY_CNT];
} perftest_info_t;

#endif /* COMM_PERFTEST_DEFS_H */
