/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "dev_info_data.h"
#include "hccn_log.h"
#include "ds_data.h"
#include "hccn_media_comm.h"

const media_match_item media_match_tbl[] = {
    {STR_MEDIA_TYPE_ELECTRICAL, MEDIA_TYPE_ELECTRICAL, "Electrical"},
    {STR_MEDIA_TYPE_LPO_OPTICAL, MEDIA_TYPE_OPTICAL, "Optical"},
    {STR_MEDIA_TYPE_ODSP_OPTICAL, MEDIA_TYPE_OPTICAL, "Optical"},
    {STR_MEDIA_TYPE_UNKNOWN, MEDIA_TYPE_UNKNOWN, "Unknown"},
    {STR_MEDIA_TYPE_NA, MEDIA_TYPE_UNKNOWN, "Unknown"},
};

void get_media_type_by_shell_result(int chip_id, char *shell_result, uint8_t *media_type)
{
    int media_tbl_count = ARRAY_SIZE_COMPUTE(media_match_tbl);
    const media_match_item *item = NULL;
    int i;

    for (i = 0; i < media_tbl_count; i++) {
        item = &media_match_tbl[i];
        if (strstr(shell_result, item->str_key) != NULL) {
            *media_type = item->media_type;
            break;
        }
    }
    if (i == media_tbl_count) {
        hccn_warn("chip_id:%d, shell_result can not get valid media type", chip_id);
        *media_type = (uint8_t)MEDIA_TYPE_UNKNOWN;
    }
}

const char *get_str_info_by_media_type(uint8_t media_type)
{
    int media_tbl_count = ARRAY_SIZE_COMPUTE(media_match_tbl);
    const media_match_item *item = NULL;
    int i;

    for (i = 0; i < media_tbl_count; i++) {
        item = &media_match_tbl[i];
        if (media_type == item->media_type) {
            return item->str_info;
        }
    }
    if (i == media_tbl_count) {
        hccn_warn("invalid media type:%u", media_type);
    }
    return UNKNOWN_STR;
}
