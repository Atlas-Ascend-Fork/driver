/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2025-2025. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#ifndef __DMS_PRODUCT_H__
#define __DMS_PRODUCT_H__

#define DMS_PRODUCT_CMD_NAME "DMS_PRODUCT_CMD_NAME"
#define DMS_SUBCMD_GET_PCIE_ID_INFO_ALL 0
#define DMS_SUBCMD_GET_WORK_MODE 1
// DMS_SUBCMD_GET_VRD_INFO 2 in turing
#define DMS_SUBCMD_GET_PCIE_BANDWIDTH_INFO 3
#define DMS_SUBCMD_GET_HBM_MANUFACTURER_ID 4
#define DMS_SUBCMD_GET_MAINBOARD_ID 5
#define DMS_SUBCMD_GET_HCCS_STATUS 6
#define DMS_SUBCMD_GET_HCCS_BANDWIDTH_INFO 7
#define DMS_SUBCMD_GET_HCCS_LINK_ERROR_INFO 8
#define DMS_SUBCMD_GET_PCIE_LINK_ERROR_INFO 9
#define DMS_SUBCMD_SEND_TO_AO_SYNC 10
#define DMS_SUBCMD_GET_CARD_MULTI_DIE_POLICY 11
#define DMS_SUBCMD_SET_CARD_MULTI_DIE_POLICY 12
#define DMS_SUBCMD_GET_OUTBAND_PCIE_INFO 13
#define DMS_SUBCMD_GET_UTIL_AVERAGE 14
#define DMS_SUBCMD_GET_NPU_BOOT_STATUS 15
#define DMS_SUBCMD_GET_NPU_PROCESS_NAMES 16
#include "ascend_kernel_hal.h"
#include "udis.h"
#include "comm_kernel_interface.h"
#ifdef CONFIG_LLT
static inline void printf_stub(char *format, ...)
{}
#define dms_err printf_stub
#endif

/* 循环buffer配置 */
#define SLEEP_MS_TIME 100                 // 利用率获取查询间隔 100ms
#define UTIL_INFO_RECORD_NUM 40           // buffer最大存储数量 40个
#define MAX_DEVICE_NUM 64                 // 最大设备数 64
#define MAX_PERIOD 4                      // 最大支持查询时间段 4s
#define MAX_UTIL 100                      // 最大利用率 100%
#define SAMPLE_COUNT_INDEX 10             // 输入period转换获取数据个数标识
#define MILLISECONDS_PER_SECOND 1000000UL // 日志打印时间限制转换标识
#define LOG_LIMIT_MS 60000                // 日志打印时间限制 ms
#define UTIL_INFO_KFIFO_SIZE (UTIL_INFO_RECORD_NUM * sizeof(struct dms_util_info)) // 单个buffer空间

struct dms_feature_util_in {
    unsigned int dev_id; // 逻辑id
    int period;          // 利用率查询时间段 1-4的整数
};

struct dms_util_info {
    unsigned int dev_id;      // 逻辑id
    unsigned int aic_util;    // aicore利用率
    unsigned int aiv_util;    // aivector利用率
    unsigned int aicore_util; // 所有AI核心的平均利用率
    unsigned int npu_util;    // NPU芯片利用率
};

struct dms_core_util_info {
    unsigned int core_num;   // aicore数量
    unsigned char core[128]; // 每个core的利用率信息 最多128 aicore
};

struct dms_dev_status {
    unsigned int udevid; // 物理id
    unsigned int status; // 在线状态
};

struct dmanage_pcie_id_info_all {
    unsigned int venderid;    /* 厂商id */
    unsigned int subvenderid; /* 厂商子id */
    unsigned int deviceid;    /* 设备id */
    unsigned int subdeviceid; /* 设备子id */
    int domain;               /* pcie域 */
    unsigned int bus;         /* 总线号 */
    unsigned int device;      /* 设备物理号 */
    unsigned int fn;          /* 设备功能号 */
    unsigned int davinci_id;  /* device id */
    unsigned char reserve[28];
};

#define A2_CARD_BOARD_TYPE_MIN 0x01
#define A2_CARD_BOARD_TYPE_MAX 0x02
#define A2_BOARD_TYPE_SHIFT 4
#define A2_CARD_DEFAULT_MAINBOARD_ID 0xFF

#ifdef CFG_FEATURE_HCCS_BANDWIDTH
#define HCCS_MAX_PCS_NUM 16
#define MS_TO_NS 1000000
#define PROFILING_TIME_HCCS_MAX 1000
#define PROFILING_TIME_HCCS_MIN 1
#define OVERFLOWADD 1
#define DRV_INFO_RESERVED_LEN 4
#define LINK_NUM 8
#define HDLC_LINK_HCCS_NUM 2
#define HCCS_HDLC_REG_SIZE 4
#define HCCS_HDLC0_BASE_ADDR 0x000601910000
#define HCCS_HDLC1_BASE_ADDR 0x000601920000
#define HCCS_HDLC2_BASE_ADDR 0x000601930000
#define HCCS_HDLC3_BASE_ADDR 0x000601940000
#define HCCS_HDLC_REG_MAP_SIZE 0x1100
#define HCCS_HDLC_RETRY_CNT_ADDR 0x1078
#define HCCS_HDLC_CRC_ERR_CNT_ADDR 0x1090
#define HCCS_HDLC_TX_CNT_ADDR 0x10B0
#define HCCS_HDLC_RX_CNT_ADDR 0x10F0

typedef struct {
    int profiling_time;
    unsigned int tx_bandwidth[HCCS_MAX_PCS_NUM];
    unsigned int rx_bandwidth[HCCS_MAX_PCS_NUM];
} hccs_link_bandwidth_t;

typedef struct {
    unsigned int tx_cnt[HCCS_MAX_PCS_NUM];
    unsigned int rx_cnt[HCCS_MAX_PCS_NUM];
    unsigned int crc_err_cnt[HCCS_MAX_PCS_NUM];
    unsigned int retry_cnt[HCCS_MAX_PCS_NUM];
    unsigned int reserve[HCCS_MAX_PCS_NUM * 3];
} hccs_statistic_info;

typedef enum {
    INFO_TRUE = 1,
    INFO_FALSE,
} get_hccs_status;

extern int hal_kernel_get_hardware_info(unsigned int phy_id, devdrv_hardware_info_t *hardware_info);
extern unsigned int hccs_reg_read(unsigned long vir_addr);
int dms_feature_get_hccs_bandwidth_info(void *feature, char *in, u32 in_len, char *out, u32 out_len);
#endif

#ifdef CFG_SOC_PLATFORM_CLOUDV4
#define HBM_MFR_NOTIFIER "hbm_mfr"
int dms_feature_get_hbm_manufacturer_id(void *feature, char *in, u32 in_len, char *out, u32 out_len);
#endif

#ifdef CFG_FEATURE_PCIE_HCCS_BANDWIDTH
#include "agentdrv_profiling.h"
#include "dmc_kernel_interface.h"
#define PROFILING_BYTE_TRANS_TO_MBYTE (1024 * 1024) /* byte to Mbyte */
#define PROFILING_US_TRANS_TO_MS 1000
#define PROFILING_TIME_MAX 2000

#define AGENTDRV_PROF_DATA_NUM 3
typedef struct pcie_link_bandwidth_struct {
    int profiling_time;
    u32 tx_p_bw[AGENTDRV_PROF_DATA_NUM];
    u32 tx_np_bw[AGENTDRV_PROF_DATA_NUM];
    u32 tx_cpl_bw[AGENTDRV_PROF_DATA_NUM];
    u32 tx_np_lantency[AGENTDRV_PROF_DATA_NUM];

    u32 rx_p_bw[AGENTDRV_PROF_DATA_NUM];
    u32 rx_np_bw[AGENTDRV_PROF_DATA_NUM];
    u32 rx_cpl_bw[AGENTDRV_PROF_DATA_NUM];
} pcie_link_bandwidth_t;

extern int agentdrv_pcie_profiling_open(struct prof_peri_para para);
extern int agentdrv_pcie_profiling_sampling(struct prof_peri_para para);
extern int agentdrv_pcie_profiling_close(struct prof_peri_para para);

int dms_feature_get_pcie_bandwidth_info(void *feature, char *in, u32 in_len, char *out, u32 out_len);
#endif

#if (defined(CFG_FEATURE_HBM_MANUFACTURER_ID) && !defined(DCFG_FEATURE_DMS_PRODUCT_HOST))
#define CONNECT_PROTOCOL_PCIE 0
#define CONNECT_PROTOCOL_HCCS 1

#define FULLMESH_CHIP_BASE_ADDR 0x0
#define FULLMESH_CHIP_OFFSET 0x80000000000ULL
#define FULLMESH_DIE_OFFSET 0x10000000000ULL

#define HCCS_CHIP_BASE_ADDR 0x200000000000ULL
#define HCCS_CHIP_OFFSET 0x20000000000ULL
#define HCCS_DIE_OFFSET 0x10000000000ULL

#define CHIP_BASE_ADDR 0x0
#define CHIP_OFFSET 0x200000000000
#define DIE_OFFSET 0x0
#define DEVDRV_LOAD_SRAM_SIZE 0x4ULL
#define MANUFACTURER_ID_ERROR 0xFFFFFFFFU

#if defined(CFG_SOC_PLATFORM_CLOUD_V4)
#define DEVDRV_LOAD_SRAM_ADDR 0xE8000000ULL
#define DEVDRV_MANUFACTURER_ID_OFFSET 0x6BC8CULL

#else
#define DEVDRV_LOAD_SRAM_ADDR 0x402000000ULL
#define DEVDRV_MANUFACTURER_ID_OFFSET 0x39980ULL
#endif
int dms_feature_get_hbm_manufacturer_id(void *feature, char *in, u32 in_len, char *out, u32 out_len);
#endif

#define PCIE_CHIP_BASE_ADDR 0x0
#define PCIE_INFO_ERROR 0xFFFFFFFFU
#define PCIE_OFFSET 0x50
#define PCIE_ADDR_SIZE 0x1000
#define DEVDRV_PCIE_INFO_ADDR 0x024010040000
int dms_feature_get_pcie_info(void *feature, char *in, u32 in_len, char *out, u32 out_len);

#ifdef CFG_FEATURE_HCCS_LINK_ERROR_INFO
#define HDLC0_BASE_ADDR 0x812B1000
#define HDLC_RETRY_CNT_ADDR 0x4A0
#define HDLC_CRC_ERR_CNT_ADDR 0x7C0
#define HDLC_REG_MAP_SIZE 0x1000
#define HCCS_MAX_PCS_NUM 16

struct hccs_statistic_info {
    unsigned int tx_cnt[HCCS_MAX_PCS_NUM];
    unsigned int rx_cnt[HCCS_MAX_PCS_NUM];
    unsigned int crc_err_cnt[HCCS_MAX_PCS_NUM];
    unsigned int retry_cnt[HCCS_MAX_PCS_NUM];
    unsigned int reserve[HCCS_MAX_PCS_NUM * 3];
};

struct hccs_link_err_info_t {
    unsigned int crc_err_cnt;
    unsigned int retry_cnt;
};

extern unsigned int hccs_reg_read(unsigned long vir_addr);
extern int hal_kernel_get_hardware_info(unsigned int phy_id, devdrv_hardware_info_t *hardware_info);
int dms_feature_get_hccs_link_error_info(void *feature, char *in, u32 in_len, char *out, u32 out_len);
#endif

#ifdef CFG_FEATURE_PCIE_LINK_ERROR_INFO
#define SOC_MISC_DEVICE_NUM_MAX 4
#define RAS_PCIE_DFX_LCRC_ERR_NUM 0xA2906050
#define RAS_PCIE_DFX_RETRY_CNT 0xA29060B8
#define PCIE_RAS_REG_SIZE 0x4

struct soc_misc_pcie_link_err_info {
    u32 lcrc_err_cnt;
    u32 retry_cnt;
};

int dms_feature_get_pcie_link_error_info(void *feature, char *in, u32 in_len, char *out, u32 out_len);
#endif

#define NPU_PROCESS_NAME_MAX 16
#define MAX_PROC_NUM_IN_DEVICE 64

struct npu_process_name_info {
    int pid_count;
    int pids[MAX_PROC_NUM_IN_DEVICE];
    char names[MAX_PROC_NUM_IN_DEVICE][NPU_PROCESS_NAME_MAX];
};

int dms_product_init(void);
void dms_product_exit(void);
int devdrv_get_pcie_id_all(void *feature, char *in, u32 in_len, char *out, u32 out_len);
extern int devdrv_get_pcie_id_info(u32 devid, struct devdrv_pcie_id_info *pcie_id_info);
extern int devdrv_manager_container_logical_id_to_physical_id(u32 logical_dev_id, u32 *physical_dev_id, u32 *vfid);
int devdrv_get_hccs_link_status_and_group_id(u32 devid, u32 *hccs_status, u32 hccs_group_id[], u32 group_id_num);
int devdrv_get_hccs_status(void *feature, char *in, u32 in_len, char *out, u32 out_len);
int devdrv_get_mainboard_id(void *feature, char *in, u32 in_len, char *out, u32 out_len);
int dms_feature_get_npu_boot_status(void *feature, char *in, u32 in_len, char *out, u32 out_len);
#ifdef CFG_SOC_PLATFORM_CLOUD_V2
int dms_get_all_util_info(unsigned int devid, struct dms_util_info *util);
int dms_get_util_info_from_udis(unsigned int devid, const char *name, void *buf);
int dms_get_util_average_by_devid(unsigned int dev_id, unsigned int seconds, struct dms_util_info *result);
int dms_feature_get_util_average(void *feature, char *in, u32 in_len, char *out, u32 out_len);
#endif
#endif
