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
 * Description: header file of hccn_cdev user api
 * Create: 2026-5-23
 */
#ifndef HCCN_U_API_H
#define HCCN_U_API_H

#include <linux/ethtool.h>
#include <linux/ioctl.h>
#include <linux/types.h>

#ifdef __KERNEL__
#include <linux/dcbnl.h>
#include "ubcore_types.h"
#include "ubase_comm_cmd.h"
#include "ubase_comm_stats.h"
#else
#include "urma_types.h"
#include "ubase_cmd_data.h"
#include "shell_cmd_data.h"
#endif

#ifdef __KERNEL__
#define HCCN_UB_MAX_DEV_NAME UBCORE_MAX_DEV_NAME
#define HCCN_UB_MAX_PRIORITY_CNT UBCORE_MAX_PRIORITY_CNT
#define HCCN_UB_MAX_DSCP_NUM UBCORE_MAX_DSCP_NUM
#define HCCN_UB_MAX_PRIO_NUM IEEE_8021QAZ_MAX_TCS
#else
#define HCCN_UB_MAX_DEV_NAME URMA_MAX_DEV_NAME
#define HCCN_UB_MAX_PRIORITY_CNT URMA_MAX_PRIORITY_CNT
#define HCCN_UB_MAX_DSCP_NUM 64U
#define HCCN_UB_MAX_PRIO_NUM PRIORITY_NUM
#endif

#define DEV_USER_CONFIG_NAME_MAX 32

struct hccn_upgrade_lane_data {
    unsigned int die_id;
    unsigned int port_id;
};

struct hccn_flash_cmd_para {
    unsigned int chip_id;
    char name[DEV_USER_CONFIG_NAME_MAX];
    unsigned char *buf;
    unsigned int buf_size;
    int *thread_end_status;
};

struct hccn_tls_enable {
    unsigned int enable;
    unsigned int customer_setting;
    int chip_id;
};

struct hccn_cfg_status {
    int chip_id;
    unsigned int status;
};

enum hccn_deal_detect_ip {
    HCCN_GET_DETECT_IP = 0,
    HCCN_SET_DETECT_IP = 1,
};

struct hccn_dip_info {
    unsigned int flag; // refer to enum hccn_deal_detect_ip
    int chip_id;
    unsigned int dip;
    unsigned int resv;
};

#define KSIGN_RESERV_BYTES_LEN (8U)
#define KSIGN_UAPI_VERSION 1

#define KSIGN_HASH_TYPE_INVALID 0
#define KSIGN_HASH_SHA256 1U
#define KSIGN_HASH_SHA384 2U
#define KSIGN_HASH_SHA512 3U
#define KSIGN_HASH_TYPE_MAX KSIGN_HASH_SHA512
#define KSIGN_HASH_TYPE_MIN KSIGN_HASH_SHA256

static inline bool ksign_is_invalid_hash(__u32 alg)
{
    return (alg < KSIGN_HASH_TYPE_MIN || alg > KSIGN_HASH_TYPE_MAX);
}

struct ksign_inbuf {
    __u32 hash_alg;
    __s32 salt_len;
    __u32 hash_tbs_len;
    __aligned_u64 hash_tbs_ptr;
    __u8 resv[KSIGN_RESERV_BYTES_LEN];
};

struct ksign_outbuf {
    __u32 sign_buf_len; /* input: user output buffer size */
    __u32 sign_len;     /* output: actual signature length */
    __aligned_u64 sign_data_ptr;
    __u8 resv[KSIGN_RESERV_BYTES_LEN];
};

struct hccn_sign_digest {
    __u32 version;
    __u32 flags;
    struct ksign_inbuf in_buf;
    struct ksign_outbuf out_buf;
    __u8 resv[KSIGN_RESERV_BYTES_LEN];
};

struct hccn_udev_info_data {
    char name[HCCN_UB_MAX_DEV_NAME];
    char bus_info[ETHTOOL_BUSINFO_LEN];
};

enum access_imp_type {
    ACCESS_IMP_TYPE_NAME = 1,
    ACCESS_IMP_TYPE_UE,
};

struct hccn_ubase_access_imp {
    union {
        struct {
            char name[HCCN_UB_MAX_DEV_NAME];
            bool is_udma;
        } name_info;
        struct {
            unsigned int die_id;
        } ue_info;
    };
    enum access_imp_type access_type;
    struct ubase_cmd_buf in_cmd;
    struct ubase_cmd_buf out_cmd;
};

struct hccn_ubase_eth_mac_stats {
    char name[HCCN_UB_MAX_DEV_NAME];
    struct ubase_eth_mac_stats stats;
};

struct hccn_priority_info {
    char bus_info[ETHTOOL_BUSINFO_LEN];
    int sl_cnt;
    int sl_map[HCCN_UB_MAX_PRIORITY_CNT];
};

struct hccn_dscp_tc_map {
    uint64_t dscp_bitmap;
    uint8_t vl[HCCN_UB_MAX_DSCP_NUM];
    char dev_name[IFNAMSIZ];
};

struct hccn_prio_tc_map {
    char dev_name[IFNAMSIZ];
    uint8_t map[HCCN_UB_MAX_PRIO_NUM];
};

struct hccn_pfc_enabled {
    char dev_name[IFNAMSIZ];
    char map[HCCN_UB_MAX_PRIO_NUM];
};

struct hccn_upgrade_lane_cfg {
    unsigned int uplane_count;
    unsigned int first_time;
    unsigned int second_time;
    unsigned int third_time;
};

#define HCCN_CAPS_RSA_SIGN (1ULL << 0)

#define HCCN_CDEV_IOC_MAGIC '%'
#define HCCN_CDEV_IOC_GET_UDEV_INFO _IOWR(HCCN_CDEV_IOC_MAGIC, 1, struct hccn_udev_info_data)
#define HCCN_CDEV_IOC_ACCESS_IMP _IOWR(HCCN_CDEV_IOC_MAGIC, 2, struct hccn_ubase_access_imp)
#define HCCN_CDEV_IOC_UPGRADE_LANE _IOWR(HCCN_CDEV_IOC_MAGIC, 3, struct hccn_upgrade_lane_data)
#define HCCN_CDEV_IOC_GET_ETH_MAC_STATS _IOWR(HCCN_CDEV_IOC_MAGIC, 4, struct hccn_ubase_eth_mac_stats)
#define HCCN_CDEV_IOC_DEAL_DIP _IOWR(HCCN_CDEV_IOC_MAGIC, 5, struct hccn_dip_info)
#define HCCN_CDEV_IOC_GET_PRIORITY_INFO _IOWR(HCCN_CDEV_IOC_MAGIC, 6, struct hccn_priority_info)
#define HCCN_CDEV_IOC_SET_DSCP_TC_MAP _IOWR(HCCN_CDEV_IOC_MAGIC, 7, struct hccn_dscp_tc_map)
#define HCCN_CDEV_IOC_SET_PRIO_TC_MAP _IOWR(HCCN_CDEV_IOC_MAGIC, 8, struct hccn_prio_tc_map)
#define HCCN_CDEV_IOC_GET_PFC_MAP _IOWR(HCCN_CDEV_IOC_MAGIC, 9, struct hccn_pfc_enabled)
#define HCCN_CDEV_IOC_SET_PFC_MAP _IOWR(HCCN_CDEV_IOC_MAGIC, 10, struct hccn_pfc_enabled)

#define HCCN_CDEV_IOC_READ_FLASH _IOWR(HCCN_CDEV_IOC_MAGIC, 11, struct hccn_flash_cmd_para)

#define HCCN_CDEV_IOC_SET_CFG_STATUS _IOWR(HCCN_CDEV_IOC_MAGIC, 18, struct hccn_cfg_status)
#define HCCN_CDEV_IOC_GET_CFG_STATUS _IOWR(HCCN_CDEV_IOC_MAGIC, 19, struct hccn_cfg_status)

#define HCCN_CDEV_IOC_SET_TLS_ENABLE _IOWR(HCCN_CDEV_IOC_MAGIC, 22, struct hccn_tls_enable)
#define HCCN_CDEV_IOC_GET_TLS_ENABLE _IOWR(HCCN_CDEV_IOC_MAGIC, 23, struct hccn_tls_enable)

#define HCCN_CDEV_IOC_GET_CAPABILITIES _IOWR(HCCN_CDEV_IOC_MAGIC, 44, unsigned long long)
#define HCCN_CDEV_IOC_RSA_SIGN_DIGEST _IOWR(HCCN_CDEV_IOC_MAGIC, 45, struct hccn_sign_digest)

#define HCCN_CDEV_IOC_SET_UPGRADE_LANE_CFG _IOW(HCCN_CDEV_IOC_MAGIC, 46, struct hccn_upgrade_lane_cfg)
#define HCCN_CDEV_IOC_GET_UPGRADE_LANE_CFG _IOR(HCCN_CDEV_IOC_MAGIC, 47, struct hccn_upgrade_lane_cfg)

#endif // HCCN_U_API_H
