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
 * Description: DCMI module symbol attribute control macro
 * Author: Huawei
 * Create: 2026-06-02
 */
#ifndef _DCMI_SYMBOL_CONTROL_H_
#define _DCMI_SYMBOL_CONTROL_H_

#ifdef BUILD_DT
#define DCMIDLL_PUBLIC
#define DCMIDLL_HIDDEN
#else
#if defined(_WIN32) || defined(__CYGWIN__)
#ifdef BUILDING_DCMI_DLL
#define DCMIDLL_PUBLIC __declspec(dllexport)
#else
#define DCMIDLL_PUBLIC __declspec(dllimport)
#endif
#define DCMIDLL_HIDDEN
#else
#define DCMIDLL_PUBLIC __attribute__((visibility("default")))
#define DCMIDLL_HIDDEN __attribute__((visibility("hidden")))
#endif
#endif

#if defined(__GNUC__) || defined(__clang__)
#define __maybe_unused __attribute__((unused))
#else
#define __maybe_unused
#endif

// See: https://github.com/lattera/glibc/blob/master/include/libc-symbols.h

/* Define ALIASNAME as a strong alias for NAME. */
#define strong_alias(name, aliasname) _strong_alias(name, aliasname)
#define _strong_alias(name, aliasname) __typeof(name) aliasname __attribute__((alias(#name)))

/* Define ALIASNAME as a weak alias for NAME.
   If weak aliases are not available, this defines a strong alias. */
#define weak_alias(name, aliasname) _weak_alias(name, aliasname)
#define _weak_alias(name, aliasname) __typeof(name) aliasname __attribute__((weak, alias(#name)))

#define weak_wrap(name) _weak_alias(__real_##name, name)

#endif /* _DCMI_SYMBOL_CONTROL_H_ */
