/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
/*
 * Create: 2025-10-09
 */
#ifndef RDFX_COMM_H
#define RDFX_COMM_H

#include <stdbool.h>
#include <stdint.h>
#include <sys/time.h>
#include <sys/types.h>
#include <pthread.h>
#include <unistd.h>
#include <errno.h>
#include "ds_data.h"
#include "hccn_log.h"
#include "hccn_comm.h"
#include "rdfx_ping_ops.h"
#include "rdfx.h"

#define RETURNED_VALUE "__returned_value_"

#define TV_FIVE_HUND_USEC 500
#define TV_ONE_THOUSD_USEC 1000
#define TV_ONE_THOUSD_MSEC 1000

#define US_PRE_SECOND 1000000
#define US_PRE_MSECOND 1000
#define MS_PRE_SECOND 1000

#define FAST_CHECK_TIME (1000 * 1000) // us
#define SLOW_CHECK_TIME (2500 * 1000) // us

#define RDFX_PING_DSCP_0 0
#define RDFX_DSCP_MASK 0x3f
#define RDFX_DSCP_OFF 2

#define RDFX_CMD_LEN 256
#define RDFX_CMD_MAX_LEN 1024

#define RDFX_TROUTE_DATA 18432 // 72 * 256

#define RDFX_BUF_LEN 256
#define RDFX_BUF_MAX_LEN 2000

#define MAX_G_RDFX_RWLOCK 4
#define RDFX_CHIP_ID_MAX 4
#define RDFX_PHY_ID_MAX 16
#define RDFX_UDIE_ID_MAX 2
#define RDFX_PORT_ID_MAX 20

#define RDFX_SEQ_MASK 0xffff

#define BUCKET_DEPTH (1024 * 2)
#define TOKEN_RATE 1 /* 1 tokens per 1ms */

#define MAX_TIMEOUT_MS 1000
#define MAX_PKT_NUM 128

#define ICMP_DATA_LEN sizeof(unsigned int)
#define UDP_ICMP_PACKET_LEN (ICMP_DATA_LEN + ICMP_PACKET_LEN)

#define MAX_RESULT_CYCLE 3

#define RDFX_FD_INVALID (-1)

#define THREAD_ERR_EXIT_TIME (15 * 1000)
#define THREAD_ERR_EXIT_CYCLE (THREAD_ERR_EXIT_TIME / 1000)

enum rdfx_detect_result {
    RDFX_DETECT_OK = 0,
    RDFX_DETECT_SOCK_FAIL = 1,
    RDFX_DETECT_RECV_TIMEOUT = 2,
    RDFX_DETECT_UNREACH = 3,
    RDFX_DETECT_TIME_EXCEEDED = 4,
    RDFX_DETECT_FAULT = 5,
    RDFX_DETECT_INIT = 6,
    RDFX_DETECT_THREAD_ERR = 7,
    RDFX_DETECT_IP_SET = 8,
    RDFX_DETECT_MAX = 9,
};

enum rdfx_thread_status {
    RDFX_THREAD_INIT = 0,
    RDFX_THREAD_RUNNING = 1,
    RDFX_THREAD_DEINIT = 2,
    RDFX_THREAD_INIT_ERR = 3,
    RDFX_THREAD_REINIT_ERR = 4,
};

struct traceroute_run_info {
    enum traceroute_status status;
    bool thread_started_signal;
    char inbuf[RDFX_BUF_MAX_LEN];
    unsigned size_in;
    char output_buffer[RDFX_TROUTE_DATA];
    size_t size_out;
    int chip_id;
};

static inline uint64_t rdfx_arm64_cntvct(void)
{
#ifndef CONFIG_LLT
    uint64_t tsc;
    asm volatile("mrs %0, cntvct_el0" : "=r"(tsc));
    return tsc;
#else
    struct timeval now;
    (void)gettimeofday(&now, NULL);

    return now.tv_sec;
#endif
}

static inline uint64_t rdfx_arm64_cntfrq(void)
{
#ifndef CONFIG_LLT
    uint64_t freq;
    asm volatile("mrs %0, cntfrq_el0" : "=r"(freq));
    return freq;
#else
    return 1;
#endif
}

static inline void rdfx_time_interval(struct timeval *end_time, const struct timeval *start_time, long *msec)
{
    // if low position is sufficient, then borrow one from the high position
    if (end_time->tv_usec < start_time->tv_usec) {
        end_time->tv_sec -= 1;
        end_time->tv_usec += US_PRE_SECOND;
    }

    *msec = (end_time->tv_sec - start_time->tv_sec) * MS_PRE_SECOND +
            (end_time->tv_usec - start_time->tv_usec) / US_PRE_MSECOND;
    *msec = (*msec < 0) ? 0 : *msec;
}

#define RDFX_PTHREAD_MUTEX_DESTROY(mutex)                                        \
    do {                                                                         \
        int ret_destroy = pthread_mutex_destroy(mutex);                          \
        if (ret_destroy != 0) {                                                  \
            hccn_warn("pthread_mutex_destroy unsuccessful ret:%d", ret_destroy); \
        }                                                                        \
    } while (0)

#define RDFX_CLOSE_RETRY_FOR_EINTR(fd)                                            \
    do {                                                                          \
        int ret_;                                                                 \
        do {                                                                      \
            ret_ = close(fd);                                                     \
            if (ret_ < 0) {                                                       \
                hccn_warn("close filedscp:%d unsuccessful, errno:%d", fd, errno); \
            }                                                                     \
        } while ((ret_ < 0) && (errno == EINTR));                                 \
        fd = -1;                                                                  \
    } while (0)

#define RDFX_PTHREAD_MUTEX_LOCK(mutex)                                          \
    do {                                                                        \
        int rdfx_ret = pthread_mutex_lock(mutex);                               \
        if (rdfx_ret != 0) {                                                    \
            hccn_warn("pthread_mutex_lock unsuccessful rdfx_ret:%d", rdfx_ret); \
        }                                                                       \
    } while (0)

#define RDFX_PTHREAD_MUTEX_UNLOCK(mutex)                                          \
    do {                                                                          \
        int rdfx_ret = pthread_mutex_unlock(mutex);                               \
        if (rdfx_ret != 0) {                                                      \
            hccn_warn("pthread_mutex_unlock unsuccessful rdfx_ret:%d", rdfx_ret); \
        }                                                                         \
    } while (0)

#define RDFX_CHECK_SET_RWLOCK_RETURN_VAL(ret)                    \
    do {                                                         \
        if ((ret) != 0) {                                        \
            hccn_err("set pthread rwlock failed rtval:%d", ret); \
            return (ret);                                        \
        }                                                        \
    } while (0)

#define RDFX_CHECK_CHIP_ID(chip_id)                                                            \
    do {                                                                                       \
        if ((chip_id) >= (RDFX_CHIP_ID_MAX) || (chip_id) < 0) {                                \
            hccn_err("chip_id:%d is invalid! expect [0]-[%d]", chip_id, RDFX_CHIP_ID_MAX - 1); \
            return (-1);                                                                       \
        }                                                                                      \
    } while (0)

#define RDFX_FILL_AUTH(_dev_id, _host_root, _run_env)                          \
    (struct dev_pri_auth)                                                      \
    {                                                                          \
        .dev_id = (_dev_id), .host_root = (_host_root), .run_env = (_run_env), \
    }

#define RDFX_FILL_INFO(_rdfx_info, _inbuf, _size_in, _outbuf, _size_out) \
    do {                                                                 \
        (_rdfx_info).inbuf = (_inbuf);                                   \
        (_rdfx_info).size_in = (_size_in);                               \
        (_rdfx_info).outbuf = (_outbuf);                                 \
        (_rdfx_info).size_out = (_size_out);                             \
    } while (0)

#define RDFX_FILL_PARA(_para, _chip_id, _udie_id, _port_id) \
    do {                                                    \
        (_para).chip_id = (_chip_id);                       \
        (_para).udie_id = (_udie_id);                       \
        (_para).port_id = (_port_id);                       \
    } while (0)

enum ds_run_env_auth {
    HCCN_RUN_PHY = 0,
    HCCN_RUN_VIR = 1,
    HCCN_RUN_NONPHY_NOVIR = 2,
};

enum ds_user_auth {
    HCCN_RUN_NONROOT = 0,
    HCCN_RUN_ROOT = 1,
};

struct rdfx_info {
    const char *inbuf;
    unsigned int size_in;
    char *outbuf;
    unsigned int *size_out;
};

typedef int (*shell_pre_proc_func)(int chip_id, const char *inbuf, unsigned int size_in, char *shell_cmd);
typedef int (*shell_post_proc_func)(int chip_id, char *shell_result, struct rdfx_info *info);
struct shell_cmd_ops {
    enum ds_cmd_opcode cmd;
    shell_pre_proc_func pre_proc;
    shell_post_proc_func post_proc;
    bool is_wrlock_flag;
    enum ds_user_auth host_user;
    enum ds_run_env_auth run_env;
    bool check_link_status;
};

typedef int (*tcpip_handler_func)(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf,
                                  unsigned int *size_out);
struct tcpip_cmd_ops {
    enum ds_cmd_opcode cmd;
    tcpip_handler_func tcpip_op;
    bool is_wrlock_flag;
    enum ds_user_auth host_user;
    enum ds_run_env_auth run_env;
};

typedef int (*rdfx_type_handler_func)(struct dev_pri_auth *auth, enum ds_cmd_opcode cmd, struct rdfx_info *info,
                                      bool enable_lock);
struct network_type_ops {
    enum ds_cmd_opcode cmd;
    rdfx_type_handler_func rdfx_type_op;
};

struct rdfx_pkt {
    unsigned int chip_id;
    bool use;
    unsigned int result;
    unsigned short seq;
    unsigned int finish;
    struct timeval start;
    struct timeval end;
};

struct rdfx_op_sec {
    struct timeval t_last;
    unsigned long long token_num;
};

struct rdxf_buf_info {
    char *buff;
    unsigned int offset;
    pid_t host_tid;
    unsigned int buff_len;
    pid_t pid;
    time_t last_active_time; /* 最后活跃时间，用于超时回收 */
};

#define MAX_CONCURRENT_CMD 4
#define RDFX_CHAN_TIMEOUT_SEC 30 /* 通道超时时间（秒），超时后可被新命令回收 */
#define RDFX_INVALID_CHAN (-1)   /* 无效通道索引 */

struct rdfx_cb {
    unsigned int chip_id;
    int sockfd;
    int thread_status;
    unsigned int dip;
    unsigned short seq;

    struct rdfx_op_sec op_sec;

    struct timeval last_time;
    struct timeval last_heart_time;
    struct timeval last_cert_check_time;

    uint64_t last_heart_cycles;

    pthread_mutex_t detect_lock;
    pthread_mutex_t heart_lock;
    pthread_mutex_t cfg_lock;
    pthread_mutex_t chan_lock[MAX_CONCURRENT_CMD]; /* 每通道独立锁，用于四通道并发 */

    struct rdfx_pkt pkt[MAX_PKT_NUM];
    struct rdxf_buf_info recv_cfg[MAX_CONCURRENT_CMD];
    struct rdxf_buf_info send_cfg[MAX_CONCURRENT_CMD];

    int tmp_res[MAX_RESULT_CYCLE];
    int tmp_seq[MAX_RESULT_CYCLE];
    int result; // 0:reach  1:unreach
    pthread_t tid;
};
#endif // RDFX_COMM_H