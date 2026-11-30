/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef __DCMI_INNER_CFG_PERSIST_H__
#define __DCMI_INNER_CFG_PERSIST_H__

#define DCMI_CFG_GET_LOCK_TIMEOUT 5000
#define DCMI_CFG_MUTEX_FIRST_TRY_TIMES 100 /* 获取超时锁，首先尝试调用trylock的次数 */
#define DCMI_CFG_MUTEX_SLEEP_TIMES_1MS 1000
#define DCMI_CFG_CMD_LINE_LEN 20
#define DCMI_CFG_INSERT_OK 0x55
#define DCMI_CFG_NOT_INSERT 0xAA
#define DCMI_CFG_INSERT_COMPLETE 1
#define DCMI_CFG_DELETE_COMPLETE 1
#define DCMI_CFG_CMDLINE_FOUND 0x66
#define DCMI_CFG_CMDLINE_NOT_FOUND 0xBB
#define DCMI_CFG_RECOVER_ENABLE 0x01
#define DCMI_CFG_RECOVER_DISABLE 0x00
#define DCMI_CFG_PERSISTENCE_ENABLE 0x01
#define DCMI_CFG_PERSISTENCE_DISABLE 0x00
#define DCMI_EXIST_VNPU_CFG 0x01
#define DCMI_NO_EXIST_VNPU_CFG 0x00

#define DCMI_VNPU_CONF_DEFAULT_COMMENT ("vnpu_config_recover:enable\n[vnpu-config start]\n[vnpu-config end]\n")
#define DCMI_VNPU_CONF "/etc/vnpu.cfg"
#define DCMI_VNPU_CONF_BAK "/etc/vnpu.cfg.bak"
#define DCMI_VNPU_CONF_MAX_SIZE (0x400000) // 文件最大4M,限制申请空间大小
#define DCMI_VNPU_CONF_ONE_LINE_MAX_LEN 256
#define DCMI_VNPU_FLAG_NOT_FIND 0
#define DCMI_CFG_VNPU_LOCK_DIR "/run/vnpu_cfg_lock"
#define DCMI_CFG_VNPU_LOCK_FILE_NAME "/run/vnpu_cfg_lock/vnpu_cfg_lock_flag"

#define DCMI_SYSLOG_CONF "/etc/npu_dev_syslog.cfg"
#define DCMI_SYSLOG_CONF_BAK "/etc/npu_dev_syslog.cfg.bak"
#define DCMI_SYSLOG_CONF_MAX_SIZE (0x400000)
#define DCMI_SYSLOG_CONF_ONE_LINE_MAX_LEN 512
#define DCMI_SYSLOG_CONF_DISABLE_COMMENT ("syslog_persistence_config_mode:disable\n")
#define DCMI_SYSLOG_CONF_ENABLE_COMMENT ("syslog_persistence_config_mode:enable\n")
#define DCMI_SYSLOG_CONF_MAX_LINE 2
#define DCMI_SYSLOG_CONF_MIN_LINE 0
#define DCMI_SYSLOG_DUMP_MAX_GEAR 10
#define DCMI_SYSLOG_DUMP_MIN_GEAR 1
#define DCMI_CFG_SYSLOG_LOCK_FILE_NAME "/run/npu_dev_syslog_cfg_lock/syslog_cfg_lock_flag"
#define DCMI_CFG_SYSLOG_NPU_SMI_LOCK_FILE_NAME "/run/npu_dev_syslog_cfg_lock/syslog_cfg_npu_smi_lock_flag"
#define DCMI_CFG_SYSLOG_LOCK_DIR "/run/npu_dev_syslog_cfg_lock"
#define DCMI_ERR_CODE_SYSLOG_CONFIG_ILLEGAL 10

#define DCMI_CUSTOM_OP_CONF "/etc/custom_op.cfg"
#define DCMI_CUSTOM_OP_CONF_BAK "/etc/custom_op.cfg.bak"
#define DCMI_CUSTOM_OP_CONF_MAX_SIZE (0x400000) // 文件最大4M,限制申请空间大小
#define DCMI_CUSTOM_OP_CONF_ONE_LINE_MAX_LEN 256
#define DCMI_CUSTOM_OP_CONF_DEFAULT_COMMENT \
    ("custom-op-recover:enable\n[custom-op-config start]\n[custom-op-config end]\n")
#define DCMI_CFG_CUSTOM_OP_DLINE_LEN 4
#define DCMI_CFG_CUSTOM_OP_CMD_LINE_LEN 40
#define DCMI_CUSTOM_OP_FLAG_NOT_FIND 0
#define DCMI_ERR_CODE_CUSTOM_OP_CONFIG_ILLEGAL 10
#define DCMI_CFG_CUSTOM_OP_LOCK_DIR "/run/custom_op_cfg_lock"
#define DCMI_CFG_CUSTOM_OP_LOCK_FILE_NAME "/run/custom_op_cfg_lock/custom_op_cfg_lock_flag"

#define DCMI_OP_TIMEOUT_CONF "/etc/op_timeout.cfg"
#define DCMI_OP_TIMEOUT_CONF_BAK "/etc/op_timeout.cfg.bak"
#define DCMI_OP_TIMEOUT_CONF_DEFAULT_COMMENT \
    ("op-timeout-exponent\n[op-timeout-config start]\n[op-timeout-config end]\n")
#define DCMI_OP_TIMEOUT_FLAG_NOT_FIND 0
#define DCMI_ERR_CODE_OP_TIMEOUT_CONFIG_ILLEGAL 10
#define DCMI_OP_TIMEOUT_CONF_ONE_LINE_MAX_LEN 256
#define DCMI_CFG_OP_TIMEOUT_LOCK_DIR "/run/op_timeout_cfg_lock"
#define DCMI_CFG_OP_TIMEOUT_LOCK_FILE_NAME "/run/op_timeout_cfg_lock/op_timeout_cfg_lock_flag"
#define DCMI_CFG_OP_TIMEOUT_DLINE_LEN 4
#define DCMI_CFG_OP_TIMEOUT_CMD_LINE_LEN 42

#define DCMI_DEVICE_SHARE_CONF "/etc/device_share.cfg"         // 容器共享的配置文件
#define DCMI_DEVICE_SHARE_CONF_BAK "/etc/device_share.cfg.bak" // 备份的配置文件
#define DCMI_DEVICE_SHARE_MAX_SIZE (0x400000)
#define DCMI_DEVICE_SHARE_CONF_ONE_LINE_MAX_LEN 256
#define DCMI_DEVICE_SHARE_CONF_DEFAULT_COMMENT \
    ("device-share-recover:disable\n[device-share-config start]\n[device-share-config end]\n")
#define DCMI_CFG_DEVICE_SHARE_DLINE_LEN 4     // 命令字末尾4个字符
#define DCMI_CFG_DEVICE_SHARE_CMD_LINE_LEN 40 // 命令字一行最大值
#define DCMI_DEVICE_SHARE_FLAG_NOT_FIND 0
#define DCMI_ERR_CODE_DEVICE_SHARE_CONFIG_ILLEGAL 10
#define DCMI_CFG_DEVICE_SHARE_LOCK_DIR "/run/device_share_cfg_lock"
#define DCMI_CFG_DEVICE_SHARE_LOCK_FILE_NAME "/run/device_share_cfg_lock/device_share_cfg_lock_flag"

#define DCMI_QOS_MASTER_CONF "/etc/qos_master.cfg"         // QoS的配置文件
#define DCMI_QOS_MASTER_CONF_BAK "/etc/qos_master.cfg.bak" // 备份的配置文件
#define DCMI_CFG_QOS_MASTER_LOCK_DIR "/run/qos_master_cfg_lock"
#define DCMI_CFG_QOS_MASTER_LOCK_FILE_NAME "/run/qos_master_cfg_lock/qos_master_cfg_lock_flag"
#define DCMI_QOS_MASTER_CFG_CMD_MAX_LEN 256
#define DCMI_ERR_CODE_QOS_MASTER_CONFIG_ILLEGAL 10
#define DCMI_QOS_MASTER_FLAG_NOT_FIND 0
#define DCMI_CFG_QOS_MASTER_CMD_LINE_LEN 183 // 命令字一行最大值
#define DCMI_QOS_MASTER_CONF_DEFAULT_COMMENT ("[qos-master-config start]\n[qos-master-config end]\n")

#define DCMI_QOS_MATA_CONF "/etc/qos_mata.cfg"         // QoS的配置文件
#define DCMI_QOS_MATA_CONF_BAK "/etc/qos_mata.cfg.bak" // 备份的配置文件
#define DCMI_CFG_QOS_MATA_LOCK_DIR "/run/qos_mata_cfg_lock"
#define DCMI_CFG_QOS_MATA_LOCK_FILE_NAME "/run/qos_mata_cfg_lock/qos_mata_cfg_lock_flag"
#define DCMI_QOS_MATA_CFG_CMD_MAX_LEN 256
#define DCMI_ERR_CODE_QOS_MATA_CONFIG_ILLEGAL 10
#define DCMI_QOS_MATA_FLAG_NOT_FIND 0
#define DCMI_CFG_QOS_MATA_CMD_LINE_LEN 183 // 命令字一行最大值
#define DCMI_QOS_MATA_CONF_DEFAULT_COMMENT ("[qos-mata-config start]\n[qos-mata-config end]\n")

#define DCMI_MULTI_DIE_POLICY_CONF "/etc/multi_die_policy.cfg"         // A3 单device通入容器策略的配置文件
#define DCMI_MULTI_DIE_POLICY_CONF_BAK "/etc/multi_die_policy.cfg.bak" // 备份的配置文件
#define DCMI_CFG_MULTI_DIE_POLICY_LOCK_DIR "/run/multi_die_policy_cfg_lock"
#define DCMI_CFG_MULTI_DIE_POLICY_LOCK_FILE_NAME "/run/multi_die_policy_cfg_lock/multi_die_policy_cfg_lock_flag"
#define DCMI_MULTI_DIE_POLICY_CONF_ONE_LINE_MAX_LINE 256
#define DCMI_ERR_CODE_MULTI_DIE_POLIC_CONFIG_ILLEGAL 10
#define DCMI_MULTI_DIE_POLICY_FLAG_NOT_FIND 0
#define DCMI_CFG_MULTI_DIE_POLICY_DLINE_LEN 4     // 命令字末尾4个字符
#define DCMI_CFG_MULTI_DIE_POLICY_CMD_LINE_LEN 40 // 命令字一行最大值
#define DCMI_MULTI_DIE_POLICY_CONF_DEFAULT_COMMENT \
    ("multi-die-policy-recover:disable\n[multi-die-policy-config start]\n[multi-die-policy-config end]\n")

#define DCMI_SWPLUGIN_POLICY_CONF "/etc/swplugin_policy.cfg"         // A3 单device通入容器策略的配置文件
#define DCMI_SWPLUGIN_POLICY_CONF_BAK "/etc/swplugin_policy.cfg.bak" // 备份的配置文件
#define DCMI_CFG_SWPLUGIN_POLICY_LOCK_DIR "/run/swplugin_policy_cfg_lock"
#define DCMI_CFG_SWPLUGIN_POLICY_LOCK_FILE_NAME "/run/swplugin_policy_cfg_lock/swplugin_policy_cfg_lock_flag"
#define DCMI_SWPLUGIN_POLICY_CONF_ONE_LINE_MAX_LINE 256
#define DCMI_ERR_CODE_SWPLUGIN_POLICY_CONFIG_ILLEGAL 10
#define DCMI_SWPLUGIN_POLICY_FLAG_NOT_FIND 0
#define DCMI_CFG_SWPLUGIN_POLICY_DLINE_LEN 4     // 命令字末尾4个字符
#define DCMI_CFG_SWPLUGIN_POLICY_CMD_LINE_LEN 50 // 命令字一行最大值
#define DCMI_SWPLUGIN_POLICY_CONF_DEFAULT_COMMENT ("[swplugin-policy-config start]\n[swplugin-policy-config end]\n")

typedef struct {
    unsigned int card_id;
    unsigned int chip_id;
    unsigned int swplugin_policy;
} swplugin_policy_cmd_id;

enum dcmi_qos_mata_cfg_para {
    DCMI_QOS_MATA_MPAMID = 0,
    DCMI_QOS_MATA_BW_HIGH,
    DCMI_QOS_MATA_BW_LOW,
    DCMI_QOS_MATA_HARDLIMIT,
    DCMI_QOS_MATA_MAX
};

enum dcmi_qos_cfg_para {
    DCMI_QOS_MASTER = 0,
    DCMI_QOS_MPAMID,
    DCMI_QOS_QOS,
    DCMI_QOS_BITMAP_0,
    DCMI_QOS_BITMAP_1,
    DCMI_QOS_BITMAP_2,
    DCMI_QOS_BITMAP_3,
    DCMI_QOS_MODE,
    DCMI_QOS_MAX
};

enum dcmi_cfg_line_type {
    DCMI_CFG_NOT_NEED_INSERT = 0,
    DCMI_CFG_NEED_INSERT,
    DCMI_CFG_HAS_SAME_LINE,
    DCMI_CFG_NOT_NEED_DELETE,
    DCMI_CFG_NEED_DELETE,
    DCMI_CFG_DIFF_LINE,
    DCMI_CFG_COVER_LINE
};

struct cfg_buf_info {
    char *buf;
    unsigned int buf_size;
};

typedef struct {
    unsigned int card_id;
    unsigned int chip_id;
    unsigned int master_id;
} qos_cmd_id;

typedef struct {
    unsigned int card_id;
    unsigned int chip_id;
    unsigned int mpamid;
} qos_mata_cmd_id;

int dcmi_cfg_create_lock_dir(char *path);

int dcmi_cfg_set_lock(int *fd, unsigned int timeout, const char *file_path);

void dcmi_cfg_set_unlock(int fd);

int dcmi_cfg_create_default_syslog_file();

int dcmi_cfg_insert_creat_vnpu_cmdline(unsigned int phy_id, struct dcmi_create_vdev_out *vdev, int card_id, int chip_id,
                                       const char *vnpu_conf_name);

int dcmi_cfg_insert_destroy_vnpu_cmdline(unsigned int phy_id, unsigned int vnpu_id, int card_id, int chip_id);

int dcmi_cfg_get_create_vnpu_template(unsigned int phy_id, unsigned int vdev_id,
                                      struct dcmi_create_vdev_res_stru *vdev);

int dcmi_cfg_set_config_recover_mode(unsigned int mode);

int dcmi_cfg_get_config_recover_mode(unsigned int *mode);

int dcmi_get_syslog_cfg_recover_mode(int *mode);

int dcmi_cfg_syslog_clear_file(int mode);

int dcmi_set_syslog_cfg_recover_mode(int mode);

int dcmi_cfg_insert_syslog_persistence_cmdline(char *cmdline);

int dcmi_check_syslog_cfg_legal(char *cfg, int cfg_len);

int dcmi_get_syslog_persistence_info(int *mode, char *cfg, int cfg_len);

int check_msn_is_existed(int device_logic_id, int card_id, int *msn_existed_flag);

int dcmi_cfg_card_exist_vnpu_config(int card_id, int *flag);

int dcmi_cfg_chip_exist_vnpu_config(int card_id, int chip_id, int *flag);

int dcmi_cfg_set_custom_op_config_recover_mode(unsigned int mode);

int dcmi_cfg_get_custom_op_config_recover_mode(unsigned int *mode);

int dcmi_cfg_get_device_share_config_recover_mode(unsigned int *enable_flag);

int dcmi_cfg_get_multi_die_policy_config_recover_mode(unsigned int *enable_flag);

int dcmi_cfg_set_device_share_config_recover_mode(unsigned int enable_flag);

int dcmi_cfg_set_multi_die_policy_config_recover_mode(unsigned int enable_flag);

int dcmi_cfg_insert_set_custom_op_cmdline(int card_id, int chip_id, int enable_value);

int dcmi_cfg_malloc_buffer_and_init(char **buf_out, unsigned int buf_size);
void dcmi_cfg_write_default_context(char *path, char *default_comment);
int dcmi_cfg_process_action(int action, struct cfg_buf_info *buf_info, unsigned int *len, const char *cmdline,
                            const char *buf_tmp);

int dcmi_cfg_insert_set_op_timeout_cmdline(int card_id, int chip_id, unsigned int enable_value);
int dcmi_cfg_insert_set_device_share_cmdline(int card_id, int chip_id, int enable_value);
int dcmi_cfg_insert_device_share_cmdline_to_buffer(const char *cmdline, FILE *fp, char **buf_out, unsigned int *len);
int dcmi_cfg_insert_set_multi_die_policy_cmdline(int enable_value);
int dcmi_cfg_insert_multi_die_policy_cmdline_to_buffer(const char *cmdline, FILE *fp, char **buf_out,
                                                       unsigned int *len);

int dcmi_cfg_qos_master_open_file(FILE **fp);
int dcmi_cfg_qos_master_check_cfg_path(char *path, unsigned int path_size, char *path_bak, unsigned int path_bak_size);
int dcmi_cfg_qos_master_write_to_file(const char *buf, unsigned int buf_len);
int dcmi_cfg_insert_set_qos_master_cmdline(int card_id, int chip_id, struct dcmi_qos_master_config qos_cfg);
int dcmi_cfg_qos_master_check_is_cover(const char *cmdline, char *buf_tmp);
int dcmi_cfg_check_qos_master_cmdline_is_correct(const char *cmdline, unsigned int *card_id, unsigned int *chip_id,
                                                 unsigned int *master_id);
int dcmi_cfg_qos_master_get_action(unsigned int start, unsigned int end, const char *cmdline, char *buf_tmp);
int dcmi_cfg_insert_qos_master_cmdline_to_buffer(const char *cmdline, FILE *fp, char **buf_out, unsigned int *len);
int dcmi_cfg_qos_master_get_cfg_path(char *path, unsigned int path_size, char *path_bak, unsigned int path_bak_size);

int dcmi_cfg_qos_mata_open_file(FILE **fp);
int dcmi_cfg_qos_mata_check_cfg_path(char *path, unsigned int path_size, char *path_bak, unsigned int path_bak_size);
int dcmi_cfg_qos_mata_write_to_file(const char *buf, unsigned int buf_len);
int dcmi_cfg_insert_set_qos_mata_cmdline(int card_id, int chip_id, struct dcmi_qos_mata_config mata_cfg);
int dcmi_cfg_qos_mata_check_is_cover(const char *cmdline, char *buf_tmp);
int dcmi_cfg_check_qos_mata_cmdline_is_correct(const char *cmdline, unsigned int *card_id, unsigned int *chip_id,
                                               unsigned int *mpamid);
int dcmi_cfg_qos_mata_get_action(unsigned int start, unsigned int end, const char *cmdline, char *buf_tmp);
int dcmi_cfg_insert_qos_mata_cmdline_to_buffer(const char *cmdline, FILE *fp, char **buf_out, unsigned int *len);
int dcmi_cfg_qos_mata_get_cfg_path(char *path, unsigned int path_size, char *path_bak, unsigned int path_bak_size);
int dcmi_cfg_insert_set_swplugin_policy_cmdline(int card_id, int chip_id, int swplugin_policy);
#endif