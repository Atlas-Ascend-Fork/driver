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
#include <linux/version.h>
#include "ka_dfx_pub.h"

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 17, 0)
#ifdef DRV_HOST
int ka_dfx_profile_event_register(ka_profile_type_t type, ka_notifier_block_t *nb)
{
    (void)type;
    (void)nb;
    return 0;
}

int ka_dfx_profile_event_unregister(ka_profile_type_t type, ka_notifier_block_t *nb)
{
    (void)type;
    (void)nb;
    return 0;
}

#else

#ifdef CONFIG_EULEROS_PROFILE_TASK_EXIT
#include <linux/profile.h>
#include "kernel_adapt_init.h"

int ka_dfx_profile_event_register(ka_profile_type_t type, ka_notifier_block_t *nb)
{
    if (type != KA_PROFILE_TASK_EXIT) {
        ka_warn("Profile event type not supported. (type=%d)\n", type);
        return -EOPNOTSUPP;
    }

    ka_info("Register profile event. (type=%d)\n", type);
    return priv_profile_event_register(PRIV_PROFILE_TASK_EXIT, nb);
}

int ka_dfx_profile_event_unregister(ka_profile_type_t type, ka_notifier_block_t *nb)
{
    if (type != KA_PROFILE_TASK_EXIT) {
        ka_warn("Profile event type not supported. (type=%d)\n", type);
        return -EOPNOTSUPP;
    }
    return priv_profile_event_unregister(PRIV_PROFILE_TASK_EXIT, nb);
}
#else
#include <linux/profile.h>
int ka_dfx_profile_event_register(ka_profile_type_t type, ka_notifier_block_t *nb)
{
    return profile_event_register((enum profile_type)type, nb);
}

int ka_dfx_profile_event_unregister(ka_profile_type_t type, ka_notifier_block_t *nb)
{
    return profile_event_unregister((enum profile_type)type, nb);
}

#endif /* CONFIG_EULEROS_PROFILE_TASK_EXIT */
#endif /* DRV_HOST */

EXPORT_SYMBOL_GPL(ka_dfx_profile_event_register);
EXPORT_SYMBOL_GPL(ka_dfx_profile_event_unregister);
#endif
