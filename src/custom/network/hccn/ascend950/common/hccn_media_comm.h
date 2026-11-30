/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
/*
 * Create: 2026-06-16
 */
#ifndef HCCN_MEDIA_COMM_H
#define HCCN_MEDIA_COMM_H

#include <stdint.h>

#define STR_MEDIA_TYPE_ELECTRICAL "media_type: Electrical"
#define STR_MEDIA_TYPE_LPO_OPTICAL "media_type: LPO Optical"
#define STR_MEDIA_TYPE_ODSP_OPTICAL "media_type: ODSP Optical"
#define STR_MEDIA_TYPE_UNKNOWN "media_type: Unknown"
#define STR_MEDIA_TYPE_NA "media_type: NA"

struct speed_and_media {
    uint32_t speed_ability;
    uint8_t media_type;
};

enum {
    MEDIA_TYPE_ELECTRICAL = 0,
    MEDIA_TYPE_OPTICAL,
    MEDIA_TYPE_UNKNOWN,
};

typedef struct {
    const char *str_key;
    uint8_t media_type;
    const char *str_info;
} media_match_item;

void get_media_type_by_shell_result(int chip_id, char *shell_result, uint8_t *media_type);
const char *get_str_info_by_media_type(uint8_t media_type);

#endif // HCCN_MEDIA_COMM_H