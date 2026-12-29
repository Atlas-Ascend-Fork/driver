/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef __DSMI_NET_INTER_H__
#define __DSMI_NET_INTER_H__

/* the num of ds_port_stat_info pkt stat items */

#define ETH_PKT_STAT_NUM 28
#define NIC_PKT_STAT_NUM 4
#define ROCE_PKT_STAT_NUM 14
/**
 * @ingroup libdsmi
 * struct of network port statistics
 */

struct ds_port_stat_info {
    union {
        struct {
            unsigned long long mac_tx_mac_pause_num;
            unsigned long long mac_rx_mac_pause_num;
            unsigned long long mac_tx_pfc_pkt_num;
            unsigned long long mac_tx_pfc_pri0_pkt_num;
            unsigned long long mac_tx_pfc_pri1_pkt_num;
            unsigned long long mac_tx_pfc_pri2_pkt_num;
            unsigned long long mac_tx_pfc_pri3_pkt_num;
            unsigned long long mac_tx_pfc_pri4_pkt_num;
            unsigned long long mac_tx_pfc_pri5_pkt_num;
            unsigned long long mac_tx_pfc_pri6_pkt_num;
            unsigned long long mac_tx_pfc_pri7_pkt_num;
            unsigned long long mac_rx_pfc_pkt_num;
            unsigned long long mac_rx_pfc_pri0_pkt_num;
            unsigned long long mac_rx_pfc_pri1_pkt_num;
            unsigned long long mac_rx_pfc_pri2_pkt_num;
            unsigned long long mac_rx_pfc_pri3_pkt_num;
            unsigned long long mac_rx_pfc_pri4_pkt_num;
            unsigned long long mac_rx_pfc_pri5_pkt_num;
            unsigned long long mac_rx_pfc_pri6_pkt_num;
            unsigned long long mac_rx_pfc_pri7_pkt_num;
            unsigned long long mac_tx_total_pkt_num;
            unsigned long long mac_tx_total_oct_num;
            unsigned long long mac_tx_bad_pkt_num;
            unsigned long long mac_tx_bad_oct_num;
            unsigned long long mac_rx_total_pkt_num;
            unsigned long long mac_rx_total_oct_num;
            unsigned long long mac_rx_bad_pkt_num;
            unsigned long long mac_rx_bad_oct_num;
        };
        unsigned long long mac_pkt_num[ETH_PKT_STAT_NUM];
    };
#ifdef HCCN_TOOL_SHOW_EXT_STAT
    unsigned long long mac_rx_fcs_err_pkt_num;
#endif
    union {
        struct {
            unsigned long long roce_rx_rc_pkt_num;
            unsigned long long roce_rx_all_pkt_num;
            unsigned long long roce_rx_err_pkt_num;
            unsigned long long roce_tx_rc_pkt_num;
            unsigned long long roce_tx_all_pkt_num;
            unsigned long long roce_tx_err_pkt_num;
            unsigned long long roce_cqe_num;
            unsigned long long roce_rx_cnp_pkt_num;
            unsigned long long roce_tx_cnp_pkt_num;
            unsigned long long roce_err_ack_num;
            unsigned long long roce_err_psn_num;
            unsigned long long roce_verification_err_num;
            unsigned long long roce_err_qp_status_num;
            unsigned long long roce_new_pkt_rty_num;
        };
        unsigned long long roce_pkt_num[ROCE_PKT_STAT_NUM];
    };

#ifdef HCCN_TOOL_SHOW_EXT_STAT
    unsigned long long roce_ecn_db_num;

#endif
    union {
        struct {
            unsigned long long nic_tx_all_pkg_num;
            unsigned long long nic_tx_all_oct_num;
            unsigned long long nic_rx_all_pkg_num;
            unsigned long long nic_rx_all_oct_num;
        };
        unsigned long long nic_pkt_num[NIC_PKT_STAT_NUM];
    };
    long tv_sec;
    long tv_usec;
};
int dsmi_del_default_gateway_address(int logic_id, int port, unsigned int gateway, bool is_gateway_on_eth);
int dsmi_get_netdev_link(int logic_id, int port, int *link);
int dsmi_get_netdev_stat(int logic_id, int port, struct ds_port_stat_info *stat);
int dsmi_clear_netdev_stat(int logic_id, int port);

#endif
