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
 * Description: rdfx ping ops interface statement
 * Create: 2025-11-21
 */
#ifndef RDFX_PING_OPS_H
#define RDFX_PING_OPS_H

#include <netinet/in.h>
#include <net/if.h>
#include "tcpip_cmd_data.h"
#include "ds_data.h"

#define ICMP_SEQU_MAX 3
#define THREAD_MAX_NUM 8
#define THOUSAND 1000
#define TMP_BUF_SIZE 200
#define PERCENT 100
#define RDFX_ICMP_PING_TMOUT 10
#define ICMP_PACKET_LEN sizeof(struct icmphdr)
#define ICMPV6_PACKET_LEN sizeof(struct icmp6_hdr)

#define TRACEROUTE_THREAD_TIMEOUT 500
#define TRACEROUTE_SLEEP_MICROSECOND 10000

struct ping_resource {
    int current_thread_num;
    pthread_mutex_t ping_mutex;
};

struct icmp_pkt_info {
    int chip_id;
    int mtu_size;
    int total_packet_recv_num;
    int total_packet_send_num;
    unsigned short icmp_sequ;
    struct timeval start;
    struct timeval end;
};

enum ping_mode {
    PING_ETH,
    PING_MAX,
};

struct socket_info {
    int socket_fd;
    char *buf;
    int buf_len;
    unsigned int dip;
    unsigned char dip6[MAX_IPV6_NUM];
    unsigned int phy_id;
    enum ping_mode mode;
    char is_same_card;
    unsigned int recv_timeout;
};

enum {
    SUCCESS_NO_ERR = 0x0,

    GET_LOCK_FAIL = 0x100,
    NO_FREE_RESOURCE,

    MALLOC_ERR = 0x200,
    SET_MTU_DISCOVER_ERR,

    BIND_ERR = 0x300,
    OPEN_SOCKET_ERR,

    RECV_DATA_ERR = 0x400,
    RECV_DATA_NO_END_DESCRIPTOR,
    RECV_DATA_OTHER_REPLY,
};

int rdfx_ping6_with_pkt_size_send(struct icmp_pkt_info *send_pkt, struct socket_info *send_cfg);
int rdfx_set_socket_cfg(int chip_id, struct socket_info *socket_cfg, struct command_context *cmd_ctx,
                        struct ping_cmd_args *ping_args);
int rdfx_set_current_thread_num(int chip_id, bool is_free_resource);
int rdfx_ping6_with_pkt_size_recv_handle(struct icmp_pkt_info *recv_pkt, struct socket_info *recv_cfg);
int rdfx_get_ping_info(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf, unsigned int *size_out);
int rdfx_get_traceroute_status(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf,
                               unsigned int *size_out);
int rdfx_get_traceroute_output(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf,
                               unsigned int *size_out);
int rdfx_start_traceroute(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf, unsigned int *size_out);
int rdfx_reset_traceroute(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf, unsigned int *size_out);
#endif // RDFX_PING_OPS_H
