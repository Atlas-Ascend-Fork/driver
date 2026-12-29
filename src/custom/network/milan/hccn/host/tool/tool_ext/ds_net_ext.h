/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef SRC_DRIVER_NETWORK_HCCN_DSMI_DS_NET_EXT_H
#define SRC_DRIVER_NETWORK_HCCN_DSMI_DS_NET_EXT_H
#include <netinet/in.h>
#include <netinet/ip_icmp.h>
#include "ds_net_struct_ext.h"

#define PERFTEST_FLAG_LEN 200

enum ds_net_opcode_type_ext {
    DS_MIN_CMD_EXT = 0x0080,
    DS_START_PERFTEST = 0x0081,
    DS_GET_PERFTEST_STATUS = 0x0082,
    DS_GET_PERFTEST_REPORT = 0x0083,
    DS_STOP_PERFTEST = 0x0084,
    DS_GET_ETH_SPEED = 0x0085,
    DS_GET_ETH_DUPLEX = 0x0086,
    DS_GET_ETH_SSU_REG = 0x0087,
    DS_GET_SERDES_CTLE_INFO = 0x0088,
    DS_GET_SERDES_DFE_INFO = 0x0089,
    DS_GET_SERDES_FFE_INFO = 0x0090,
    DS_GET_FEC_INFO = 0x0091,
    DS_GET_PCS_INFO = 0x0092,
    DS_IP_RULE_CFG = 0x0093,
    DS_IP_ROUTE_CFG = 0x0094,
    DS_TRIG_GET_CDR_INFO = 0x0095,
    DS_GET_MAC_LANE_INFO = 0x0096,
    DS_GET_CDR_REG_INFO = 0x0097,
    DS_GET_CDR_LOG = 0x0098,
    DS_GET_ADAPT_STATUS_INFO = 0x0099,
    DS_GET_PFC_CFG = 0x009A,
    DS_SET_PFC_CFG = 0x009B,
    DS_GET_TC_CFG = 0x009C,
    DS_SET_TC_CFG = 0x009D,
    DS_GET_CURR_TC_USED = 0x009E,
    DS_PING = 0x009F,
    DS_HCCS_PING = 0x00A0,
    DS_RESET_PERFTEST = 0x0100,
    DS_GET_PRIO_TC_INFO = 0x0101,
    DS_SET_PRIO_TC_INFO = 0x0102,
    DS_SET_FEC_INFO = 0x0103,
    DS_GET_GRATUIT_ARP_INFO = 0x0104,
    DS_SET_GRATUIT_ARP_INFO = 0x0105,
    DS_GET_ROUTE_TABLE_INET6 = 0x0106,
    DS_NEIGH_TABLE_CFG = 0x0107,
    DS_ADD_ROUTE_TABLE_INET6 = 0x0108,
    DS_DELETE_ROUTE_TABLE_INET6 = 0x0109,
    DS_SET_NEIGH_TABLE_CFG = 0x010A,
    DS_SET_CDR_MODE_CMD = 0x010B,
    DS_GET_LINK_DOWN_INFO_CMD = 0x010C,
    DS_GET_TRACEROUTE_INFO = 0x010D,
    DS_START_TRACEROUTE = 0x010E,
    DS_GET_TRACEROUTE_STATUS = 0x010F,
    DS_RESET_TRACEROUTE = 0x0110,
    DS_GET_XSFP_RESET_INFO = 0x0111,
    DS_SET_XSFP_RESET_INFO = 0x0112,
    DS_SET_HOST_INFO = 0x0113,
    DS_UPDATE_ROCE_PORT_IPPAIR = 0x0114,
    DS_CLEAR_ROCE_PORT_IPPAIR = 0x0115,
    DS_GET_ROCE_PORT_IPPAIR = 0x0116,
    DS_GET_EXTRA_STAT_INFO = 0x0117,
    DS_GET_CDR_SNR_CMD = 0x0118,
    DS_SET_NPU_PRBS_FLAG = 0x0119,
    DS_GET_CDR_VERSION_INFO_CMD = 0x011A,
    DS_CLEAR_EXTRA_STAT_INFO = 0x011B,
    DS_GET_DOWNGRADE_LANE_INFO = 0x011C,
    DS_SET_DOWNGRADE_LANE_INFO = 0x011D,
    DS_GET_FEC_ERROR_INFO = 0x011E,
    DS_GET_PFC_D_INFO = 0x011F,
    DS_CLEAR_PFC_DURATION = 0x0120,
    DS_GET_TC_STAT = 0x0121,
    DS_CLEAR_TC_PACKET_STATISTICS = 0x0122,
    DS_GET_SERDES_INFO_STEADY = 0x0123,
    DS_GET_SERDES_INFO_FLASH = 0x0124,
    DS_GET_QPN_LIST = 0x0125,
    DS_GET_QP_CONTEXT = 0x0126,
    DS_SET_ROCE_CW_BAD_CNT_THD = 0x0127,
    DS_GET_ROCE_CW_BAD_CNT_THD = 0x0128,
    DS_SET_PFC_STORM_WATCHDOG = 0x0129,
    DS_GET_PFC_STORM_WATCHDOG = 0x012A,
    DS_GET_PFC_STORM_INFO = 0x012B,
    DS_CLEAR_PFC_STORM = 0x012C,
    DS_DUMP_OPTICAL_INFO_CMD = 0x012D,
    DS_GET_PING_MESH_INFO = 0x012E,
    DS_GET_PING_MESH_STATE = 0x012F,
    DS_STOP_HCCS_PING_MESH = 0x0130,
    DS_START_PING_MESH_TASK = 0x0131,
    DS_HANDLE_CDR_REG = 0x0132,
    DS_SET_OPTICAL_MODE = 0x0133,
    DS_SET_DOWNDELAY = 0x0134,
    DS_GET_DOWNDELAY = 0x0135,
    DS_SET_PRBS_ADAPT_IN_ORDER = 0x0136,
    DS_GET_CDR_RESET_INFO = 0x0137,
    DS_SET_CDR_RESET_INFO = 0x0138,
    DS_SET_MULTI_ROCE_PORTS = 0x0139,
    DS_GET_MULTI_ROCE_PORTS = 0x013A,
    DS_GET_HUYANG_FMEA = 0x013B,
    DS_GET_SCDR_ESD_STATUS = 0x013C,
    DS_SET_DIAGNOSTIC_MODE = 0x013D,
    DS_GET_DIAGNOSTIC_MODE = 0x013E,
    DS_SET_DIAGNOSTIC_I2C_ACCESS = 0x013F,
    DS_GET_DEFAULT_GATEWAY_IPV6 = 0x0140,
    DS_SET_DEFAULT_GATEWAY_IPV6 = 0x0141,
    DS_GET_TC_QOS_INFO = 0x0142,
    DS_SET_TC_QOS_INFO = 0x0143,
    DS_GET_XSFP_SNR_QUERY_INFO = 0x0144,
    DS_SET_XSFP_SNR_QUERY_INFO = 0x0145,
    DS_SET_DEVICE_OFFLINE_NET_DOWN = 0x0146,
    DS_SET_MEM_RESERVE = 0x0148,
    DS_GET_MEM_RESERVE = 0x0149,
    DS_DUMP_INFO = 0x014A,
    DS_GET_NETWORK_HEALTH_ALL = 0x014B,
    DS_MAX_CMD_EXT,
};

#define MAX_CDR_LOG_SIZE (128 * 1024)
#define RDFX_EXT_CMD_MAX_LEN 1024
#define RDFX_EXT_REPLY_MAX_LEN 386000
#define MIN_IP_ROUTE_TAB_IDX 0
#define MAX_IP_ROUTE_TAB_IDX 255
#define MAX_IP_MASK_BIT 32
#define MIN_IP_MASK_BIT 0
#define MIN_IP_VAL 0
#define MAX_IP_VAL 255
#define MAX_PARAM_LEN 50
#define MIN_DEV_ID 0
#ifndef HCCN_TOOL_ADAPT_DEV_16P
#define MAX_DEV_ID 7
#else
#define MAX_DEV_ID 15
#endif
#define MAX_IP_CNT 4
#define IP_INDEX_0 0
#define IP_INDEX_1 1
#define IP_INDEX_2 2
#define IP_INDEX_3 3
#define ARGC_NUM_1 1
#define ARGC_NUM_2 2
#define ARGC_NUM_3 3
#define ARGC_NUM_4 4
#define ARGC_NUM_5 5
#define ARGC_NUM_6 6
#define ARGC_NUM_7 7
#define ARGC_NUM_8 8
#define ARGC_NUM_10 10

#define MAX_TYPE_LEN 20
#define MAX_CDR_LEN 4
#define MAX_CFG_LEN 20

#define ROCE_CMD_MAX_LEN 128
#define MAX_REPORT_LEN 90000
#define MAX_CMD_COUNT 40

#define PERFTEST_START_SUCCESS 1
#define PERFTEST_START_FAIL 2

/**
 * perftest性能测试状态枚举
 */
enum ds_perftest_status {
    PERFTEST_STATUS_DOING = 2,
    PERFTEST_STATUS_DONE = 1,
    PERFTEST_ERROR = 3,
};

#define MAX_PERFTEST_WAITING_TIMES 1600
#define MEM_MIN 3500
#define MEM_STATUS_INIT 0
#define MEM_STATUS_LIMIT 1

#define ETH_SPEED_UNKNOWN 0xFFFF
#define PRIORITY_NUM 8
#ifdef CFG_SOC_PLATFORM_CLOUD_V2
#define PRIORITY_NUM_TOTAL 4 // The number of 910B/C pfc priority queues is 4
#else
#define PRIORITY_NUM_TOTAL 8 // The number of 910A pfc priority queues is 8
#endif

#define TC_NUM 8
#define PFC_CFG_STR_LEN 15

#define PRIO_TC_CFG_STR_LEN 15
#define RDFX_PRIO_TC_STR_LEN 31

#define FEC_MODE_STR_MAX 4
#ifdef CFG_SOC_PLATFORM_CLOUD_V2
#define FEC_MODE_TYPE_MAX 2
#else
#define FEC_MODE_TYPE_MAX 3
#endif

#define IP_ADDR_LEN 24
#define IP6_ADDR_LEN 48
#define STR_NUM_BASE 10
#define MAX_DATA_LEN (65535 - 20 - 8)
#define INBUF_LEN 24
#define INET6_PREFIX_MAX 128
#define PING_INNER_ERROR 100
#define DECIMAL_NUM 1000
#define PERCENT 100
#define THOUSAND 1000
#define MOD_NUM_TWO 2

#define DEVDRV_IPV6_ARRAY_INT_LEN 4
#define DEVDRV_IPV6_ARRAY_LEN 16

#define TRACEROUTE_STATUS_ERROR 2
#define TRACEROUTE_STATUS_RUNNING 1
#define TRACEROUTE_STATUS_NOT_RUNNING 0
#define MAX_TRACEROUTE_WAITING_TIMES 600
#define TRACEROUTE_HCCN_CMD 0
#define TRACEROUTE_DCMI_CMD 1
#define STR_TO_INT_TEN 10
#define VNIC_IP_SERVER_ID 16
#define SDID_SERVER_ID 22
#define RESERVE_NUMBER_EXT 6

struct perftest_cmd_info {
    char type[MAX_TYPE_LEN];
    unsigned long cfg_data;
    unsigned int ipv6_index;
    struct in6_addr in6_ip;
    unsigned int little_mem;
};
struct perftest_curr_stat {
    enum ds_perftest_status status;
    unsigned int free_mem;
};

struct ds_cdr_version_info {
    char hilink_version[MAX_CDR_LEN];
    char riscv_version[MAX_CDR_LEN];
    char model[MAX_CDR_LEN];
    char reset_switch;
    char reserve[MAX_CDR_LEN - 1];
};

struct send_data_info {
    enum ds_net_opcode_type_ext cmd;
    char *in_buf;
    char *out_buf;
    unsigned int size_out;
    unsigned int size_in;
};

#define TOOL_SET_SEND_DATA(_send_data, _cmd, _in_buf, _size_in, _out_buf, _size_out) \
    do {                                                                             \
        (_send_data).cmd = (_cmd);                                                   \
        (_send_data).in_buf = (_in_buf);                                             \
        (_send_data).size_in = (_size_in);                                           \
        (_send_data).out_buf = (_out_buf);                                           \
        (_send_data).size_out = (_size_out);                                         \
    } while (0)

struct param_check_info {
    char *param_name;
    int (*check_func)(char *);
};

struct tc_cfg_set {
    unsigned int tc_buff[TC_NUM];
    unsigned int waterline[TC_NUM];
};

struct tc_cfg_get {
    unsigned int tc_buff[TC_NUM];
    unsigned int up_waterline[TC_NUM];
    unsigned int low_waterline[TC_NUM];
};

struct ping_operate_info {
    unsigned int data_len;
    int ipv6_index;
    unsigned int dip;
    char str_ip[IP_ADDR_LEN];
    char str_ip6[IP6_ADDR_LEN];
};

#define PING_MTU_NUM_MAX 3000
#define PING_PACKET_SIZE_MIN 1792
#define PING_PACKET_SIZE_MAX 3000
#define PING_PACKET_NUM_MIN 1
#define PING_PACKET_NUM_DEFAULT 3
#define PING_PACKET_INTERVAL_MIN 0
#define PING_PACKET_INTERVAL_MAX 10
#define PING_PACKET_TIMEOUT_MIN 1
#define PING_PACKET_TIMEOUT_DEFAULT 10
#define PING_PACKET_TIMEOUT_MAX 20000
#define PING_SDID_INVALID_VALUE 0xFFFFFFFF
#define PING_IP_INVALID_VALUE 0
#define PING_DEVICE_ID_MAX 199
#define PING_CONSTRAINT_VALUE 20000
#define VNIC_IP_HEADER 192
#define FEC_ERROR_COUNT_MAX 15
#define TC_MAX_NUM 8
#define NS_CHANGE_TO_US 1000
#define US_CHANGE_TO_MS 1000

struct ping_parse_param {
    char *param;
    int (*parse_proc)(struct ping_operate_info *operate_info, int *cur, int argc, char **argv);
};

struct ping_parse_ext {
    char *param;
    int (*parse_proc)(hccs_ping_operate_info *operate, int *argc_index, char **argv, int min, int max);
    int min;
    int max;
};

struct ds_ipv6_route_table_value {
    struct in6_addr address;
    unsigned int prefix_length;
    struct in6_addr next_address;
};

struct ds_ipv6_route_table_character {
    char address[INET6_ADDRSTRLEN];
    unsigned int prefix_length;
    char next_address[INET6_ADDRSTRLEN];
};

struct rx_pcs_info {
    unsigned int err_cnt;
    unsigned int err_block_cnt;
    unsigned int e_blk_cnt;
    unsigned int dec_err_blk_cnt;
    unsigned int test_err_cnt;
    unsigned int lane_bip_err_cnt;
};

struct ds_link_down_info {
    struct rx_pcs_info pcs_info;
    unsigned int pcs_link;
    unsigned int mac_link;
    unsigned int rf_lf;
    unsigned int reserve[3]; // reserve filed 3
};

#define MAX_LINK_DOWN_NUMS 5
struct ds_link_down_data {
    struct ds_link_down_info down_info[MAX_LINK_DOWN_NUMS];
    unsigned int down_info_idx;
    unsigned int total_nums;
};

struct dsmi_traceroute_info {
    int max_ttl;
    int tos;
    int waittime;
    int source_port;
    int dest_port;
    unsigned int dip[DEVDRV_IPV6_ARRAY_INT_LEN];
    bool ipv6_flag;
};

union troute_value {
    int *int_value;
    unsigned int *unint_value;
};

struct traceroute_parse_param {
    union troute_value value;
    char *param;
    int min_num;
    int max_num;
    bool is_used;
};

struct ds_extra_statistics_info {
    unsigned long long cw_total_cnt;
    unsigned long long cw_before_correct_cnt;
    unsigned long long cw_correct_cnt;
    unsigned long long cw_uncorrect_cnt;
    unsigned long long cw_bad_cnt;
    unsigned long long trans_total_bit;
    unsigned long long cw_total_correct_bit;
    unsigned long long drop_num;
    unsigned long long pcs_err_count;
    unsigned long long rx_send_app_good_pkts;
    unsigned long long rx_send_app_bad_pkts;
    unsigned int reserved[RESERVE_NUMBER_EXT];
};

struct ds_fec_error_info {
    unsigned long long cw_sym_err_cnt[FEC_ERROR_COUNT_MAX];
    unsigned long long cw_dec_all_cnt;
    unsigned long long cw_fail_err_cnt;
    unsigned long long reserved;
};

struct ds_cw_bad_cnt_thd {
    int chip_id;
    unsigned int cw_bad_cnt_thd;
};

enum ds_ippair_op_type {
    DS_IPPAIR_SET = 0,
    DS_IPPAIR_DEL,
    DS_IPPAIR_BUTT
};

struct ds_roce_port_ippair {
    union {
        struct in_addr ipv4;
        struct in6_addr ipv6;
    } sip;
    union {
        struct in_addr ipv4;
        struct in6_addr ipv6;
    } dip;
    int sip_family; // use address families macros, like AF_INET/AF_INET6
    int dip_family; // use address families macros, like AF_INET/AF_INET6
    int roce_port;  // value 4097- 65535
};

struct ds_update_ippair {
    enum ds_ippair_op_type op;
    struct ds_roce_port_ippair ippair;
};

struct ds_ippair_list {
    int count;
    struct ds_roce_port_ippair ippair[];
};

struct ds_tc_stat_data {
    unsigned long long tc_tx[TC_MAX_NUM];
    unsigned long long tc_rx[TC_MAX_NUM];
    unsigned long long reserved[TC_MAX_NUM];
};

/* 降lane的工作模式 */
#define DOWNGRADE_LANE_NOT_WOKR 0x0
#define DOWNGRADE_LANE_WORK 0x1
/* 实际降Lane的几种状态 */
#define DOWNGRADE_LANE_IDLE 0x0
#define DOWNGRADE_LANE_SUCC 0x1
#define DOWNGRADE_LANE_FAIL 0x2

struct downgrade_lane_info {
    unsigned char master_flag;   /* 主从die标记 */
    unsigned char switch_flag;   /* 用户设置的降lane开关 0:disable; 1:enable */
    unsigned char work_mode;     /* 工作模式 0:not support; 1:support */
    unsigned char filter_time;   /* 滤抖时间 */
    unsigned char actual_status; /* 实际降lane情况:  */
};

int dsmi_start_roce_perftest(int device_id, struct perftest_cmd_info cmd_info[], unsigned int in_len,
                             unsigned int *out);
int dsmi_get_roce_perftest_status(int device_id, unsigned int is_client, struct perftest_curr_stat *perftest_curr);
int dsmi_get_roce_perftest_report(int device_id, unsigned int is_client, char *report, unsigned int len);
int dsmi_stop_roce_perftest(int device_id, unsigned int is_client);
int dsmi_reset_roce_perftest(int device_id, char *report);
int dsmi_get_eth_speed(int logic_id, int *speed);
int dsmi_get_eth_duplex(int logic_id, int *duplex);
int dsmi_get_ssu_reg(int logic_id, unsigned int *reg, unsigned int reg_size);
int dsmi_get_serdes_ctle_info(int logic_id, struct hilink_ctle_data *info);
int dsmi_get_serdes_dfe_info(int logic_id, struct hilink_dfe_data *info);
int dsmi_get_serdes_ffe_info(int logic_id, struct hilink_ffe_data *info);
int dsmi_get_fec_info(int logic_id, int *info);
int dsmi_set_fec_info(int logic_id, char mode);
int dsmi_get_pcs_info(int logic_id, struct hilink_port_info *info);
int dsmi_get_adapt_status_info(int logic_id, int port_id, struct hilink_adapt_status_info *info);
int dsmi_trig_query_cdr_info(int logic_id, struct trig_get_cdr_info *info);
int dsmi_query_mac_lane_cdr_info(int logic_id, struct query_mac_lane_info *info);
int dsmi_get_cdr_reg_info(int logic_id, struct query_cdr_reg_info *info);
int dsmi_send_data(int logic_id, int port_id, struct send_data_info *data_info);
int dsmi_get_pfc_enabled(int logic_id, int port_id, char *pfc_enabled);
int dsmi_set_pfc_enabled(int logic_id, int port_id, char *pfc_enabled, unsigned int priority_num);
int dsmi_get_tc_cfg(int logic_id, int port_id, struct tc_cfg_get *tc_cfg);
int dsmi_set_tc_cfg(int logic_id, int port_id, struct tc_cfg_set *tc_cfg);
int dsmi_get_current_tc_used(int logic_id, int port_id, int tc_id, unsigned int *tc_used);
int dsmi_get_prio_tc_info(int logic_id, int port_id, char *prio_tc);
int dsmi_set_prio_tc_info(int logic_id, int port_id, char *prio_tc, unsigned int priority_num);
int dsmi_ping_fun(int logic_id, int phy_id, char *inbuf, struct ping_operate_info *operate_info, unsigned int pkt_len);
int dsmi_get_gratuitous_arp_info(int logic_id, struct gratuitous_arp_info *info);
int dsmi_set_gratuitous_arp_info(int logic_id, struct gratuitous_arp_info *info);
int dsmi_set_optical_auto_adapt(int logic_id, char *inbuf, unsigned int inbuf_len);
int dsmi_get_route_table_ipv6(int logic_id, int port_id, char *route, unsigned int len);
int dsmi_add_route_table_ipv6(int logic_id, int port_id, struct ds_ipv6_route_table_value *route_param, char *outbuf,
                              unsigned int len);
int dsmi_del_route_table_ipv6(int logic_id, int port_id, struct ds_ipv6_route_table_value *route_param, char *outbuf,
                              unsigned int len);
int dsmi_set_cdr_mode_cmd(int logic_id, int port, struct ds_cdr_mode_info *info);
int dsmi_get_eth_down_data(int logic_id, struct ds_link_down_data *down_data);
int dsmi_get_extra_statistics_info(int logic_id, int port_id, struct ds_extra_statistics_info *info);
int dsmi_clear_extra_statistics_info(int logic_id, int port);
int dsmi_get_fec_error_info(int logic_id, struct ds_fec_error_info *info, int mac_id);
int dsmi_get_traceroute_info(int logic_id, char *troute_info_show, unsigned int info_size, int cmd_type);
int dsmi_get_traceroute_status(int logic_id, int *troute_status);
int dsmi_reset_traceroute(int logic_id, int *troute_reset);
int dsmi_start_traceroute(int logic_id, struct dsmi_traceroute_info *traceroute_info_send, int *troute_start_result);
int dsmi_get_xsfp_reset_info(int logic_id, struct xsfp_reset_info *reset_info);
int dsmi_set_xsfp_reset_info(int logic_id, struct xsfp_reset_info *reset_info);
int dsmi_set_host_info(int logic_id, struct ds_host_info *host_info);
int dsmi_set_roce_port_ippair(int logic_id, int port_id, struct ds_roce_port_ippair *ippair);
int dsmi_del_roce_port_ippair(int logic_id, int port_id, struct ds_roce_port_ippair *ippair);
int dsmi_clear_roce_port_ippair(int logic_id, int port_id);
int dsmi_get_roce_port_ippair(int logic_id, int port_id, struct ds_ippair_list *list);
int dsmi_get_downgrade_lane_info(int logic_id, struct downgrade_lane_info *info);
int dsmi_set_downgrade_lane_info(int logic_id, struct downgrade_lane_info *info);
int dsmi_get_pfc_duration_info(int logic_id, struct pfc_duration_info *info);
int dsmi_clear_pfc_duration(int logic_id, int mode);
int dsmi_get_tc_stat(int logic_id, struct ds_tc_stat_data *stat);
int dsmi_clear_tc_stat(int logic_id);
int dsmi_get_serdes_info_steady(int logic_id, struct ds_serdes_info *serdes_info);
int dsmi_get_serdes_info_flash(int logic_id, struct ds_serdes_info *serdes_info);
int dsmi_get_qpn_list(int logic_id, int port_id, struct ds_qpn_list *list);
int dsmi_get_qp_context(int logic_id, int port_id, unsigned int qpn, char *context);
int dsmi_get_qp_info(int logic_id, int port_id, unsigned int qpn, struct ds_qp_info *qp_info);
int dsmi_set_roce_cw_bad_cnt_thd(int logic_id, unsigned int cw_bad_cnt_thd);
int dsmi_get_roce_cw_bad_cnt_thd(int logic_id, struct ds_cw_bad_cnt_thd *info);
int dsmi_get_cdr_fmea(int logic_id);

enum ds_retimer_type {
    DS_CDR_RETIMER_TYPE_DEFAULT = 0,
    DS_CDR_RETIMER_TYPE_5901,
    DS_CDR_RETIMER_TYPE_HUYANG,
    DS_CDR_RETIMER_TYPE_INVALID,
};

#define CDR_RESET_DELAY_TIME_MAX 60

struct ds_scdr_reset_info {
    int dev_id;                 /**< die ID */
    unsigned char retimer_type; /**< cdr类型, enum ds_retimer_type 类型；当前仅HY支持scdr_reset参数设置查询*/
    unsigned char delay_time;  /**< 延时时间， 范围为[0-60](s)，如果未设置，默认为30*/
    unsigned char reserved[4]; /**< 保留字段 */
};

int dsmi_set_scdr_reset_info(int logic_id, struct ds_scdr_reset_info *info);

struct sds_esd_info {
    unsigned char sds_init_flag; /* 1:sds已经初始化， 0:sds未初始化 */
    unsigned char sds_esd_flag;  /* 1:sds esd pass,  0:sds esd fail. 需结合 sds_init_flag 一起看 */
    unsigned int offset;         /* adc 和 mid code的差值 */
};
#define CDR_ESD_MAX_LANE_NUM 16

struct sds_esd_info_array {
    int dev_id;
    int snr_pass;
    struct sds_esd_info info[CDR_ESD_MAX_LANE_NUM];
};

struct ds_optical_snr_query_info {
    unsigned char switch_status;
    unsigned char snr_support;
    unsigned char master_flag;
};

int dsmi_get_scdr_esd_status_cmd(int logic_id, struct sds_esd_info_array *info, int buf_size);
int dsmi_get_scdr_reset_info(int logic_id, struct ds_scdr_reset_info *info);
int dsmi_operate_diagnostic_mode(int logic_id, struct ds_diag_mode_params *ds_diag_mode_params,
                                 enum ds_net_opcode_type_ext cmd);
int dsmi_operate_tc_qos_info(int logic_id, char *params, size_t len, enum ds_net_opcode_type_ext cmd);
int dsmi_get_optical_snr_query_info(int logic_id, struct ds_optical_snr_query_info *info);
int dsmi_set_optical_snr_query_info(int logic_id, struct ds_optical_snr_query_info *info);
int dsmi_set_device_offline_nic_down_flag(int logic_id, int enable_flag);
#endif
