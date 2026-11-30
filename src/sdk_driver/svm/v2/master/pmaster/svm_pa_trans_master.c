/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2025. All rights reserved.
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
#include "devmm_common.h"
#include "devmm_proc_mem_copy.h"
#include "svm_proc_mng.h"
#include "svm_pa_trans.h"

static int _svm_pa_seg_v2p(u32 dst_udevid, struct svm_pa_seg pa_seg[], u32 seg_num)
{
    u64 pa_array[DEVDRV_AGENT_SMMU_SUPPORT_MAX_NUM];
    u32 stamp = (u32)ka_jiffies;
    u32 i, j;
    int ret;

    for (i = 0; i < seg_num;) {
        u32 real_num = ka_base_min_t(u32, seg_num - i, DEVDRV_AGENT_SMMU_SUPPORT_MAX_NUM);

        for (j = 0; j < real_num; ++j) {
            pa_array[j] = pa_seg[i + j].pa;
        }

        ret = devmm_vm_pa_to_pm_pa(dst_udevid, pa_array, real_num, pa_array, real_num);
        if (ret != 0) {
            return ret;
        }

        for (j = 0; j < real_num; ++j) {
            pa_seg[i + j].pa = pa_array[j];
        }
        i += real_num;
        devmm_try_cond_resched(&stamp);
    }

    return 0;
}

int svm_pa_seg_v2p(u32 dst_udevid, struct svm_pa_seg pa_seg[], u32 seg_num)
{
    u32 host_flag;
    int ret;

    ret = devmm_get_host_phy_mach_flag(dst_udevid, &host_flag);
    if (ret != 0) {
#ifndef EMU_ST
        devmm_drv_err("Get host phy mach flag failed. (devid=%u; ret=%d)\n", dst_udevid, ret);
        return ret;
#endif
    }

    if (!devmm_is_hccs_vm_scene(dst_udevid, host_flag)) {
        return 0; /* no need trans */
    }

    return _svm_pa_seg_v2p(dst_udevid, pa_seg, seg_num);
}
