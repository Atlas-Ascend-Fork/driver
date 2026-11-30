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
#include <stdbool.h>
#include <stddef.h>
#include <ctype.h>
#ifndef _WIN32
#include <unistd.h>
#else
#include <io.h>
#include <process.h>
#endif

#include <time.h>
#include <limits.h>
#include "securec.h"
#include "dcmi_log.h"
#include "dcmi_common.h"
#include "dcmi_product_judge.h"
#include "dcmi_environment_judge.h"
#include "npu_common.h"
#include "npu_chip_set_ext.h"
#include "npu_info.h"
#include "npu_info_print.h"
#include "dcmi_inner_info_get.h"
#include "dcmi_init_basic.h"
#include "npu_chip_ops.h"
#include "npu_chip_attrs.h"
#include "npu_feature_map.h"

static int csr_name_segment_operate(char *input_str, char **input_para, char **next_token, size_t num)
{
#ifndef _WIN32
    int ret;
    char seps[] = "|";
    char *seg = NULL;
    char *csr_segment_name[] = {"country_name", "province_name", "city_name", "organization_name", "department_name"};
    seg = strtok_s(input_str, seps, next_token);
    if (num >= (sizeof(csr_segment_name) / sizeof(csr_segment_name[0]))) {
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    if (num != 0 && (seg == NULL || strlen(seg) >= CERT_NAME_MAX_LEN)) {
        printf("Invalid name length of %s. Enter 1 to 15 characters.\n", csr_segment_name[num]);
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    if (num == 0 &&
        ((seg == NULL || strlen(seg) != CERT_CN_NAME_LEN) || isupper(seg[0]) == 0 || isupper(seg[1]) == 0)) {
        printf("Invalid name length of %s. Enter two uppercase characters.\n", csr_segment_name[num]);
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    ret = strcpy_s(input_para[num], CERT_NAME_MAX_LEN, seg);
    if (ret != EOK) {
        gplog(LOG_ERR, "Call strcpy_s failed. error code is %d.", ret);
        return NPU_ERR_CODE_MEM_OPERATE_FAIL;
    }

    return NPU_OK;
#else
    return NPU_ERR_CODE_NOT_SUPPORT;
#endif
}

static int csr_input(struct dcmi_csr_info *csr_info)
{
#ifndef _WIN32
    int ret;
    char *input_str = NULL;
    char *next_token_init = NULL;
    char **next_token = &next_token_init;
    char *input_para[] = {csr_info->country_name, csr_info->province_name, csr_info->city_name,
                          csr_info->organization_name, csr_info->department_name};
    size_t i;
    size_t input_para_row = sizeof(input_para) / sizeof(input_para[0]);

    input_str = (char *)calloc(input_para_row, CERT_NAME_MAX_LEN);
    if (input_str == NULL) {
        gplog(LOG_ERR, "Call calloc failed.");
        return NPU_ERR_CODE_MEM_OPERATE_FAIL;
    }

    printf("Enter country_name|province_name|city_name|organization_name|department_name.\n"
           "Example: CN|ZHEJIANG|HANGZHOU|Huawei|Marketing\n");
    while (gets_s(input_str, input_para_row * CERT_NAME_MAX_LEN - 1) == NULL) {
        printf("Invalid. Input it again.\n");
    }

    ret = csr_name_segment_operate(input_str, input_para, next_token, 0);
    if (ret != NPU_OK) {
        free(input_str);
        return ret;
    }

    for (i = 1; i < input_para_row; i++) {
        ret = csr_name_segment_operate(NULL, input_para, next_token, i);
        if (ret != NPU_OK) {
            break;
        }
    }

    free(input_str);
    return ret;
#else
    return NPU_ERR_CODE_NOT_SUPPORT;
#endif
}

static int csr_write(struct dcmi_csr_info *tls_csr_info, struct npu_smi_operate_info *operate_info)
{
#ifndef _WIN32
    int ret;
    FILE *csr_file = NULL;
    char filename[PATH_MAX] = {0};

    if (access(CSR_SAVE_PATH, F_OK) != 0) {
        if (mkdir(CSR_SAVE_PATH, S_IRWXU) < 0) {
            gplog(LOG_ERR, "mkdir dir %s fail.", CSR_SAVE_PATH);
            return NPU_ERR_CODE_FILE_OPERATE_FAIL;
        }
    }

    ret = sprintf_s(filename, PATH_MAX - 1, "/run/csr/cert_type_PKI2.0_tls_%d_%d.csr", operate_info->id,
                    operate_info->chip_id);
    if (ret <= 0) {
        gplog(LOG_ERR, "Call sprintf_s failed, operation type is %s, ret is %d.", operate_info->stype, ret);
        return NPU_ERR_CODE_SECURE_FUN_FAIL;
    }

    if ((csr_file = fopen(filename, "w")) == NULL) {
        gplog(LOG_ERR, "Creat path '%s' failed.", filename);
        return NPU_ERR_CODE_FILE_OPERATE_FAIL;
    }

    (void)chmod((const char *)filename, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
    if (fseek(csr_file, 0, SEEK_SET) != 0) {
        gplog(LOG_ERR, "Call fseek failed.");
        ret = NPU_ERR_CODE_MEM_OPERATE_FAIL;
        goto CSR_WRITE_OUT;
    }

    if (fwrite(tls_csr_info->csr_data, sizeof(char), tls_csr_info->csr_len, csr_file) <= 0) {
        gplog(LOG_ERR, "Call fwrite failed.");
        ret = NPU_ERR_CODE_FILE_OPERATE_FAIL;
        goto CSR_WRITE_OUT;
    }

    ret = NPU_OK;
CSR_WRITE_OUT:
    (void)fclose(csr_file);
    csr_file = NULL;
    return ret;
#else
    return NPU_ERR_CODE_NOT_SUPPORT;
#endif
}

static int show_csr_info(struct npu_smi_operate_info *operate_info, enum dcmi_main_cmd main_cmd, unsigned int sub_cmd)
{
#ifndef _WIN32
    int ret;
    unsigned int csr_len;
    struct dcmi_csr_info csr_info = {0};

    const struct npu_feature_map_t *feature_map = npu_get_feature_map();
#ifndef NPU_SMI_V2
    if ((feature_map != NULL && !feature_map->support_csr) ||
        (npu_check_npu_chip_id(operate_info->id, operate_info->chip_id) != NPU_OK)) {
        return NPU_ERR_CODE_NOT_SUPPORT;
    }
#else
    operate_info->chip_id = 0;
    if ((feature_map != NULL && !feature_map->support_csr) ||
        (npu_check_npu_chip_id(operate_info->id, operate_info->chip_id) != NPU_OK)) {
        return NPU_ERR_CODE_NOT_SUPPORT;
    }
#endif

    if ((dcmi_board_type_is_310p_duo_chips() || dcmi_board_chip_type_is_ascend_910_93()) &&
        (operate_info->chip_id != 0)) {
        gplog(LOG_OP, "The Atlas 300I Duo card and 910_93 is only supported on chip 0.");
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    ret = csr_input(&csr_info);
    if (ret != NPU_OK) {
        gplog(LOG_ERR, "Failed to input csr info. err is %d.", ret);
        return ret;
    }

    csr_len = sizeof(struct dcmi_csr_info);

#ifndef NPU_SMI_V2
    ret = dcmi_get_device_info(operate_info->id, operate_info->chip_id, main_cmd, sub_cmd, (char *)&csr_info, &csr_len);
#else
    ret = dcmiv2_get_device_info(operate_info->id, main_cmd, sub_cmd, (char *)&csr_info, &csr_len);
#endif
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Failed to get %s. err is %d.", operate_info->stype, ret);
        return dcmi_to_npu_error_code(ret);
    }

    ret = csr_write(&csr_info, operate_info);
    if (ret != NPU_OK) {
        gplog(LOG_ERR, "Failed to write %s file. err is %d.", operate_info->stype, ret);
    }

    return ret;
#else
    return NPU_ERR_CODE_NOT_SUPPORT;
#endif
}

int show_tls_csr_info(struct npu_smi_operate_info *operate_info)
{
    int ret = show_csr_info(operate_info, DCMI_MAIN_CMD_EX_CERT, DCMI_CERT_SUB_CMD_INIT_TLS_PUB_KEY);
    if (ret == NPU_OK) {
        printf("\t%-30s : The tls csr file of the chip is obtained successfully.\n", "Message");
    }
    return ret;
}

static int show_cert_info(struct dcmi_cert_info *cert_info, struct npu_smi_operate_info *operate_info,
                          enum dcmi_main_cmd main_cmd, unsigned int sub_cmd)
{
#ifndef _WIN32
    int ret;
    unsigned int cert_len;
    const struct npu_feature_map_t *feature_map = npu_get_feature_map();
#ifndef NPU_SMI_V2
    if ((feature_map != NULL && !feature_map->support_cert) ||
        (npu_check_npu_chip_id(operate_info->id, operate_info->chip_id) != NPU_OK)) {
        return NPU_ERR_CODE_NOT_SUPPORT;
    }
#else
    operate_info->chip_id = 0;
    if ((feature_map != NULL && !feature_map->support_cert) ||
        (npu_check_npu_chip_id(operate_info->id, operate_info->chip_id) != NPU_OK)) {
        return NPU_ERR_CODE_NOT_SUPPORT;
    }
#endif

    if ((dcmi_board_type_is_310p_duo_chips() || dcmi_board_chip_type_is_ascend_910_93()) &&
        (operate_info->chip_id != 0)) {
        gplog(LOG_OP, "The Atlas 300I Duo card and 910_93 is only supported on chip 0.");
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    cert_len = sizeof(struct dcmi_cert_info);
#ifndef NPU_SMI_V2
    ret = dcmi_get_device_info(operate_info->id, operate_info->chip_id, main_cmd, sub_cmd, (char *)cert_info,
                               &cert_len);
#else
    ret = dcmiv2_get_device_info(operate_info->id, main_cmd, sub_cmd, (char *)cert_info, &cert_len);
#endif
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Failed to get %s. err is %d.", operate_info->stype, ret);
        return dcmi_to_npu_error_code(ret);
    }

    return NPU_OK;
#else
    return NPU_ERR_CODE_NOT_SUPPORT;
#endif
}

static int print_cert_info(int ret, struct dcmi_cert_info *cert_info)
{
    if (ret == NPU_ERR_CODE_FILE_OPERATE_FAIL) {
        printf("The certificate does not exist.\n");
        ret = NPU_OK;
    } else if (ret == NPU_OK) {
        printf("\t%-30s : %u\n", "Alarm status", cert_info->alarm_stat);
        printf("\t%-30s : %s", "Start time", cert_info->start_time); // 返回的start_time中已包含换行符
        printf("\t%-30s : %s", "End time", cert_info->end_time);     // 返回的end_time中已包含换行符
        printf("\t%-30s : %s\n", "Common name", cert_info->common_name);
    }
    return ret;
}

int show_tls_cert_info(struct npu_smi_operate_info *operate_info)
{
    int ret;
    struct dcmi_cert_info cert_info = {0};
    ret = show_cert_info(&cert_info, operate_info, DCMI_MAIN_CMD_EX_CERT, DCMI_CERT_SUB_CMD_TLS_CERT_INFO);
    ret = print_cert_info(ret, &cert_info);
    return ret;
}

int show_tls_rootkey_info(struct npu_smi_operate_info *operate_info)
{
#ifndef _WIN32
    int ret, status_idx = 0;
    char *rootkey_status_cfg[] = {"Not Support", "Support"};
    unsigned int rootkey_status = 0xFFFFFFFF;

    const struct npu_feature_map_t *feature_map = npu_get_feature_map();
    if (feature_map != NULL && !feature_map->support_tls_rootkey) {
        gplog(LOG_ERR, "Only support Atlas A2.");
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    // 当前key_type只支持0
    ret = dcmi_get_rootkey_status(operate_info->id, operate_info->chip_id, 0, &rootkey_status);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Dcmi get rootkey status failed. err is %d.", ret);
        return dcmi_to_npu_error_code(ret);
    }

    status_idx = (rootkey_status == ROOTKEY_HUK_ENABLE) ? 1 : 0;
    printf("\t%-30s : %s\n", "Rootkey-Support Status", rootkey_status_cfg[status_idx]);
    return NPU_OK;
#else
    return NPU_ERR_CODE_NOT_SUPPORT;
#endif
}

void print_npu_spod_info(struct dcmi_spod_info *spod_info, int dpu_count)
{
    const npu_chip_ops *chip_ops = npu_get_chip_ops();

    if (chip_ops != NULL && chip_ops->print_spod != NULL) {
        return chip_ops->print_spod(spod_info, dpu_count);
    }
}

int show_ascend_chip_spod_info(struct npu_smi_operate_info *operate_info)
{
    int ret;
    enum dcmi_unit_type device_type = NPU_TYPE;
    int dpu_count = -1; /* 默认 -1(NA)，仅A5的POD形态会查询并覆盖；A5之前不传dpu_count */
    struct dcmi_spod_info spod_info = {0};
    unsigned int spod_info_size = sizeof(struct dcmi_spod_info);

    const struct npu_feature_map_t *feature_map = npu_get_feature_map();
    if (feature_map != NULL && !feature_map->support_spod_info) {
        gplog(LOG_ERR, "This device does not support get spod info.");
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    ret = npu_get_device_type(operate_info->id, operate_info->chip_id, &device_type);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Call npu_get_device_type failed. ret is %d.", ret);
        return dcmi_to_npu_error_code(ret);
    }

    if (device_type == NPU_TYPE) {
#ifndef NPU_SMI_V2
        ret = dcmi_get_device_info(operate_info->id, operate_info->chip_id, DCMI_MAIN_CMD_CHIP_INF,
                                   DCMI_CHIP_INF_SUB_CMD_SPOD_INFO, &spod_info, &spod_info_size);
#else
        ret = dcmiv2_get_device_info(operate_info->id, DCMI_MAIN_CMD_CHIP_INF, DCMI_CHIP_INF_SUB_CMD_SPOD_INFO,
                                     &spod_info, &spod_info_size);
#endif
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "Call dcmi_get_device_info failed. ret is %d. main_cmd is %d, sub_cmd is %d.", ret,
                  DCMI_MAIN_CMD_CHIP_INF, DCMI_CHIP_INF_SUB_CMD_SPOD_INFO);
            return dcmi_to_npu_error_code(ret);
        }

        if (((g_mainboard_info.mainboard_id >> DCMI_SHIFT_FIVE_BITS) & A5_MAINBOARD_ID_MASK) ==
            MAINBOARD_ID_HIGH_3BIT_POD) {
            unsigned int dpu_count_ui = 0;
            /* 仅A5的POD形态查询dpu count；A5之前不进入此分支，dpu_count 保持 -1(NA) */
            ret = dcmiv2_get_dpucount_info(operate_info->id, &dpu_count_ui);
            if (ret != DCMI_OK) {
                gplog(LOG_ERR, "Call dcmiv2_get_dpucount_info failed. (dev_id=%d, ret=%d)", operate_info->id, ret);
                /* 失败时将 dpu count 置为 -1（NA），并将 ret 置为 NPU_OK 继续执行 */
                dpu_count = -1;
                ret = NPU_OK;
            } else {
                dpu_count = (int)dpu_count_ui;
            }
        }
    } else {
        gplog(LOG_ERR, "device_type %d is not support.", device_type);
        return NPU_ERR_CODE_NOT_SUPPORT;
    }
    print_npu_spod_info(&spod_info, dpu_count);
    return ret;
}

int show_ascend_chip_sio_info(struct npu_smi_operate_info *operate_info)
{
    int ret;
    enum dcmi_unit_type device_type = NPU_TYPE;
    struct dcmi_sio_crc_err_statistics_info sio_info = {0};
    unsigned int sio_info_size = sizeof(struct dcmi_sio_crc_err_statistics_info);

    const struct npu_feature_map_t *feature_map = npu_get_feature_map();
    if (feature_map != NULL && !feature_map->support_sio_info) {
        gplog(LOG_ERR, "This device does not support get SIO info.");
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    ret = npu_get_device_type(operate_info->id, operate_info->chip_id, &device_type);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Call npu_get_device_type failed. ret is %d.", ret);
        return dcmi_to_npu_error_code(ret);
    }

    if (device_type == NPU_TYPE) {
#ifndef NPU_SMI_V2
        ret = dcmi_get_device_info(operate_info->id, operate_info->chip_id, DCMI_MAIN_CMD_SIO,
                                   DCMI_SIO_SUB_CMD_CRC_ERR_STATISTICS, &sio_info, &sio_info_size);
#else
        ret = dcmiv2_get_device_info(operate_info->id, DCMI_MAIN_CMD_SIO, DCMI_SIO_SUB_CMD_CRC_ERR_STATISTICS,
                                     &sio_info, &sio_info_size);
#endif
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "Call dcmi_get_device_info failed. ret is %d. main_cmd is %d, sub_cmd is %d.", ret,
                  DCMI_MAIN_CMD_SIO, DCMI_SIO_SUB_CMD_CRC_ERR_STATISTICS);
            return dcmi_to_npu_error_code(ret);
        }
    } else {
        gplog(LOG_ERR, "device_type %d is not support.", device_type);
        return NPU_ERR_CODE_NOT_SUPPORT;
    }
    print_npu_sio_info(&sio_info);
    return ret;
}

int show_ascend_chip_cpu_freq_up_info(struct npu_smi_operate_info *operate_info)
{
    int ret;
    int flag = 0;
    char *cpu_freq_up[] = {"1.9GHz", "1.0GHz"};

    ret = dcmi_get_device_cpu_freq_info(operate_info->id, operate_info->chip_id, &flag);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_cpu_freq_info failed. err is %d.", ret);
        return dcmi_to_npu_error_code(ret);
    }

    printf("\t%-30s : %s\n", "CPU-Freq Info", cpu_freq_up[flag]);
    return NPU_OK;
}

int show_work_tops(struct npu_smi_operate_info *operate_info)
{
    int ret;
    enum dcmi_unit_type device_type = INVALID_TYPE;
    DCMI_LP_CUR_TOPS_STRU cur_tops_stru = {0};
    DCMI_LP_TOPS_DETAILS_STRU tops_details_stru = {0};
    unsigned int cur_tops_len = sizeof(cur_tops_stru);
    unsigned int tops_details_len = sizeof(tops_details_stru);

    if (operate_info == NULL) {
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    ret = dcmi_get_device_type(operate_info->id, operate_info->chip_id, &device_type);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_type failed. err is %d.", ret);
        return dcmi_to_npu_error_code(ret);
    }

    if (device_type != NPU_TYPE) {
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    ret = dcmi_get_device_info(operate_info->id, operate_info->chip_id, DCMI_MAIN_CMD_LP, DCMI_LP_SUB_CMD_TOPS_DETAILS,
                               &tops_details_stru, &tops_details_len);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_info failed. err is %d, command is %d", ret, DCMI_LP_SUB_CMD_TOPS_DETAILS);
        return dcmi_to_npu_error_code(ret);
    }

    ret = dcmi_get_device_info(operate_info->id, operate_info->chip_id, DCMI_MAIN_CMD_LP, DCMI_LP_SUB_CMD_GET_WORK_TOPS,
                               &cur_tops_stru, &cur_tops_len);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_info failed. err is %d", ret);
        return dcmi_to_npu_error_code(ret);
    }

    ret = show_work_tops_v2(&cur_tops_stru, &tops_details_stru);
    if (ret != NPU_OK) {
        printf("\tfail to get %s\n", "nve level");
        gplog(LOG_ERR, "show_work_tops_v2 failed. err is %d", ret);
    }
    return ret;
}

int show_work_tops_v2(DCMI_LP_CUR_TOPS_STRU *cur_tops_stru, DCMI_LP_TOPS_DETAILS_STRU *tops_details_stru)
{
    unsigned int tops_index = (*cur_tops_stru).work_tops;
    unsigned int aic_freq = (*tops_details_stru).each_work_tops[tops_index].aic_freq;
    unsigned int cpu_freq = (*tops_details_stru).each_work_tops[tops_index].cpu_freq;
    unsigned int aic_vol = (*tops_details_stru).each_work_tops[tops_index].aic_vol;
    unsigned int cpu_vol = (*tops_details_stru).each_work_tops[tops_index].cpu_vol;

    DCMI_AICFRQ_TOPS_STRU aicfreq_table[] = {{1224, "20T"}, {1000, "16T"}, {500, "8T"}, {250, "4T"}};

    int ret = NPU_ERR_CODE_INVALID_PARAMETER;
    size_t table_index;
    size_t table_size = sizeof(aicfreq_table) / sizeof(aicfreq_table[0]);
    for (table_index = 0; table_index < table_size; table_index++) {
        if (aicfreq_table[table_index].aic_freq == aic_freq) {
            double cpu_freq_ghz = cpu_freq / 1000.0;
            printf("\t%-30s : %s%s%.1f%s\n", "nve level", aicfreq_table[table_index].tops, "_", cpu_freq_ghz, "GHz");
            gplog(LOG_INFO, "aic_freq:%u, cpu_freq:%u, aic_vol:%u, cpu_vol:%u", aic_freq, cpu_freq, aic_vol, cpu_vol);
            return NPU_OK;
        }
    }
    return ret;
}

int show_tls_cert_period_info(struct npu_smi_operate_info *operate_info)
{
#ifndef _WIN32
    int ret;
    unsigned char buf;

    const struct npu_feature_map_t *feature_map = npu_get_feature_map();
    if (feature_map != NULL && !feature_map->support_cert) {
        gplog(LOG_ERR, "Only support ascend910A2, ascend910_93, ascend310P and ascend950.");
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    if ((dcmi_board_type_is_310p_duo_chips() || dcmi_board_chip_type_is_ascend_910_93()) &&
        (operate_info->chip_id != 0)) {
        gplog(LOG_OP, "The Atlas 300I Duo card and 910_93 is only supported on chip 0.");
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

#ifndef NPU_SMI_V2
    ret = dcmi_get_user_config(operate_info->id, operate_info->chip_id, CERT_CONFIG_EXPIRED, 1, &buf);
#else
    ret = dcmiv2_get_device_user_config(operate_info->id, CERT_CONFIG_EXPIRED, 1, &buf);
#endif
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Dcmi get period info failed. err is %d.", ret);
        return dcmi_to_npu_error_code(ret);
    }

    printf("\t%-30s : %u days\n", "Certificate validity period", buf);
    return NPU_OK;
#else
    return NPU_ERR_CODE_NOT_SUPPORT;
#endif
}

int show_ascend_chip_hccs_avail_credit_info(struct npu_smi_operate_info *operate_info)
{
    int ret;
    struct dcmi_hccs_credit_info hccs_credit_info = {0};

    ret = dcmi_get_hccs_avail_credit_info(operate_info->id, operate_info->chip_id, &hccs_credit_info);
    if (ret != DCMI_OK) {
        return dcmi_to_npu_error_code(ret);
    }

    if (ret == NPU_ERR_CODE_NOT_SUPPORT_IN_CONTAINER) {
        gplog(LOG_ERR, "HCCS avail credit num has not updated for more than 48s.\n");
#ifdef ORIENT_CH
        printf("XLink avail credit num has not updated for more than 48s.\n");
#else
        printf("HCCS avail credit num has not updated for more than 48s.\n");
#endif
        return ret;
    }

    printf_hccs_avail_credit_info(operate_info->id, &hccs_credit_info);
    return NPU_OK;
}

int show_ascend_chip_cpu_num_info(struct npu_smi_operate_info *operate_info)
{
    int ret;
    unsigned char cpu_num_config[DCMI_CPU_NUM_CFG_LEN] = {0};

    ret = dcmi_get_device_cpu_num_config(operate_info->id, operate_info->chip_id, cpu_num_config, DCMI_CPU_NUM_CFG_LEN);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_cpu_num_config failed. err is %d", ret);
        return dcmi_to_npu_error_code(ret);
    }

    // 添加校验-v参数及解析成cpu_num_config, 海思接口顺序排列与实际习惯不符，对外顺序表现为AI、Ctrl、Data
    printf("\t%-30s : %u\n", "Current AI CPU number", cpu_num_config[2]);      // 海思入参2对应（AI）
    printf("\t%-30s : %u\n", "Current control CPU number", cpu_num_config[0]); // 海思入参0对应（Ctrl）
    printf("\t%-30s : %u\n", "Current data CPU number", cpu_num_config[1]);    // 海思入参1对应（Data）

    return NPU_OK;
}

int show_ascend_chip_custom_op_info(struct npu_smi_operate_info *operate_info)
{
    int ret;
    int flag = 0;
    char *custom_op[] = {"False", "True"};

    ret = dcmi_get_custom_op_status(operate_info->id, operate_info->chip_id, &flag);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_custom_op_status failed. err is %d", ret);
        return dcmi_to_npu_error_code(ret);
    }
    printf("\t%-30s : %s\n", "Custom-op Status", custom_op[flag]);
    return NPU_OK;
}

int show_ascend_chip_custom_op_secverify_enable_info(struct npu_smi_operate_info *operate_info)
{
    int ret;
    unsigned char enable = 0;
    char *custom_op_secverify[] = {"False", "True"};
    enum dcmi_unit_type device_type = INVALID_TYPE;

    if (operate_info == NULL) {
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    ret = npu_get_device_type(operate_info->id, operate_info->chip_id, &device_type);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "npu_get_device_type failed. err is %d", ret);
        return NPU_ERR_CODE_DCMI_FUN_FAIL;
    }
    // chip为mcu时不涉及查询enable
    if (device_type != NPU_TYPE) {
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    ret = dcmi_get_custom_op_secverify_enable(operate_info->id, operate_info->chip_id, &enable);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "failed to query custom op secverify enable. err is %d.\n", ret);
        return dcmi_to_npu_error_code(ret);
    }

    printf("\t%-30s : %s\n", "Custom-op-secverify-enable", custom_op_secverify[enable]);
    return ret;
}

int show_ascend_chip_custom_op_secverify_mode_info(struct npu_smi_operate_info *operate_info)
{
    int ret;
    unsigned int mode;
    enum dcmi_unit_type device_type = NPU_TYPE;

    if (operate_info == NULL) {
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    ret = npu_get_device_type(operate_info->id, operate_info->chip_id, &device_type);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "npu_get_device_type failed. err is %d", ret);
        return NPU_ERR_CODE_DCMI_FUN_FAIL;
    }
    // chip为mcu时不涉及查询enable
    if (device_type != NPU_TYPE) {
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    ret = dcmi_get_custom_op_secverify_mode(operate_info->id, operate_info->chip_id, &mode);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "failed to query custom_op_secverify_mode. (card_id=%d, chip_id=%d, ret=%d).", operate_info->id,
              operate_info->chip_id, ret);
        return dcmi_to_npu_error_code(ret);
    }
    printf("\t%-30s : %u\n", "Custom-op-secverify-mode", mode);
    return ret;
}

int npu_get_chip_memory_usages_info(int card_id, int chip_id, struct npu_chip_usages_info *usages_info)
{
    int ret = 0;

    const struct npu_feature_map_t *feature_map = npu_get_feature_map();
    if (feature_map != NULL && feature_map->need_get_device_type) {
        enum dcmi_unit_type device_type = INVALID_TYPE;

        ret = npu_get_device_type(card_id, chip_id, &device_type);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "npu_get_device_type failed. err is %d", ret);
            return NPU_ERR_CODE_DCMI_FUN_FAIL;
        }

        if (device_type == MCU_TYPE) {
            return NPU_ERR_CODE_NOT_SUPPORT;
        } else {
            return NPU_OK;
        }
    }

    ret = dcmi_get_device_memory_info_v3(card_id, chip_id, &usages_info->memory_size_info_M);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_memory_info_v3 failed. err is %d", ret);
        return dcmi_to_npu_error_code(ret);
    }
    ret = npu_get_ddr_usage(card_id, chip_id, &usages_info->memory_usage);
    if (ret != NPU_OK) {
        gplog(LOG_ERR, "npu_get_ddr_usage failed. err is %d", ret);
        return ret;
    }
    ret = npu_get_ddr_bandwidth_usage(card_id, chip_id, &usages_info->memory_bandwidth_usage);
    if ((ret != NPU_OK) && (ret != NPU_ERR_CODE_NOT_SUPPORT)) {
        gplog(LOG_ERR, "npu_get_ddr_bandwidth_usage failed. err is %d", ret);
        return ret;
    }
    return NPU_OK;
}

bool check_result_for_npu_get_hbm_info(enum npu_chip_type chip_type)
{
    return (chip_type == NPU_CHIP_910 || chip_type == NPU_CHIP_910B || chip_type == NPU_CHIP_910_93 ||
            chip_type == NPU_CHIP_950);
}

int npu_get_util_info_simultaneously(int card_id, int chip_index, struct npu_chip_usages_info *usages_info)
{
    int ret;
    struct dcmi_multi_utilization_info util_info = {0};
#ifdef NPU_SMI_V2
    ret = dcmiv2_get_device_multi_utilization_rate(card_id, &util_info);
#else
    ret = dcmi_get_device_multi_utilization_rate(card_id, chip_index, &util_info);
#endif
    if ((ret != DCMI_OK) && (ret != DCMI_ERR_CODE_NOT_SUPPORT)) {
        gplog(LOG_ERR, "dcmi_get_npu_device_utilization_rate_v2 failed. err is %d", ret);
        return NPU_ERR_CODE_DCMI_FUN_FAIL;
    }
    usages_info->aicore_usage = util_info.aicore_util;
    usages_info->aicube_usage = util_info.aic_util;
    usages_info->aivector_usage = util_info.aiv_util;
    usages_info->npu_utilization_usage = util_info.npu_util;

    return NPU_OK;
}

int get_memory_info(int card_id, int chip_id, struct npu_chip_usages_info *usages_info, enum npu_chip_type chip_type)
{
    int ret;

    ret = npu_get_chip_memory_usages_info(card_id, chip_id, usages_info);
    if (ret != NPU_OK) {
        gplog(LOG_ERR, "npu_get_chip_memory_usages_info. err is %d", ret);
        return ret;
    }

    if (check_result_for_npu_get_hbm_info(chip_type)) {
        ret = npu_get_hbm_info(card_id, chip_id, usages_info);
        if (ret != NPU_OK) {
            gplog(LOG_ERR, "npu_get_hbm_info. err is %d", ret);
            return ret;
        }
    }

    return NPU_OK;
}

int npu_get_chip_usages_info(int card_id, int chip_id, struct npu_chip_usages_info *usages_info)
{
    int ret = NPU_OK;
    enum npu_chip_type chip_type = npu_get_chip_type();
    const struct npu_feature_map_t *feature_map = npu_get_feature_map();

    ret = get_memory_info(card_id, chip_id, usages_info, chip_type);
    if (ret != NPU_OK) {
        return ret;
    }

    if (feature_map->support_get_info_simult) {
        ret = npu_get_util_info_simultaneously(card_id, chip_id, usages_info);
        if (ret != NPU_OK) {
            gplog(LOG_ERR, "npu_get_util_info_simultaneously failed. err is %d", ret);
            return ret;
        }
    } else {
        ret = npu_get_ai_core_usage(card_id, chip_id, &usages_info->aicore_usage);
        if (ret != NPU_OK) {
            gplog(LOG_ERR, "npu_get_ai_core_usage failed. err is %d", ret);
            return ret;
        }
    }

    ret = npu_get_ai_cpu_usage(card_id, chip_id, &usages_info->aicpu_usage);
    if (ret != NPU_OK) {
        gplog(LOG_ERR, "npu_get_ai_cpu_usage failed. err is %d", ret);
        return ret;
    }

    ret = npu_get_ctrl_cpu_usage(card_id, chip_id, &usages_info->ctrlcpu_usage);
    if ((ret != NPU_OK) && (ret != NPU_ERR_CODE_NOT_SUPPORT)) {
        gplog(LOG_ERR, "npu_get_ctrl_cpu_usage failed. err is %d", ret);
        return ret;
    }

    ret = npu_get_dvpp_info_usage(card_id, chip_id, &usages_info->dvpp_ratio);
    if ((ret != NPU_OK) && (ret != NPU_ERR_CODE_NOT_SUPPORT)) {
        gplog(LOG_ERR, "npu_get_dvpp_info_usage failed. err is %d", ret);
        return ret;
    }

    ret = npu_get_vector_core_usage(card_id, chip_id, &usages_info->vectorcore_usage);
    if (ret != NPU_OK) {
        gplog(LOG_ERR, "npu_get_vector_core_usage failed. err is %d", ret);
        return ret;
    }

    return ret;
}

int show_ascend_chip_usages_info(struct npu_smi_operate_info *operate_info)
{
    int ret;
    struct npu_chip_usages_info *device_info = NULL;

    // 200SOC 容器中计算组件不支持查询usages，后续计算组件功能OK后，需要放开
    if ((npu_board_type_is_soc() == TRUE) && (npu_is_in_docker() == TRUE)) {
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    device_info = (struct npu_chip_usages_info *)malloc(sizeof(struct npu_chip_usages_info));
    if (device_info == NULL) {
        printf("Failed to alloc usages info memory.\n");
        return NPU_ERR_CODE_MEM_OPERATE_FAIL;
    }

    ret = memset_s(device_info, sizeof(struct npu_chip_usages_info), 0, sizeof(struct npu_chip_usages_info));
    if (ret != EOK) {
        gplog(LOG_ERR, "memset_s failed. err is %d.", ret);
        free(device_info);
        device_info = NULL;
        return NPU_ERR_CODE_SECURE_FUN_FAIL;
    }

    ret = npu_get_chip_usages_info(operate_info->id, operate_info->chip_id, device_info);
    if (ret != NPU_OK) {
        gplog(LOG_ERR, "npu_get_chip_usages_info failed. err is %d.", ret);
        free(device_info);
        device_info = NULL;
        return ret;
    }

    print_chip_usages_info(device_info);
    free(device_info);
    device_info = NULL;

    return ret;
}

int show_ascend_op_timeout_info(struct npu_smi_operate_info *operate_info)
{
    int ret;
    struct ts_dcmi_ctrl_msg_body_t ts_msg = {0};
    ts_msg.msg_type = DCMI_TYPE_STARS_TASK_TIMEOUT_GET;
    unsigned int ts_msg_size = sizeof(struct ts_dcmi_ctrl_msg_body_t);

    const struct npu_feature_map_t *feature_map = npu_get_feature_map();
    if (feature_map != NULL && !feature_map->support_show_op_timeout) {
        gplog(LOG_ERR, "This device does not support set task op timeout info.");
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

#ifdef NPU_SMI_V2
    ret = dcmiv2_get_device_info(operate_info->id, DCMI_MAIN_CMD_TS, DCMI_TS_SUB_CMD_COMMON_MSG, &ts_msg, &ts_msg_size);
#else
    ret = dcmi_get_device_info(operate_info->id, operate_info->chip_id, DCMI_MAIN_CMD_TS, DCMI_TS_SUB_CMD_COMMON_MSG,
                               &ts_msg, &ts_msg_size);
#endif
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_info failed. err is %d", ret);
        return dcmi_to_npu_error_code(ret);
    }

    print_op_timeout_info(&ts_msg);
    return ret;
}

static int qos_master_id_is_invalid(int master_id)
{
    if (master_id <= 0 || master_id >= QOS_MASTER_ID_MAX || master_id == QOS_MASTER_ID_INVALID ||
        master_id == QOS_MASTER_ID_AIC_DATA || master_id == QOS_MASTER_ID_AIV_DATA) {
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }
    if (npu_get_chip_type() == NPU_CHIP_950) {
        if (master_id == QOS_MASTER_ID_VDEC || master_id == QOS_MASTER_ID_ROCE || master_id == QOS_MASTER_ID_NIC ||
            master_id == QOS_MASTER_ID_PCIE) {
            return NPU_ERR_CODE_INVALID_PARAMETER;
        }
    }
    return NPU_OK;
}

static bool qos_master_id_is_dvpp(int master_id)
{
    bool is_dvpp_flag = (master_id == QOS_MASTER_ID_VPC || master_id == QOS_MASTER_ID_JPGE ||
                         master_id == QOS_MASTER_ID_JPGD);
    if (npu_get_chip_type() == NPU_CHIP_910_93) {
        return (master_id == QOS_MASTER_ID_VDEC || is_dvpp_flag);
    } else {
        return is_dvpp_flag;
    }
}

static int qos_core_index_is_invalid(int master_id, int core_index)
{
    int core_max = QOS_CORE_INDEX_MAX;
    switch (master_id) {
#ifdef NPU_SMI_V2
        case QOS_MASTER_ID_AIC_INS:
            core_max = QOS_CORE_INDEX_AIC_MAX;
            break;
        case QOS_MASTER_ID_AIV_INS:
            core_max = QOS_CORE_INDEX_AIV_MAX;
            break;
        case QOS_MASTER_ID_SDMA:
            core_max = QOS_CORE_INDEX_SDMA_MAX;
            break;
#endif
        default:
            break;
    }
    return (core_index < QOS_CORE_INDEX_MIN || core_index > core_max) ? NPU_ERR_CODE_INVALID_PARAMETER : NPU_OK;
}

static int qos_info_para_parse(struct npu_smi_operate_info *operate_info, struct dcmi_qos_master_config *qos_cfg,
                               unsigned int *sub_cmd)
{
    int ret;
    int core_index = 0;
    char *str = operate_info->sdata;

    ret = str2int(&qos_cfg->master, str);
    if (ret != NPU_OK || qos_master_id_is_invalid(qos_cfg->master) != NPU_OK) {
        printf("Error parameter of master_id.\n");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    str += strlen(str) + 1;
    ret = str2int(&core_index, str);
    if (ret != NPU_OK || qos_core_index_is_invalid(qos_cfg->master, core_index) != NPU_OK) {
        printf("Error parameter of core_index.\n");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    if ((npu_get_chip_type() == NPU_CHIP_910_93) && (!qos_master_id_is_dvpp(qos_cfg->master))) {
        core_index = 0; // A3场景仅DVPP 和PCIE的唯一有效位0 支持bitmap查询，其余查询默认查询第一个核
    }

    *sub_cmd = (unsigned int)DCMI_QOS_SUB_CMD_MAKE_V2(qos_cfg->master, core_index, 0, DCMI_QOS_SUB_MASTER_CONFIG);
    return NPU_OK;
}

int show_ascend_qos_master(struct npu_smi_operate_info *operate_info)
{
    int ret;
    struct dcmi_qos_master_config qos_cfg = {0};
    unsigned int sub_cmd;
    unsigned int qos_cfg_size = sizeof(qos_cfg);

    if (operate_info == NULL) {
        gplog(LOG_ERR, "operate_info is NULL.");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    if ((!dcmi_is_in_phy_privileged_docker_root()) && (!dcmi_is_in_phy_machine_root())) {
        printf("This command can be executed only by the root user on physical machine or "
               "on physical privilege container.\n");
        gplog(LOG_OP, "This command can be executed only by the root user on physical machine or "
                      "on physical privilege container.");
        return NPU_ERR_CODE_OPER_NOT_PERMITTED;
    }

    ret = qos_info_para_parse(operate_info, &qos_cfg, &sub_cmd);
    if (ret != NPU_OK) {
        return ret;
    }

    if (npu_get_chip_type() != NPU_CHIP_910_93 && npu_get_chip_type() != NPU_CHIP_950) {
        gplog(LOG_ERR, "This device does not support query qos master config.");
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

#ifdef NPU_SMI_V2
    ret = dcmiv2_get_device_info(operate_info->id, DCMI_MAIN_CMD_QOS, sub_cmd, &qos_cfg, &qos_cfg_size);
#else
    ret = dcmi_get_device_info(operate_info->id, operate_info->chip_id, DCMI_MAIN_CMD_QOS, sub_cmd, &qos_cfg,
                               &qos_cfg_size);
#endif
    if (ret != DCMI_OK) {
        if (ret == DCMI_ERR_CODE_INVALID_PARAMETER) {
            printf("This core_index is unavailable for the current device. Try using other parameter values.\n");
        } else {
            gplog(LOG_ERR, "dcmi_get_device_info failed. (ret=%d)", ret);
        }
        return dcmi_to_npu_error_code(ret);
    }

    print_qos_master_info(&qos_cfg);
    return ret;
}

int qos_mata_info_para_parse(struct npu_smi_operate_info *operate_info, unsigned int *sub_cmd)
{
    int mpamid = operate_info->watch_delay;
    if (mpamid < 0 || mpamid > QOS_MATA_MPAMID_MAX) {
        printf("Error parameter of mpamid.\n");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }
    *sub_cmd = DCMI_QOS_SUB_CMD_MAKE(mpamid, DCMI_QOS_SUB_MATA_CONFIG);
    return NPU_OK;
}

int show_ascend_qos_mata_config_info(struct npu_smi_operate_info *operate_info)
{
    int ret = NPU_OK;
    struct dcmi_qos_mata_config mata_cfg = {0};
    unsigned int sub_cmd;
    unsigned int mata_cfg_size = sizeof(mata_cfg);
    enum npu_chip_type chip_type = npu_get_chip_type();

    if (operate_info == NULL) {
        gplog(LOG_ERR, "operate_info is NULL.");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    if (!dcmi_is_in_phy_privileged_docker_root() && !dcmi_is_in_phy_machine_root()) {
        printf("This command can be executed only by the root user on physical machine or "
               "on physical privilege container.\n");
        gplog(LOG_OP, "This command can be executed only by the root user on physical machine or "
                      "on physical privilege container.");
        return NPU_ERR_CODE_OPER_NOT_PERMITTED;
    }

    ret = qos_mata_info_para_parse(operate_info, &sub_cmd);
    if (ret != NPU_OK) {
        return ret;
    }

    if (chip_type != NPU_CHIP_910_93 && chip_type != NPU_CHIP_950) {
        gplog(LOG_ERR, "This device does not support query qos mata config.");
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

#ifdef NPU_SMI_V2
    ret = dcmiv2_get_device_info(operate_info->id, DCMI_MAIN_CMD_QOS, sub_cmd, &mata_cfg, &mata_cfg_size);
#else
    ret = dcmi_get_device_info(operate_info->id, operate_info->chip_id, DCMI_MAIN_CMD_QOS, sub_cmd, &mata_cfg,
                               &mata_cfg_size);
#endif
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_info failed. (ret=%d)", ret);
        return dcmi_to_npu_error_code(ret);
    }

    print_qos_mata_info(&mata_cfg);
    return ret;
}

void print_current_fault_info(struct dcmi_event *event_buf, int output_event_cnt)
{
    printf("\t%-30s : %d\n", "Fault Event Count", output_event_cnt);
    if (output_event_cnt <= 0) {
        printf("\t%-30s : %s\n", "Fault Event Information", "NA");
        return;
    }
    for (int i = 0; i < output_event_cnt; i++) {
        printf("\t%-30s : event id=0x%X, severity=%u, node type ex=%u, node id=%u, "
               "sub node type ex=%u, sub node id=%u\n",
               i ? "" : "Fault Event Information", event_buf[i].event_t.dms_event.event_id,
               event_buf[i].event_t.dms_event.severity, event_buf[i].event_t.dms_event.node_type_ex,
               event_buf[i].event_t.dms_event.node_id, event_buf[i].event_t.dms_event.sub_node_type_ex,
               event_buf[i].event_t.dms_event.sub_node_id);
    }
}

int show_ascend_chip_current_fault_event_info(struct npu_smi_operate_info *operate_info)
{
    int output_event_cnt = 0;
    int ret;
    struct dcmi_event *event_buf;
    const npu_chip_attrs *chip_attrs = npu_get_chip_attrs();

    event_buf = (struct dcmi_event *)calloc(MAX_EVENT_CNT, sizeof(struct dcmi_event));
    if (event_buf == NULL) {
        return NPU_ERR_CODE_MEM_OPERATE_FAIL;
    }

    if ((chip_attrs != NULL) && (chip_attrs->npu_smi_version != NPU_SMI_VERSION_2)) {
        ret = dcmi_get_device_current_fault_event(operate_info->id, operate_info->chip_id, event_buf, MAX_EVENT_CNT,
                                                  &output_event_cnt);
    } else {
        ret = dcmiv2_get_device_current_fault_event(operate_info->id, event_buf, MAX_EVENT_CNT, &output_event_cnt);
    }

    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_current_fault_event failed. err is %d", ret);
        free(event_buf);
        return dcmi_to_npu_error_code(ret);
    }
    print_current_fault_info(event_buf, output_event_cnt);
    free(event_buf);
    return NPU_OK;
}

STATIC int show_custom_op_secverify_cert_chip_info(struct cert_show_info *cert_info,
                                                   struct npu_smi_operate_info *operate_info,
                                                   unsigned int *show_info_size)
{
    int ret;
    enum dcmi_unit_type device_type = NPU_TYPE;

    if (operate_info == NULL) {
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    ret = dcmi_get_device_type(operate_info->id, operate_info->chip_id, &device_type);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_type failed. err is %d", ret);
        return NPU_ERR_CODE_DCMI_FUN_FAIL;
    }
    // chip为mcu时不涉及查询客户证书
    if (device_type != NPU_TYPE) {
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    if (dcmi_check_run_in_docker() && (!dcmi_check_run_in_privileged_docker())) {
        gplog(LOG_OP, "This environment does not support get custom op secverify cert info.");
        return NPU_ERR_CODE_OPER_NOT_PERMITTED;
    }

    if (getgid() != 0 && !dcmi_is_in_root_group()) {
        return NPU_ERR_CODE_OPER_NOT_PERMITTED;
    }

    const struct npu_feature_map_t *feature_map = npu_get_feature_map();
    if ((feature_map != NULL && !feature_map->support_custom_op_secverify_cert) ||
        (npu_check_npu_chip_id(operate_info->id, operate_info->chip_id) != NPU_OK)) {
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    ret = dcmi_get_custom_op_secverify_cert(operate_info->id, operate_info->chip_id, (char *)cert_info, show_info_size);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Failed to get %s. err is %d.", operate_info->stype, ret);
        return dcmi_to_npu_error_code(ret);
    }

    return NPU_OK;
}

STATIC int print_custom_op_secverify_cert_info(int ret, struct cert_show_info *cert_info)
{
    if (ret == NPU_ERR_CODE_FILE_OPERATE_FAIL) {
        printf("The certificate does not exist.\n");
        ret = NPU_OK;
    } else if (ret == NPU_OK) {
        printf("\t%-30s : %s\n", "Subject", cert_info->subject);
        printf("\t%-30s : %s\n", "Issuer", cert_info->issuer);
        printf("\t%-30s : %s\n", "Start time", cert_info->start_time); // 返回的start_time中已包含换行符
        printf("\t%-30s : %s\n", "End time", cert_info->end_time);     // 返回的end_time中已包含换行符
    }
    return ret;
}

int show_custom_op_secverify_cert_info(struct npu_smi_operate_info *operate_info)
{
    int ret;

    struct cert_show_info cert_info[CUSTOM_OP_SECVERIFY_CERT_NUM_MAX] = {0};
    unsigned int show_info_size = 0;
    int i = 0;

    ret = show_custom_op_secverify_cert_chip_info(cert_info, operate_info, &show_info_size);
    if (ret == NPU_ERR_CODE_FILE_OPERATE_FAIL) {
        printf("\tThe certificate does not exist.\n");
        ret = NPU_OK;
    }
    if (ret == NPU_ERR_CODE_OPER_NOT_PERMITTED) {
        printf("\tIt is not supported to query certificate information.\n");
        ret = NPU_OK;
    }
    for (i = 0; i * sizeof(struct cert_show_info) < show_info_size; i++) {
        printf("\tcustom_op_secverify_cert %d info\n", i + 1);
        ret = print_custom_op_secverify_cert_info(ret, &cert_info[i]);
    }

    return ret;
}

int npu_get_saturation_mode(int card_id, int device_id, unsigned int *enable_flag, unsigned int msg_type)
{
    int ret;

    if (enable_flag == NULL) {
        gplog(LOG_ERR, "enable_flag is NULL.");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    if (dcmi_check_vnpu_in_docker_or_virtual(card_id) == TRUE) {
        // 算力切分场景下，不支持该命令
        printf("This command cannot be executed on a vnpu.\n");
        gplog(LOG_OP, "In the vNPU scenario, this device does not support dcmi_get_saturation_mode.");
        return NPU_ERR_CODE_OPER_NOT_PERMITTED;
    }

    const struct npu_feature_map_t *feature_map = npu_get_feature_map();
    if (feature_map != NULL && !feature_map->support_saturation_mode) {
        gplog(LOG_ERR, "This device does not support get saturation mode.");
        return NPU_ERR_CODE_NOT_SUPPORT;
    }

    ret = dcmi_get_saturation_mode(card_id, device_id, enable_flag, msg_type);
    if (ret == DCMI_ERR_CODE_CONFIG_INFO_NOT_EXIST) {
        printf("The valid state is not set, please set saturation mode first.\n");
    }
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "Failed to get saturation mode. (card_id=%d, device_id=%d, ret=%d).", card_id, device_id, ret);
        return dcmi_to_npu_error_code(ret);
    }

    return NPU_OK;
}

STATIC int show_saturation_mode(struct npu_smi_operate_info *operate_info, unsigned int msg_type)
{
    int ret;
    unsigned int enable_flag;
    int card_count = 0;
    int card_id;
    int card_id_list[MAX_CARD_NUM] = {0};
    int device_id;
    int device_num = 0;
    int chip_index = 0;
    int mcu_id = 0;
    int cpu_id = 0;
    struct saturation_mode_info mode_info[MAX_CARD_NUM] = {{0}};

    if (msg_type != DCMI_TYPE_ATOMIC_BF16_OVERFLOW_MODE_GET && msg_type != DCMI_TYPE_ATOMIC_INT_OVERFLOW_MODE_GET) {
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    ret = dcmi_get_card_list(&card_count, card_id_list, MAX_CARD_NUM);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_card_list failed. (ret=%d).", ret);
        return dcmi_to_npu_error_code(ret);
    }

    for (card_id = 0; card_id < card_count; card_id++) {
        ret = dcmi_get_device_id_in_card(card_id_list[card_id], &device_num, &mcu_id, &cpu_id);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "dcmi_get_device_id_in_card failed. (card_id=%d, ret=%d)", card_id_list[card_id], ret);
            return dcmi_to_npu_error_code(ret);
        }
        for (device_id = 0; device_id < device_num; device_id++) {
            ret = npu_get_saturation_mode(card_id_list[card_id], device_id, &enable_flag, msg_type);
            if (ret != NPU_OK) {
                gplog(LOG_ERR, "npu_get_saturation_mode failed. (card_id=%d, device_id=%d, ret=%d).",
                      card_id_list[card_id], device_id, ret);
                return ret;
            }
            mode_info[chip_index].card_id = card_id_list[card_id];
            mode_info[chip_index].device_id = device_id;
            mode_info[chip_index].saturation_mode = enable_flag;
            chip_index++;
        }
    }

    print_saturation_mode_info(mode_info, MAX_CARD_NUM, chip_index, msg_type);

    return NPU_OK;
}

int show_bf16_saturation_mode(struct npu_smi_operate_info *operate_info)
{
    return show_saturation_mode(operate_info, DCMI_TYPE_ATOMIC_BF16_OVERFLOW_MODE_GET);
}

int show_int_saturation_mode(struct npu_smi_operate_info *operate_info)
{
    return show_saturation_mode(operate_info, DCMI_TYPE_ATOMIC_INT_OVERFLOW_MODE_GET);
}

void print_npu_spod_info_910_93(struct dcmi_spod_info *spod_info, int dpu_count)
{
    printf("\t%-30s : %u\n", "SDID", spod_info->sdid);
    printf("\t%-30s : %u\n", "Super Pod Size", spod_info->super_pod_size);
    printf("\t%-30s : %u\n", "Super Pod ID", spod_info->super_pod_id);
    printf("\t%-30s : %u\n", "Server Index", spod_info->server_index);
    /* A5之前不打印 Dpu Count，此处仅匹配函数签名 */
    (void)dpu_count;
}

void print_npu_spod_info_950(struct dcmi_spod_info *spod_info, int dpu_count)
{
    printf("\t%-30s : %u\n", "Super Pod Size", spod_info->super_pod_size);
    printf("\t%-30s : %u\n", "Super Pod ID", spod_info->super_pod_id);

    // pod mainboard_id bit[7:5]为000
    if (((g_mainboard_info.mainboard_id >> DCMI_SHIFT_FIVE_BITS) & A5_MAINBOARD_ID_MASK) ==
        MAINBOARD_ID_HIGH_3BIT_POD) {
        printf("\t%-30s : %u\n", "Chassis ID", spod_info->chassis_id);
        if (dpu_count == -1) {
            printf("\t%-30s : %s\n", "Dpu Count", "NA");
        } else {
            printf("\t%-30s : %d\n", "Dpu Count", dpu_count);
        }
    }
    printf("\t%-30s : %u\n", "Server Index", spod_info->server_index);
    printf("\t%-30s : %u\n", "Super Pod Type", spod_info->super_pod_type);
}

int show_ascend_swplugin_policy_info(struct npu_smi_operate_info *operate_info)
{
    int ret = NPU_OK;
    unsigned int swplugin_policy;
    unsigned int outbuf_size = sizeof(unsigned int);

    if (operate_info == NULL) {
        gplog(LOG_ERR, "operate_info is NULL.");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }

    if (dcmi_check_run_in_vm()) {
        printf("This command can be executed only by physical machine or on container.\n");
        gplog(LOG_OP, "This command can be executed only by physical machine or on container.");
        return NPU_ERR_CODE_OPER_NOT_PERMITTED;
    }

    if (!(dcmi_board_chip_type_is_ascend_910b() || dcmi_board_chip_type_is_ascend_910_93() ||
          dcmi_board_chip_type_is_ascend_950_card())) {
        gplog(LOG_OP, "This device does not support querying swplugin-policy.");
        return NPU_ERR_CODE_NOT_SUPPORT;
    }
#ifndef NPU_SMI_V2
    ret = dcmi_get_device_info(operate_info->id, operate_info->chip_id, DCMI_MAIN_CMD_UPGRADE,
                               DCMI_UPGRADE_SUB_TYPE_SWPLUGIN_POLICY, &swplugin_policy, &outbuf_size);
#else
    ret = dcmiv2_get_device_info(operate_info->id, DCMI_MAIN_CMD_UPGRADE, DCMI_UPGRADE_SUB_TYPE_SWPLUGIN_POLICY,
                                 &swplugin_policy, &outbuf_size);
#endif
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_info failed. (ret=%d)", ret);
        return dcmi_to_npu_error_code(ret);
    }

    printf("\t%-18s : %u\n", "swplugin_policy", swplugin_policy);
    return ret;
}

int get_pid_name(int pid, char *name, int name_len)
{
    int ret;
    FILE *fp = NULL;
    char filename[DCMI_BUFFER_SIZE] = {0};
    char line[DCMI_BUFFER_SIZE] = {0};
    char cmpstr[] = "Name";
    size_t i;
    int cnt = 0;
    int flag = 0;
    ret = sprintf_s(filename, DCMI_BUFFER_SIZE, "/proc/%d/status", pid);
    if (ret <= 0) {
        gplog(LOG_ERR, "sprintf_s failed.");
        return NPU_ERR_CODE_SECURE_FUN_FAIL;
    }
    fp = fopen(filename, "r");
    if (fp == NULL) {
        gplog(LOG_ERR, "open file %s failed errno(%d).", filename, errno);
        return NPU_ERR_CODE_DCMI_FUN_FAIL;
    }
    while (!feof(fp)) {
        if (fgets(line, DCMI_BUFFER_SIZE, fp) == NULL) {
            break;
        }
        if (strstr(line, cmpstr) != NULL) {
            flag = 1;
            break;
        }
    }
    if (flag == 1) {
        for (i = strlen(cmpstr); i < strlen(line); i++) {
            if ((line[i] == '\t') || (line[i] == ':') || (line[i] == '\n')) {
                continue;
            }
            if (cnt >= name_len - 1) {
                break;
            }
            name[cnt++] = line[i];
        }
        name[(cnt) + 1] = '\0';
    }
    (void)fclose(fp);
    fp = NULL;
    return NPU_OK;
}

static int show_chip_proc_info_privileged(struct dcmi_proc_mem_info *proc_info, int proc_nums)
{
    int ret;
    int i;
    char names[MAX_PROC_NUM_IN_DEVICE][NPU_PROCESS_NAME_MAX] = {{0}};

    ret = dcmi_fill_npu_proc_names(proc_info, proc_nums, names);
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_fill_npu_proc_names failed. err is %d", ret);
        return ret;
    }

    for (i = 0; i < proc_nums; i++) {
        printf("\tProcess id:%-7d Process name:%-17s Process memory(MB):%lu\n", proc_info[i].proc_id, names[i],
               (unsigned long)(proc_info[i].proc_mem_usage / BYTE_TO_KB_TRANS_VALUE / KB_TO_MB_TRANS_VALUE));
    }
    return NPU_OK;
}

int show_ascend_chip_proc_mem_info(struct npu_smi_operate_info *operate_info)
{
#ifndef _WIN32
    int ret;
    struct dcmi_proc_mem_info proc_info[MAX_PROC_NUM_IN_DEVICE] = {{0}};
    int proc_nums = 0;
    char proc_name[MAX_PROCESS_NAME_LEN] = {0};
    int i;
#ifndef NPU_SMI_V2
    ret = dcmi_get_device_resource_info(operate_info->id, operate_info->chip_id, proc_info, &proc_nums);
#else
    ret = dcmiv2_get_device_proc_mem_info(operate_info->id, proc_info, &proc_nums);
#endif
    if (ret != DCMI_OK) {
        gplog(LOG_ERR, "dcmi_get_device_resource_info failed. err is %d", ret);
        return dcmi_to_npu_error_code(ret);
    }
    if (proc_nums == 0) {
        printf("\tNo process in device.\n");
        return NPU_OK;
    }

    if (dcmi_check_run_in_privileged_docker()) {
        ret = show_chip_proc_info_privileged(proc_info, proc_nums);
        if (ret != NPU_OK) {
            gplog(LOG_ERR, "show_chip_proc_info_privileged failed. err is %d", ret);
            return dcmi_to_npu_error_code(ret);
        }
        return NPU_OK;
    }

    for (i = 0; i < proc_nums; i++) {
        ret = get_pid_name(proc_info[i].proc_id, proc_name, MAX_PROCESS_NAME_LEN);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "get_pid_name failed. err is %d", ret);
            printf("\tGet pid name failed.\n");
        }
        printf("\tProcess id:%-7d Process name:%-17s Process memory(MB):%lu\n", proc_info[i].proc_id, proc_name,
               (unsigned long)(proc_info[i].proc_mem_usage / BYTE_TO_KB_TRANS_VALUE / KB_TO_MB_TRANS_VALUE));
        ret = memset_s(proc_name, MAX_PROCESS_NAME_LEN, 0, MAX_PROCESS_NAME_LEN);
        if (ret != DCMI_OK) {
            gplog(LOG_ERR, "memset_s failed. ret is %d.", ret);
            return NPU_ERR_CODE_MEM_OPERATE_FAIL;
        }
    }
    return NPU_OK;
#else
    return NPU_ERR_CODE_NOT_SUPPORT;
#endif
}