/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2026. All rights reserved.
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

#ifndef SMM_SOURCE_OWNER_H
#define SMM_SOURCE_OWNER_H

#include <linux/errno.h>

#include "pbl_uda.h"
#include "dpa/dpa_apm_kernel.h"

#include "svm_addr_desc.h"
#include "svm_kern_log.h"

static inline int svm_smm_source_owner_check(int master_tgid, const struct svm_global_va *src_info)
{
    int cp1_tgid;
    int ret;

    if (src_info->udevid == uda_get_host_id()) {
        if (src_info->tgid == master_tgid) {
            return 0;
        }
    } else {
        ret = hal_kernel_apm_query_slave_tgid_by_master(master_tgid, src_info->udevid, PROCESS_CP1, &cp1_tgid);
        if ((ret == 0) && (cp1_tgid == src_info->tgid)) {
            return 0;
        }
    }

    svm_warn("Source tgid not owned by master process. (src_udevid=%u; src_tgid=%d; master_tgid=%d)\n",
             src_info->udevid, src_info->tgid, master_tgid);
    return -EACCES;
}

#endif
