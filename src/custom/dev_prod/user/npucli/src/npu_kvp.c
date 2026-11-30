/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <string.h>
#include "dcmi_log.h"
#include "npu_smi.h"
#include "securec.h"

#include "npu_kvp.h"

int kvp_parse_values(const char *buf, char sep, kvp_field_t *fields, unsigned int count)
{
    const char *p, *val, *end;
    kvp_field_t *field;
    int len, ret;

    if (buf == NULL || fields == NULL || sep == 0) {
        gplog(LOG_ERR, "Invalid parameters");
        return NPU_ERR_CODE_INVALID_PARAMETER;
    }
    for (unsigned int i = 0; i < count; ++i) {
        if (fields[i].name == NULL) {
            gplog(LOG_ERR, "Invalid parameters, fields[%d].name is NULL", i);
            return NPU_ERR_CODE_INVALID_PARAMETER;
        }
    }

    for (unsigned int i = 0; i < count; ++i) {
        field = &fields[i];
        p = strstr(buf, field->name);
        if (p != NULL) {
            p = strchr(p, sep);
        }
        if (p == NULL) {
            gplog(LOG_ERR, "Cannot find field. (name='%s')", field->name);
            return NPU_ERR_CODE_INNER_ERR;
        }
        for (; *++p == ' ';) {
        } /* Skip whitespace */
        val = p;
        end = strchr(p, '\n');
        if (end == NULL) {
            end = strchr(p, '\0');
        }
        len = end - val;
        ret = memcpy_s(field->value, sizeof(field->value) - 1, val, len);
        if (ret != 0) {
            gplog(LOG_ERR, "memcpy_s failed. (ret=%d, destMax=%u, count=%u)", ret, sizeof(field->value) - 1, len);
            return NPU_ERR_CODE_SECURE_FUN_FAIL;
        }
        field->value[len] = '\0';
        if (field->parse && !field->parse(field)) {
            gplog(LOG_ERR, "Failed to parse field. (name='%s', value='%s')", field->name, field->value);
            return NPU_ERR_CODE_INNER_ERR;
        }
    }

    return NPU_OK;
}
