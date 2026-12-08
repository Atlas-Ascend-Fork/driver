/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or
 * modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 *
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS
 * SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT
 * NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of
 * the software repository for the full text of the License.
 */
#ifndef __DCMI_INNER_CFG_UNIFIED_H__
#define __DCMI_INNER_CFG_UNIFIED_H__

/**
 * 统一持久化框架
 * 统一文件每行格式: cfg_name | slot_id | cmd
 *    - 定界符 '|' 不出现在任何 cmdline 中，可安全 split
 *    - slot_id: 槽位号；对槽位生效的命令取命令内 -i 值，
 *      无 -i 的全局(芯片无关)设置记 -1
 *    - cmd: 完整可执行的 npu-smi 命令
 * 首行: ENABLE_CONFIG_INFO:vnpu|custom_op|... 为恢复启停开关列表（恢复顺序由注册表决定）
 * 恢复: 启动时按行顺序执行 cmd 列，仅执行 cfg_name 处于 enable 列表中的行。
 */

#define DCMI_PERSIST_CFG_PATH "/etc/user_persist_cfg"
#define DCMI_PERSIST_CFG_BAK "/etc/user_persist_cfg.bak"
#define DCMI_PERSIST_LOCK_DIR "/run/user_persist_lock"
#define DCMI_PERSIST_LOCK_FILE "/run/user_persist_lock/lock"
#define DCMI_PERSIST_CFG_MAX_SIZE (0x400000)     /* 文件最大 4M */
#define DCMI_PERSIST_CFG_ONE_LINE_MAX_TAIL (128) /* 单行最大增量尾部 */

/* 统一文件首行头部前缀 */
#define DCMI_PERSIST_ENABLE_HEADER "ENABLE_CONFIG_INFO:"

/* 字段长度 */
#define DCMI_CFG_NAME_MAX_LEN 32
#define DCMI_PERSIST_CMD_MAX_LEN 1024
#define DCMI_PERSIST_CFG_NAME_MAX 32

/* 芯片无关占位 slot_id */
#define DCMI_PERSIST_SLOT_FF (-1)

/* 统一行解析字段数（cfg_name|slot_id|cmd 三列） */
#define DCMI_PERSIST_NUM_FIELDS 3

/* 统一配置行 */
typedef struct {
    char cfg_name[DCMI_CFG_NAME_MAX_LEN]; /* e.g. "vnpu", "op_timeout" */
    int slot_id;                          /* 槽位号；DCMI_PERSIST_SLOT_FF 表示对芯片无关 */
    char cmd[DCMI_PERSIST_CMD_MAX_LEN];   /* 命令原文（不含换行） */
} UnifiedCfgLine;

/* 文件上下文 — 贯穿 lock->read->modify->write 流程 */
typedef struct {
    int lock_fd;
    FILE *fp;
    char *buf;           /* 处理后的缓冲区 */
    size_t buf_len;      /* 缓冲区有效长度 */
    size_t buf_capacity; /* 缓冲区总容量 */
} PersistCtx;

/* 哈希/查找失败返回值 */
#define DCMI_PERSIST_LINE_NOT_FOUND (-1)

/* match 键最大字段数(排序/唯一性维度) */
#define DCMI_PERSIST_MATCH_FIELD_MAX 8

/* match 键字段名缓冲：字段名如 "i"/"d"/"prof"，最长 7 字符 + '\0' */
#define DCMI_PERSIST_MATCH_FIELD_NAME_MAX 8

/* match 键中的一个字段(字段名 + 解析值) */
typedef struct {
    char field[DCMI_PERSIST_MATCH_FIELD_NAME_MAX]; /* 字段名，如 "i" / "t" / "d" */
    int value;                                     /* 该字段的解析值(命令内以十进制表示) */
} PersistMatchField;

/* match 解析产出的有序(字段->值)键集合。
   slot_id：命令带 -i 时为 -i 值，无 -i(全局)时为 -1；
   key[] 为各类型自行声明的附加参与排序/唯一性/恢复顺序的字段，
   按声明(填写)顺序逐字段比较。 */
typedef struct {
    int slot_id; /* 槽位；无 -i 的全局命令为 -1 */
    int key_len; /* 参与排序/唯一性的附加字段个数 */
    PersistMatchField key[DCMI_PERSIST_MATCH_FIELD_MAX];
} PersistMatchKey;

/*
 * 向统一配置文件插入一条配置记录。
 * slot_id：物理 slot id。存储时把 cmd 中 -i 统一改写为 slot_id(物理 id)，
 *          写文件与 match 均用改写后的 cmd。
 * 参数校验：cmd 无 -i => slot_id 必须为 -1(全局)；slot_id != -1 => cmd 必须有 -i；否则 INVALID_PARAMETER。
 * 排序：按 match 键字典序定位插入位置(先 slot，再按 match 字段顺序逐字段)。
 * 重复检测：cfg_name 相同且 match 键完全相同 -> 不插入(成功返回)
 * 覆盖规则：match 键相同但 cmd 不同 -> 以新 cmd 替换旧行
 * 多记录：match 键不同 -> 多条独立记录并存。
 */
int dcmi_persist_cfg_insert(int slot_id, const char *cfg_name, const char *cmd);

/*
 * 从统一配置文件删除一条/多条记录。
 * 匹配：用该类型 match 把 cmd 解析为键，删除 cfg_name 相同且键相同的行；
 *       cmd 传 NULL 则按 cfg_name+slot_id 删除该 slot 全部行。
 */
int dcmi_persist_cfg_delete(int slot_id, const char *cfg_name, const char *cmd);

/* 将 cfg_name 加入 ENABLE_CONFIG_INFO 头部（恢复时启用该类型） */
int dcmi_persist_cfg_enable(const char *cfg_name);

/* 从 ENABLE_CONFIG_INFO 头部移除 cfg_name(保留数据行，但恢复时跳过) */
int dcmi_persist_cfg_disable(const char *cfg_name);

/* ============ 内部辅助(供同目录/上层复用) ============ */

/* 解析一行统一配置文本到 UnifiedCfgLine，返回 DCMI_OK 或错误码 */
int dcmi_persist_parse_cfg_line(const char *line, UnifiedCfgLine *out);

#endif /* __DCMI_INNER_CFG_UNIFIED_H__ */
