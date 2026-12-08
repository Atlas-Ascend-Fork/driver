/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef __HCCN_DFX_STRUCT__
#define __HCCN_DFX_STRUCT__

#define OPC_QUERY_OPT_DESC_NUM_0 0x0
/* max "desc" struct num when execute query operation */
#define OPC_QUERY_ADAPT_STATUS_DESC_MAX_NUM 0x6
#define OPC_QUERY_PORT_INFO_DESC_MAX_NUM 0x7
#define OPC_QUERY_SERDES_INFO_DESC_MAX_NUM 0xA
#define OPC_QUERY_MAC_LANE_INFO_DESC_MAX_NUM 0x5
#define OPC_QUERY_CDR_REG_INFO_DESC_MAX_NUM 0x14

/* serdes struct macro */
#define MAX_CTLE_NUM 3
#define MAX_DFE_FIX_TAP_NUM 10
#define MAX_DFE_FLOAT_TAP_NUM 6
/* pcs struct macro */
#define MAC_DFX_INDEX_TWO 2
#define MAC_DFX_INDEX_THREE 3
#define MAC_DFX_INDEX_FOUR 4
#define MAC_DFX_INDEX_EIGHT 8
#define MAC_DFX_INDEX_SIXTEEN 16
#define MAC_DFX_INDEX_THIRTY_EIGHT 38
#define MAC_DFX_INDEX_ONE_HUNDRED_TWENTY_EIGHT 128
#define MAC_DFX_INDEX_FIVE_HUNDRED_TWELVE 512

#define MAX_SERDES_NUM 10
#define DATA_BEGIN_BYTE_0 0
#define DATA_BEGIN_BYTE_1 1
#define DATA_BEGIN_BYTE_5 5
#define GET_FISRT_BYTE_MASK 0xff000000

#define GET_FIRST_BYTE(value) ((((value) & GET_FISRT_BYTE_MASK) >> 24) & 0x000000ff)

#define PCS_DESC_PROC_NUM_2 2
#define PCS_DESC_PROC_NUM_1 1

#define DESC_DATA_INDEX_0 0
#define DESC_DATA_INDEX_1 1

#define MAX_MAC_LANE_INFO_BD_SIZE 5
#define ONE_CMD_MAX_CDR_REG_SIZE 464
#define MAX_MAC_LANE_INFO_SIZE 48
#define CDR_LANE_HEAD_SIZE 24

#define PART_STR_LEN 24
#define PART_TIMES_LEN 16
#define TOTAL_LEN 65
#define CDR_5901 1
#define CDR_QL 2
#define PRI_NUM 8

enum cdr_version_hilink {
    HILINK0 = 0,
    HILINK1 = 1,
    HILINK2 = 2,
    HILINK3 = 3,
};

enum cdr_version_riscv {
    RISCV0 = 0,
    RISCV1 = 1,
    RISCV2 = 2,
    RISCV3 = 3,
};

enum {
    TRIG_SUCCESS,
    IS_UPDATING,
    IS_READING,
};

struct tool_cdr_data {
    int logic_id;
    int phy_id;
    unsigned int op_code;
};

union lane_info_head {
    struct {
        unsigned char flag;
        unsigned char logic_num;
    } info;

    unsigned char data[CDR_LANE_HEAD_SIZE];
};

struct lane_info_data {
    unsigned char mac_logic_lane_id;
    unsigned char tx_cdr_chanel;
    unsigned char rx_cdr_chanel;
    unsigned char tx_cdr_logic_lane_id;
    unsigned char rx_cdr_logic_lane_id;
    unsigned char reserved[3U];
    unsigned int tx_cdr_chanel_size;
    unsigned int tx_cdr_reg_base_offset;
    unsigned int rx_cdr_chanel_size;
    unsigned int rx_cdr_reg_base_offset;
};

struct query_mac_lane_info {
    union lane_info_head head;
    struct lane_info_data data[MAX_MAC_LANE_INFO_BD_SIZE - 1];
};

struct query_cdr_head_info {
    unsigned int start_offset;
    unsigned int size;
    unsigned char cdr_logic_lane_id;
    unsigned char reserved[7U];
};

struct query_cdr_reg_info {
    struct query_cdr_head_info head;
    unsigned char data[ONE_CMD_MAX_CDR_REG_SIZE];
};

struct trig_get_cdr_info {
    unsigned int type;
    unsigned int flag;
};

struct hilink_ctle_data {
    unsigned char ctlebst[MAX_CTLE_NUM];
    unsigned char ctlecmband[MAX_CTLE_NUM];
    unsigned char ctlermband[MAX_CTLE_NUM];
    unsigned char ctleza[MAX_CTLE_NUM];
    unsigned char ctlesqh[MAX_CTLE_NUM];
    unsigned char ctleactgn[MAX_CTLE_NUM];
    unsigned char ctlepassgn;
    unsigned char ctlerefsel;
    unsigned char ctleibiastune;
    unsigned char alos;
    unsigned char lpbk;
};

struct hilink_dfe_data {
    unsigned char dfefxtap[MAX_DFE_FIX_TAP_NUM];
    unsigned char floatingtap[MAX_DFE_FLOAT_TAP_NUM];
};

struct hilink_ffe_data {
    unsigned char pre2;
    unsigned char pre1;
    unsigned char main;
    unsigned char post1;
    unsigned char post2;
};

struct hilink_port_info {
    /* BD0:24 Byte */
    unsigned char vendor_name[MAC_DFX_INDEX_SIXTEEN];
    unsigned int port_type;
    unsigned int port_sub_type;
    /* BD1:24 Byte */
    unsigned int cable_length;
    unsigned char cable_temp;
    unsigned char max_speed;
    unsigned char sfp_type;
    unsigned char rsvd2;
    unsigned int power[MAC_DFX_INDEX_FOUR];
    /* BD2:24 Byte */
    unsigned char an_state;
    unsigned char fec;
    unsigned short speed;
    unsigned int gpio_insert;
    unsigned char alos;
    unsigned char rx_los;
    unsigned char pma_ctrl;
    unsigned int pma_fifo_reg;
    unsigned int pma_signal_ok_reg;
    unsigned int pcs_64_66b_reg;
    unsigned int rf_lf;
    /* BD3 - BD4:24*2 Byte */
    unsigned char pcs_link;
    unsigned char pcs_mac_link;
    unsigned char tx_enable;
    unsigned char rx_enable;
    unsigned int pcs_err_cnt;
    unsigned char eq_data[MAC_DFX_INDEX_THIRTY_EIGHT];
    unsigned char rsvd5[MAC_DFX_INDEX_TWO];
    /* BD5-BD6: */
    unsigned int his_link_machine_state;
    unsigned int cur_link_machine_state;
    unsigned char his_machine_state_data[MAC_DFX_INDEX_ONE_HUNDRED_TWENTY_EIGHT];
    unsigned char cur_machine_state_data[MAC_DFX_INDEX_ONE_HUNDRED_TWENTY_EIGHT];
    unsigned char his_machine_state_length;
    unsigned char cur_machine_state_length;
    unsigned char rsvd6[MAC_DFX_INDEX_FIVE_HUNDRED_TWELVE];
};

enum {
    LINK_STATUS_START = 0,
    LINK_STATUS_ADP_START,
    LINK_STATUS_CDR_ADP,
    LINK_STATUS_MAC_RF_1,
    LINK_STATUS_RESET_DONE_1,
    LINK_STATUS_CTLE_DONE_1,
    LINK_STATUS_MAC_RF_2,
    LINK_STATUS_RESET_DONE_2,
    LINK_STATUS_CTLE_DONE_2,
    LINK_STATUS_MAC_UP,
    LINK_STATUS_OUT,
    MAX_STATUS_NUM,
};

struct err_record {
    unsigned short cur_err_code;
    unsigned short last_err_code;
};

struct status_info {
    unsigned int cnt;
    struct err_record err;
};

struct hilink_adapt_status_info {
    unsigned int start_date;
    unsigned int start_time;
    unsigned int end_date;
    unsigned int end_time;
    unsigned int cur_adapt_status;
    unsigned int last_adapt_status;
    struct status_info status[MAX_STATUS_NUM];
    unsigned int reserved[MAC_DFX_INDEX_EIGHT];
};

#define ARP_ADDR_LEN 20

struct gratuitous_arp_info {
    unsigned short period;
    unsigned short last_time;
    unsigned char enable;
    char ip_addr[ARP_ADDR_LEN];
    char mac_addr[ARP_ADDR_LEN];
};

struct xsfp_reset_info {
    unsigned char max_time;
    unsigned char wait_time;
    unsigned char recovery_time;
};

enum cdr_retimer_type {
    CDR_RETIMER_TYPE_DEFAULT,
    CDR_RETIMER_TYPE_5901,
    CDR_RETIMER_TYPE_QILIAN,
};

#define DEVICE_CDR_LANE_MAX_NUM 4
#define DEVICE_NPU_LANE_MAX_NUM 4

#define CDR_LANE_MAX_NUM 8
struct cdr_snr_info {
    unsigned int retimer_type;
    unsigned int host_snr[CDR_LANE_MAX_NUM];
    unsigned int media_snr[CDR_LANE_MAX_NUM];
    unsigned int his_host_snr[CDR_LANE_MAX_NUM];
    unsigned int his_media_snr[CDR_LANE_MAX_NUM];
};

#define MAX_TC_NUM 8
struct hilink_tc_buff_cfg {
    unsigned int tc_size[MAX_TC_NUM];
    unsigned int waterline[MAX_TC_NUM];
};

#define HOST_NAME_SIZE_MAX 65  // 内核uname()函数中对每个字段的长度定义为65
#define HOST_INFO_SIZE_MAX 325 // 内核定义的5个字段最大长度

struct ds_host_info {
    unsigned char host_name[HOST_NAME_SIZE_MAX];
    unsigned char host_description[HOST_INFO_SIZE_MAX];
};

struct pfc_duration_info {
    unsigned long long tx[PRI_NUM];
    unsigned long long rx[PRI_NUM];
};

#define TOOL_CDR_REG_ADDR_OFFSET 4
#define MAX_SHOW_REG_INFO_COL_NUM 5
#define TOOL_CDR_REG_INFO_MARGIN 15
#define TOOL_CDR_REG_BUF_LEN 256
#define MAX_REG_NUMS 62

#define QL_HIGH_REG_ADDR_MAX 0x080FFFFF
#define QL_HIGH_REG_ADDR_MIN 0x08000000
#define QL_MIDDLE_REG_ADDR_MAX 0x0400FFFF
#define QL_MIDDLE_REG_ADDR_MIN 0x04000000
#define QL_LOW_REG_ADDR_MAX 0x02079FFF
#define QL_LOW_REG_ADDR_MIN 0x02000000

struct scdr_reg_info {
    unsigned int address;
    unsigned int nums;
    unsigned int value[MAX_REG_NUMS];
};

#define HCCN_DFX_STRUCT_H
#endif
