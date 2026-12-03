# 驱动项目约束检视规则

> 本文件汇总本仓的项目级约束，作为 PR 检视的专项规则。

---

## 一、日志规范

日志规范由两部分组成：上游通用规则（使用时从 URL 获取）+ 本仓专有规则（本文件定义）。

### 1.1 上游通用日志规则

> **上游来源**: [cann-tools/openskills · cann-log-evaluation/references/log-rules.md](https://gitcode.com/cann-tools/openskills/blob/main/cann-log-evaluation/references/log-rules.md)
>
> 检视时从上述 URL 获取最新规则表（含规则大类、固定严重级、说明、依据条款、补充判定尺度），按上游规则逐项检查。上游规则包含但不限于：禁止中文、拼写错误、语法错误、级别错配、敏感信息、未知缩写、禁止自定义打印、缺少度量单位、错误描述不完整、冗余日志、魔鬼数字、内部敏感词、日志长度或换行违规、非业务错误滥用 ERROR、失败日志缺少错误描述、越限/配置/参数比较错误信息不完整、ERROR 关键定位信息缺失、异常路径缺少日志、循环体内打印高频日志、重试循环重复打印底层错误、DEBUG/INFO 低价值日志、日志格式化参数不匹配等。

### 1.2 本仓专有日志规则

以下规则为本仓专有，不随上游变更。

#### 打印格式（AGENTS.md §3.2）

所有模块日志必须遵循以下格式：

```
<prefix>_info("message. (key1=%d; key2=%d)\n", key1, key2);
```

> `<prefix>` 为当前模块的日志宏前缀，由模块实际提供的函数决定。例如 uda 模块为 `uda`（`uda_err`/`uda_warn`/`uda_info`/`uda_debug`），urd 模块为 `urd`（`urd_err`/`urd_warn`/`urd_info`/`urd_debug`）。检视时先确定前缀再检查。

**格式拆解**：

| 区域 | 内容 | 规则 |
|------|------|------|
| 日志宏 | `<prefix>_info` / `<prefix>_err` / `<prefix>_warn` / `<prefix>_debug` | 必须使用当前模块自己的日志宏，禁止 `printf`/`printk`/其他模块宏 |
| 信息区 | `message.` | 陈述一个完整信息，英文，句号结尾 |
| 分隔符 | ` (` | 信息区与参数区之间用 1 个空格 + 1 个左括号分隔 |
| 参数区 | `key1=%d; key2=%d` | 参数用 `; `（分号+空格）分隔，格式为 `参数名=%格式符` |
| 结尾 | `)\n` | 右括号闭合 + 换行符 |

**示例**（以 uda 模块为例，其他模块替换前缀即可）：

```c
/* ✅ 正确：信息区完整陈述 + 参数区分号分隔 */
uda_err("Get device failed. (devid=%u; ret=%d)\n", devid, ret);
uda_warn("Dev num overflow. (ns_id=%u; dev_num=%u)\n", ns_id, dev_num);
uda_info("Device init success. (udevid=%u)\n", udevid);
uda_debug("Check access. (udevid=%u; ns_id=%u)\n", udevid, ns_id);

/* ✅ 正确：无参数区（信息区 + \n） */
uda_err("Alloc failed.\n");
uda_info("Module init done.\n");

/* ❌ 错误：信息区与参数区之间无空格 */
uda_err("Get device failed.(devid=%u; ret=%d)\n", devid, ret);

/* ❌ 错误：信息区无句号 */
uda_err("Get device failed (devid=%u; ret=%d)\n", devid, ret);

/* ❌ 错误：参数区无括号 */
uda_err("Get device failed. devid=%u; ret=%d\n", devid, ret);
```

#### 各级别日志宏使用要求（AGENTS.md §3.1）

| 日志宏 | 级别 | 使用场景 | 最低要求 |
|--------|------|---------|---------|
| `<prefix>_err` | ERROR | 错误分支、失败路径、异常状态 | 必须包含函数返回值 + 触发错误的参数 |
| `<prefix>_warn` | WARN | 不支持场景、降级、潜在风险 | 必须包含关键上下文参数 |
| `<prefix>_info` | INFO | 正常流程关键节点、初始化/注销 | 必须包含触发场景的设备 ID / 关键标识 |
| `<prefix>_debug` | DEBUG | 调试信息、详细流程 | 必须包含辅助定位的上下文参数 |

**级别选择规则**：

- **错误分支**：必须用 `<prefix>_err`，禁止用 `<prefix>_info` 打错误信息
- **不支持场景**：必须用 `<prefix>_warn`，禁止用 `<prefix>_err`（避免误报），可选 `<prefix>_info` 说明原因
- **正常流程**：用 `<prefix>_info`，禁止出现 fail/err/error 等字眼
- **调试用途**：用 `<prefix>_debug`，禁止在 release 代码中大量使用

```c
/* ✅ 正确：不支持场景用 warn */
uda_warn("Sync copy not support. (devid=%u)\n", devid);

/* ❌ 错误：不支持场景用 err */
uda_err("Operation not support.\n");
```

#### 日志内容约束（AGENTS.md §3.2）

- ❌ 禁止在非 `*_err()` 级别日志中出现 `fail`、`err`、`error` 等字眼（仅 `*_err()` 可使用）

#### 内部敏感词

| 词语 |
|------|
| Inner Error |

## 二、内存

- 静态/动态内存的增加需要评估大小合理性
