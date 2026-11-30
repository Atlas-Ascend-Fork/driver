/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/stat.h>
#include <limits.h>
#include <unistd.h>
#include <fcntl.h>
#endif
#include <errno.h>
#include "securec.h"
#include "dcmi_log.h"
#include "dcmi_common.h"
#include "dcmi_interface_api.h"
#include "dcmi_environment_judge.h"
#include "dcmi_product_judge.h"
#include "dcmi_inner_cfg_persist.h"

STATIC void dcmi_cfg_qos_mata_fix_empty_file()
{
#ifndef _WIN32
    char path[PATH_MAX + 1] = {0x00};
    char path_bak[PATH_MAX + 1] = {0x00};
    struct stat buf;
    int ret;
    uid_t uid;

    ret = dcmi_cfg_qos_mata_get_cfg_path(path, sizeof(path), path_bak, sizeof(path_bak));
    if (ret != DCMI_OK) {
        return;
    }

    ret = stat(path_bak, &buf);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call stat failed. ret is %d. errno is %d.", ret, errno);
        dcmi_cfg_write_default_context(DCMI_QOS_MATA_CONF, DCMI_QOS_MATA_CONF_DEFAULT_COMMENT);
        return;
    }
    uid = getuid();
    if (uid != buf.st_uid) {
        gplog(LOG_ERR, "file uid invalid. uid is %u, st_uid is %u.", uid, buf.st_uid);
        return;
    }

    ret = rename(path_bak, path);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "rename error. errno is %d", errno);
        return;
    }
    gplog(LOG_INFO, "qos-mata rename cfg ok.");
    return;
#endif
}

int dcmi_cfg_qos_mata_open_file(FILE **fp)
{
#ifdef _WIN32
    return DCMI_ERR_CODE_NOT_SUPPORT;
#else
    FILE *fp_tmp = NULL;
    unsigned int file_len;
    char path[PATH_MAX + 1] = {0x00};

    if (fp == NULL) {
        gplog(LOG_ERR, "fp is NULL.");
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (realpath(DCMI_QOS_MATA_CONF, path) == NULL && errno != ENOENT) {
        gplog(LOG_ERR, "realpath error. errno is %d", errno);
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    fp_tmp = fopen(path, "r");
    if ((fp_tmp == NULL) && (errno == ENOENT)) {
        // 如果文件不存在，则创建一个默认的配置文件
        dcmi_cfg_write_default_context(DCMI_QOS_MATA_CONF, DCMI_QOS_MATA_CONF_DEFAULT_COMMENT);
    } else if (fp_tmp == NULL) {
        gplog(LOG_ERR, "fopen %s error. errno is %d", path, errno);
        return DCMI_ERR_CODE_FILE_OPERATE_FAIL;
    } else {
        (void)fseek(fp_tmp, 0, SEEK_END);
        file_len = (unsigned int)ftell(fp_tmp);
        rewind(fp_tmp);
        fclose(fp_tmp);
        if (file_len == 0) {
            dcmi_cfg_qos_mata_fix_empty_file();
        }
    }

    fp_tmp = fopen(path, "r");
    if (fp_tmp == NULL) {
        return DCMI_ERR_CODE_FILE_OPERATE_FAIL;
    }

    *fp = fp_tmp;
    return DCMI_OK;
#endif
}

int dcmi_cfg_qos_mata_get_cfg_path(char *path, unsigned int path_size, char *path_bak, unsigned int path_bak_size)
{
    if (path_size > PATH_MAX + 1 || path_bak_size > PATH_MAX + 1) {
        gplog(LOG_ERR, "path_size or path_bak_size is invalid. path_size is %u, path_bak_size is %u", path_size,
              path_bak_size);
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }
    if (realpath(DCMI_QOS_MATA_CONF, path) == NULL && errno != ENOENT) {
        gplog(LOG_ERR, "realpath check path error. errno is %d", errno);
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    if (realpath(DCMI_QOS_MATA_CONF_BAK, path_bak) == NULL && errno != ENOENT) {
        gplog(LOG_ERR, "realpath check path_bak error. errno is %d", errno);
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    return DCMI_OK;
}

int dcmi_cfg_qos_mata_check_cfg_path(char *path, unsigned int path_size, char *path_bak, unsigned int path_bak_size)
{
    int ret;
#ifndef _WIN32
    ret = dcmi_cfg_qos_mata_get_cfg_path(path, path_size, path_bak, path_bak_size);
    if (ret != DCMI_OK) {
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }
#endif
    if (!dcmi_check_run_in_docker()) {
        ret = rename(path, path_bak);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "rename error. errno is %d", errno);
            return DCMI_ERR_CODE_FILE_OPERATE_FAIL;
        }
    }
    return DCMI_OK;
}

int dcmi_cfg_qos_mata_write_to_file(const char *buf, unsigned int buf_len)
{
#ifdef _WIN32
    return DCMI_ERR_CODE_NOT_SUPPORT;
#else
    FILE *fp = NULL;
    char path[PATH_MAX + 1] = {0x00};
    char path_bak[PATH_MAX + 1] = {0x00};
    unsigned int write_len;
    int fd_num, ret;

    if (buf == NULL) {
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    ret = dcmi_cfg_qos_mata_check_cfg_path(path, sizeof(path), path_bak, sizeof(path_bak));
    if (ret != DCMI_OK) {
        return DCMI_ERR_CODE_INVALID_PARAMETER;
    }

    fp = fopen(path, "w");
    if (fp == NULL) {
        (void)rename(path_bak, path);
        return DCMI_ERR_CODE_FILE_OPERATE_FAIL;
    }
    fd_num = fileno(fp);
    if (fd_num >= 0) {
        (void)fchmod(fd_num, (S_IRUSR | S_IWUSR));
    }

    write_len = fwrite(buf, 1, buf_len, fp);
    if (write_len != buf_len) {
        gplog(LOG_ERR, "fwrite error. write_len is %u, buf_len is %u", write_len, buf_len);
        goto qos_mata_write_fail;
    }
    ret = fsync(fd_num);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "fsync error. errno is %d", errno);
        goto qos_mata_write_fail;
    }
    (void)fclose(fp);
    (void)unlink(path_bak);
    return DCMI_OK;

qos_mata_write_fail:
    (void)fclose(fp);
    (void)rename(path_bak, path);
    return DCMI_ERR_CODE_FILE_OPERATE_FAIL;
#endif
}

static int dcmi_cfg_gen_qos_mata_cmdline(int card_id, int chip_id, const struct dcmi_qos_mata_config *cfg, char *buf,
                                         size_t buf_size)
{
    int ret;

    if (dcmi_board_chip_type_is_ascend_950()) {
        ret = snprintf_s(buf, buf_size, buf_size - 1, "npu-smi set -t qos-mata-config -i %d -s %d %u %u %d %s\n",
                         card_id, cfg->mpamid, cfg->bw_high, cfg->bw_low, cfg->hardlimit, cfg->name);
        if (ret <= DCMI_QOS_MATA_MAX) {
            gplog(LOG_ERR, "snprintf failed for Ascend 950, ret=%d", ret);
            return DCMI_ERR_CODE_SECURE_FUN_FAIL;
        }
    } else {
        ret = snprintf_s(buf, buf_size, buf_size - 1, "npu-smi set -t qos-mata-config -i %d -c %d -s %d %u %u %d %s\n",
                         card_id, chip_id, cfg->mpamid, cfg->bw_high, cfg->bw_low, cfg->hardlimit, cfg->name);
        if (ret <= DCMI_QOS_MATA_MAX + 1) {
            gplog(LOG_ERR, "snprintf failed for non-950, ret=%d", ret);
            return DCMI_ERR_CODE_SECURE_FUN_FAIL;
        }
    }
    return DCMI_OK;
}

int dcmi_cfg_insert_set_qos_mata_cmdline(int card_id, int chip_id, struct dcmi_qos_mata_config mata_cfg)
{
    char *buf = NULL;
    unsigned int buf_len = 0;
    int ret, lock_fd;
    char cmdline_buf[DCMI_QOS_MATA_CFG_CMD_MAX_LEN] = {0};
    FILE *fp = NULL;
    ret = dcmi_cfg_gen_qos_mata_cmdline(card_id, chip_id, &mata_cfg, cmdline_buf, sizeof(cmdline_buf));
    if (ret != DCMI_OK) {
        return ret;
    }

    ret = dcmi_cfg_set_lock(&lock_fd, DCMI_CFG_GET_LOCK_TIMEOUT, DCMI_CFG_QOS_MATA_LOCK_FILE_NAME);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "The config file resource is occupied.");
        return DCMI_ERR_CODE_RESOURCE_OCCUPIED;
    }

    ret = dcmi_cfg_qos_mata_open_file(&fp);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_cfg_qos_mata_open_file failed. ret is %d", ret);
        dcmi_cfg_set_unlock(lock_fd);
        return DCMI_ERR_CODE_FILE_OPERATE_FAIL;
    }

    ret = dcmi_cfg_insert_qos_mata_cmdline_to_buffer(cmdline_buf, fp, &buf, &buf_len);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_cfg_insert_qos_mata_cmdline_to_buffer failed. ret is %d, cmdline_buf is %s\b", ret,
              cmdline_buf);
        if (ret == DCMI_ERR_CODE_QOS_MATA_CONFIG_ILLEGAL) {
            gplog(LOG_OP, "The configuration file was modified unexpectedly.");
        }
        fclose(fp);
        dcmi_cfg_set_unlock(lock_fd);
        return ret;
    }

    (void)fclose(fp);
    ret = dcmi_cfg_qos_mata_write_to_file(buf, buf_len);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "call dcmi_cfg_qos_mata_write_to_file failed, ret is %d", ret);
    } else {
        gplog(LOG_OP, "write qos_mata_config_cmdline success. cmdline_buf %s\b", cmdline_buf);
    }

    free(buf);
    dcmi_cfg_set_unlock(lock_fd);
    return ret;
}

int dcmi_cfg_qos_mata_check_is_cover(const char *cmdline, char *buf_tmp)
{
    unsigned int card_id_tmp, chip_id_tmp = 0, mpamid_tmp;
    unsigned int card_id_cmd, chip_id_cmd = 0, mpamid_cmd;
    int ret = 0;

    if (dcmi_board_chip_type_is_ascend_950()) {
        ret = sscanf_s(buf_tmp, "npu-smi set -t qos-mata-config -i %u -s %u %*u %*u %*d %*s\n", &card_id_tmp,
                       &mpamid_tmp);

        ret += sscanf_s(cmdline, "npu-smi set -t qos-mata-config -i %u -s %u %*u %*u %*d %*s\n", &card_id_cmd,
                        &mpamid_cmd);
        if (ret < 4U) {
            gplog(LOG_ERR, "call sscanf_s failed. ret is %d", ret);
            return ret;
        }
    } else {
        ret = sscanf_s(buf_tmp, "npu-smi set -t qos-mata-config -i %u -c %u -s %u %*u %*u %*d %*s\n", &card_id_tmp,
                       &chip_id_tmp, &mpamid_tmp);

        ret += sscanf_s(cmdline, "npu-smi set -t qos-mata-config -i %u -c %u -s %u %*u %*u %*d %*s\n", &card_id_cmd,
                        &chip_id_cmd, &mpamid_cmd);
        if (ret < 6U) {
            gplog(LOG_ERR, "call sscanf_s failed. ret is %d", ret);
            return ret;
        }
    }

    ret = DCMI_CFG_DIFF_LINE;
    if (strstr(cmdline, buf_tmp) != NULL) {
        return DCMI_CFG_HAS_SAME_LINE;
    }

    if (card_id_tmp == card_id_cmd && chip_id_tmp == chip_id_cmd && mpamid_tmp == mpamid_cmd) {
        ret = DCMI_CFG_COVER_LINE;
    }
    return ret;
}

int dcmi_cfg_check_qos_mata_cmdline_is_correct(const char *cmdline, unsigned int *card_id, unsigned int *chip_id,
                                               unsigned int *mpamid)
{
    int ret = 0;
    if (dcmi_board_chip_type_is_ascend_950()) {
        ret = sscanf_s(cmdline, "npu-smi set -t qos-mata-config -i %u -s %u %*u %*u %*d %*s\n", card_id, mpamid);
        if (ret < 2U) {
            gplog(LOG_ERR, "call sscanf_s failed. ret is %d", ret);
            return DCMI_CFG_NOT_NEED_INSERT;
        }
    } else {
        ret = sscanf_s(cmdline, "npu-smi set -t qos-mata-config -i %u -c %u -s %u %*u %*u %*d %*s\n", card_id, chip_id,
                       mpamid);
        if (ret < 3U) {
            gplog(LOG_ERR, "call sscanf_s failed. ret is %d", ret);
            return DCMI_CFG_NOT_NEED_INSERT;
        }
    }
    return ret;
}

static bool mata_config_id_greater(const qos_mata_cmd_id *tmp, const qos_mata_cmd_id *cmd)
{
    if (tmp->card_id > cmd->card_id)
        return true;
    if (tmp->card_id < cmd->card_id)
        return false;

    if (!dcmi_board_chip_type_is_ascend_950()) {
        if (tmp->chip_id > cmd->chip_id)
            return true;
        if (tmp->chip_id < cmd->chip_id)
            return false;
    }

    if (tmp->mpamid > cmd->mpamid)
        return true;
    return false;
}

int dcmi_cfg_qos_mata_get_action(unsigned int start, unsigned int end, const char *cmdline, char *buf_tmp)
{
    unsigned int card_id_tmp, chip_id_tmp = 0, mpamid_tmp;
    unsigned int card_id_cmd, chip_id_cmd = 0, mpamid_cmd;
    int ret;

    ret = dcmi_cfg_check_qos_mata_cmdline_is_correct(cmdline, &card_id_cmd, &chip_id_cmd, &mpamid_cmd);
    if (ret == DCMI_CFG_NOT_NEED_INSERT) {
        gplog(LOG_ERR, "check qos mata cmdline failed. ret is %d", ret);
        return DCMI_CFG_NOT_NEED_INSERT;
    }

    if (start != DCMI_QOS_MATA_FLAG_NOT_FIND) {
        if (end == DCMI_QOS_MATA_FLAG_NOT_FIND) {
            ret = dcmi_cfg_qos_mata_check_is_cover(cmdline, buf_tmp);
            if (ret == DCMI_CFG_HAS_SAME_LINE) {
                gplog(LOG_OP, "The configuration has been configured and does not need to be configured again.");
                return DCMI_ERR_CODE_QOS_MATA_CONFIG_ILLEGAL;
            }
            if (ret != DCMI_CFG_DIFF_LINE) {
                return ret;
            }

            // 再次校验，防止文件被修改
            ret = dcmi_cfg_check_qos_mata_cmdline_is_correct(buf_tmp, &card_id_tmp, &chip_id_tmp, &mpamid_tmp);
            if (ret == DCMI_CFG_NOT_NEED_INSERT) {
                gplog(LOG_ERR, "check qos mata cmdline failed. ret is %d", ret);
                return DCMI_ERR_CODE_QOS_MATA_CONFIG_ILLEGAL;
            }
            qos_mata_cmd_id tmp_cfg = {card_id_tmp, chip_id_tmp, mpamid_tmp};
            qos_mata_cmd_id cmd_cfg = {card_id_cmd, chip_id_cmd, mpamid_cmd};

            if (mata_config_id_greater(&tmp_cfg, &cmd_cfg)) {
                return DCMI_CFG_NEED_INSERT;
            } else {
                return DCMI_CFG_NOT_NEED_INSERT;
            }
        } else {
            if (end > start) {
                return DCMI_CFG_NEED_INSERT;
            }
        }
    }
    return DCMI_CFG_NOT_NEED_INSERT;
}

static int dcmi_cfg_mata_init_buffer(FILE *fp, char **buf_out, struct cfg_buf_info *buf_info)
{
    (void)fseek(fp, 0, SEEK_END);
    buf_info->buf_size = (unsigned int)ftell(fp) + DCMI_QOS_MATA_CFG_CMD_MAX_LEN + 1;
    rewind(fp);
    if (dcmi_cfg_malloc_buffer_and_init(buf_out, buf_info->buf_size) != DCMI_OK) {
        return DCMI_ERR_CODE_INNER_ERR;
    }
    buf_info->buf = *buf_out;
    return DCMI_OK;
}

static int dcmi_cfg_mata_append_remaining_line(const char *buf_tmp, struct cfg_buf_info *buf_info, unsigned int *len)
{
    int ret;
    ret = strncat_s(buf_info->buf, buf_info->buf_size, buf_tmp, strlen(buf_tmp));
    if (ret != 0) {
        gplog(LOG_ERR, "call strncat_s failed. ret is %d", ret);
        return DCMI_ERR_CODE_SECURE_FUN_FAIL;
    }
    *len += strlen(buf_tmp);
    return DCMI_OK;
}

static int dcmi_cfg_mata_is_err_code(int ret)
{
    return (ret == DCMI_ERR_CODE_QOS_MATA_CONFIG_ILLEGAL || ret == DCMI_ERR_CODE_SECURE_FUN_FAIL);
}

int dcmi_cfg_insert_qos_mata_cmdline_to_buffer(const char *cmdline, FILE *fp, char **buf_out, unsigned int *len)
{
    int ret, action;
    char buf_tmp[DCMI_QOS_MATA_CFG_CMD_MAX_LEN] = {0};
    unsigned int insert_flag = 0, line = 0, start_flag = 0, end_flag = 0;
    struct cfg_buf_info buf_info;

    if (dcmi_cfg_mata_init_buffer(fp, buf_out, &buf_info) != DCMI_OK) {
        return DCMI_ERR_CODE_INNER_ERR;
    }

    while (!feof(fp)) {
        (void)memset_s(buf_tmp, sizeof(buf_tmp), 0, sizeof(buf_tmp));
        if (fgets(buf_tmp, sizeof(buf_tmp), fp) == NULL) {
            break;
        }
        line++;

        if (insert_flag == DCMI_CFG_INSERT_COMPLETE) {
            ret = dcmi_cfg_mata_append_remaining_line(buf_tmp, &buf_info, len);
            if (ret != DCMI_OK) {
                goto handle_error;
            }
            continue;
        }
        if (end_flag == 0) {
            end_flag = (strcmp(buf_tmp, "[qos-mata-config end]\n") == 0) ? line : end_flag;
        }
        action = dcmi_cfg_qos_mata_get_action(start_flag, end_flag, cmdline, buf_tmp);
        if (dcmi_cfg_mata_is_err_code(action)) {
            ret = action;
            goto handle_error;
        }
        ret = dcmi_cfg_process_action(action, &buf_info, len, cmdline, buf_tmp);
        if (dcmi_cfg_mata_is_err_code(ret)) {
            goto handle_error;
        }
        if (ret == DCMI_CFG_INSERT_OK) {
            insert_flag = DCMI_CFG_INSERT_COMPLETE;
        }
        if (start_flag == 0) {
            start_flag = (strcmp(buf_tmp, "[qos-mata-config start]\n") == 0) ? line : start_flag;
        }
    }

    ret = (start_flag == 0) ? DCMI_ERR_CODE_QOS_MATA_CONFIG_ILLEGAL : DCMI_OK;
    if (ret == DCMI_ERR_CODE_QOS_MATA_CONFIG_ILLEGAL) {
        goto handle_error;
    }
    return ret;
handle_error:
    free(*buf_out);
    *buf_out = NULL;
    return ret;
}
