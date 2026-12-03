---
name: gitcode-pr-review
description: 当需要基于 GitCode PR 或 diff 链接，在现有本地仓库中完成代码检视、定位 diff 行位并回贴行内评论时使用。
---

# GitCode PR 检视

## 概览

这个技能用于在现有本地仓库中检视 GitCode PR。核心原则：

- 复用当前仓库，不重新克隆
- 只 fetch PR/base 引用，不切换或覆盖用户工作区
- 先确认真实 base，再做本地 diff 和上下文分析
- 行内评论提交后必须回查并确认挂载位置正确

## 输入

- `pr_url`：GitCode PR 链接或 diff 链接
- `review_focus`：可选，默认 `general`

## 执行约束

- 按流程全部执行完毕，不为常规确认中途询问用户是否继续、是否提交、结果是否满意
- 每个步骤最多重试 3 次；达到上限后，只能总结失败原因、自动恢复、在安全时跳过，或报告阻塞
- 只有在无法继续，或跳过会导致检视结论、评论内容或评论行位不可靠时，才报告阻塞
- 保持用户工作区原样；不要 `reset`、`clean`、`checkout -- <file>`，也不要强制切换当前分支
- 不要猜测目标分支，必须以前面查询到的 `base.ref` 为准
- 排除测试目录与测试文件（如 `test/`、`tests/`、`__tests__`、`*_test.*`、`*.spec.*` 等），不作为检视对象，也不对其提交行内评论
- 不要在日志、回复、评论或文档中泄露 token
- 在 comments API 回查成功且最终挂载位置核对无误前，不要声称评论已提交成功
- 执行结束后，不论结果是否正常，都要检查并清理本地的临时文件

## 主要流程

### 1. 标准化 PR 链接

从 `pr_url` 提取 `owner`、`repo`、`pr_number`。

支持：

- `https://gitcode.com/<owner>/<repo>/pull/<pr_number>`
- `https://gitcode.com/<owner>/<repo>/pull/<pr_number>/diffs`

标准化后的 API 地址：

`https://gitcode.com/api/v5/repos/<owner>/<repo>/pulls/<pr_number>`

### 2. 确认本地仓库环境

在目标仓库根目录执行：

```powershell
git remote -v
git branch --show-current
git status --short
```

### 3. 查看本地代理并读取配置

优先按以下顺序查找配置文件：

- 仓库级配置：`<repo>/skills/gitcode-pr-review/config.json`
- 技能默认配置：`<skill-dir>/config.json`

读取并校验：

- `gitcode_token`
- `https_proxy`（可选）

如果配置文件不存在、JSON 非法、`gitcode_token` 为空，或仍是占位值，则停止后续 API 步骤并明确提示用户先完成配置。

如果环境变量或配置文件中存在代理，后续所有 `curl.exe` 请求都附带对应代理配置；优先使用当前会话里已验证可用的代理设置。

### 4. 获取 PR 元信息

查询 PR 元信息，记录：

- `head.sha`
- `head.ref`
- `base.sha`
- `base.ref`
- `html_url`

优先使用如下指令：

```powershell
curl.exe -k -L "https://gitcode.com/api/v5/repos/<owner>/<repo>/pulls/<pr_number>?access_token=<TOKEN>"
```

### 5. 拉取 PR 与 base 引用

不要 checkout，只 fetch 到本地引用：

```powershell
git fetch https://gitcode.com/<owner>/<repo>.git refs/merge-requests/<pr_number>/head:refs/remotes/mr/<pr_number>
git fetch https://gitcode.com/<owner>/<repo>.git <base_ref>:refs/remotes/upstream/<base_ref>
```

### 6. 确认比较基线并查看 diff

必须以 `base.ref` 为准确认比较基线，再查看整体变更：

```powershell
git rev-parse mr/<pr_number>
git rev-parse upstream/<base_ref>
git rev-list --left-right --count upstream/<base_ref>...mr/<pr_number>
git diff --stat upstream/<base_ref>...mr/<pr_number>
git diff upstream/<base_ref>...mr/<pr_number>
```

### 7. 获取文件级 patch 信息

查询 `/files` 接口，重点关注：

- `filename`
- `status`
- `sha`
- `patch.diff`

优先使用如下指令：

```powershell
curl.exe -k -L "https://gitcode.com/api/v5/repos/<owner>/<repo>/pulls/<pr_number>/files?access_token=<TOKEN>"
```

这一步只用于把 finding 映射到具体变更段和"新文件绝对行号"，不要在这里直接假设最终评论 `position` 的语义。

### 8. 结合本地上下文阅读代码

优先使用本地 git 查看完整文件和调用链，而不是只看网页片段。

常用方式：

```powershell
git show mr/<pr_number>:<path>
$i=1; git show mr/<pr_number>:<path> | % { '{0,4}: {1}' -f $i, $_; $i++ }
git grep -n "<symbol>" mr/<pr_number>
```

仓库内置检视规则按以下方式加载，先加载再审查：

- `references/driver_coding_standards.md`：C 语言通用与安全编码规范，所有 C 改动均适用，作为基础检视基线
- `references/driver_project_constraints.md`：驱动项目约束，所有 C 改动均适用，作为基础检视基线
- `references/spinlock_audit_rules.md`：自旋锁审计规则。当 diff 涉及自旋锁/互斥锁/并发/中断上下文（`spin_lock*`/`mutex_*`、中断处理、tasklet/softirq、`*_msg_send` 等）时必须加载，按其三个维度逐项审计（锁内睡眠、上下文匹配、嵌套锁序），仅审 diff 涉及的锁对象、不做全仓锁序图

若用户在 `review_focus` 中指定了专项检视方向（如 `spinlock`），即使 diff 未直接命中上述关键字，也按指定方向加载对应规则。

### 9. 形成 findings

优先关注：

- 正确性问题
- 生命周期或资源管理回归
- 兼容性问题
- 调用方未同步更新
- 新行为缺少测试覆盖

谨慎评估，避免过度检视：

- 类型转换可能溢出 / 整数越界：仅在能确认实际值会超出范围时才提，不要仅从类型宽度推断
- 变量未初始化：仅在能确认该变量在使用时确实未被赋值时才提，不要忽略定义处到使用处之间的赋值路径
- 并发/竞态风险：仅在能确认同一资源确实会被多线程同时访问时才提，不要仅凭"无锁"就推断存在竞态
- 缺少日志/DFX：仅在关键错误路径完全没有错误码返回或日志时才提，不要对调试级别日志的增删提建议
- 返回码/错误码变更：除非能确认上层存在依赖该错误码的判断逻辑，否则不要建议修改错误码

以下情况 不应作为 finding 提交：

- 无具体问题或风险的描述、评论、总结等
- 已有方案：PR描述或已有评论中已说明相关问题，不再重复提出
- 同一根因的重复意见：多条 finding 指向同一根因时，合并为一条评论
- 非本PR范围：问题发生在本次PR未修改的文件或接口中（除非修改引入了对该接口的新调用，且该调用存在风险）
- 头文件间接包含

每条 finding 至少包含：

- 文件路径
- 具体位置
- 改动内容
- 风险原因
- 可能造成的实际异常

描述时要写明对象，不要使用"这里""那里""这段逻辑"等模糊的指代。优先直接写：

- 函数名

如果证据不足，必须写成疑问，不要直接断言为 bug。

### 10. 映射行位并提交评论

对每条 finding：

1. 在 `/files` 返回的 patch 中定位对应变更段
2. 记录目标代码在新文件中的绝对行号
3. 使用 `head.sha` 作为 `commit_id`
4. 以温和、准确的中文行内评论提交到 PR

评论正文前缀固定为：

```text
【AI-REVIEWER】【问题等级】具体描述
```

问题等级：

- `严重`：问题影响大，可能导致系统崩溃，功能失效的缺陷，重大方案或破坏架构的问题。比如内存泄漏，线程死锁等。
- `一般`：导致某一个特性功能异常，性能/代码优化等，但不会影响到其他特性的缺陷。
- `提示`：规范性问题，例如无注释，注释不规范，格式问题，模块数字等。以及编译类问题。

优先使用如下指令：

```powershell
curl.exe -k -X POST -L "https://gitcode.com/api/v5/repos/<owner>/<repo>/pulls/<pr_number>/comments?access_token=<TOKEN>" ^
  -H "Content-Type: application/json" ^
  -d "{\"body\":\"<COMMENT_BODY>\",\"commit_id\":\"<HEAD_SHA>\",\"path\":\"<FILE_PATH>\",\"position\":<POSITION>}"
```

如果 PowerShell 直接传 JSON 失败，优先使用 UTF-8 无 BOM 临时 `.json` 文件配合 `--data-binary @file`。

如果本次检视没有任何 finding：

1. 向 PR 提交一条普通评论，正文固定为 `【AI-REVIEWER】无检视意见`
2. 该评论不是 diff 行内评论，不需要 `path` 和 `position`

### 11. 回查评论结果

提交后再次查询 comments，并确认：

- 评论确实存在
- 评论正文正确
- `path` 正确
- 评论类型为预期的 diff comment
- 评论最终挂载位置与目标新文件绝对行号一致

如果本次检视没有任何 finding，还应额外确认：

- 评论类型为普通 PR 评论
- 评论正文完全匹配 `【AI-REVIEWER】无检视意见`

## 评论定位规则

- 不要把 patch 或 hunk 内的相对位置直接当成最终 `position`
- 优先把"目标代码在新文件中的绝对行号"作为中间结果保存
- 若当前仓库下 GitCode comments API 实际按"新文件绝对行号"解释 `position`，则提交该绝对行号
- 如果文档描述、API 返回字段与网页最终挂载位置不一致，以网页最终效果为准
- 如果这是首次在当前仓库验证该语义，首次提交后必须立即做可视校验；若位置错误，删除错误评论后按正确语义重提

## 异常处理

如果 GitCode 页面或 API 获取不完整：

- 只要 MR ref 已成功 fetch，本地 diff 仍可继续分析
- 明确说明哪些内容已验证、哪些没有验证
- 在没有可靠 diff 行位映射时，不要贸然提交强结论的行内评论

如果 PR 很大：

- 优先深审高风险文件
- 明确标注哪些区域做了深审，哪些仅快速浏览
