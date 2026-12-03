# 自旋锁审计检视规则

## 一、自旋锁内睡眠扫描规则

### 1. 先识别锁入口

- 显式锁：`spin_lock`/`spin_lock_bh`/`spin_lock_irqsave`/`ka_task_spin_lock*`
- 封装锁（如 `shr_id_node_spin_lock`）：追到内部是否真自旋锁
- 记录：锁对象、加/解锁行、所有提前 `return/goto`

### 2. 锁内调用链展开

- 对锁内调用函数至少展开 `2~3` 跳
- 重点展开函数名含 `send/sync/wait/recv/alloc/create/query/destroy/register`
- 终到同步消息/等待/用户拷贝/阻塞分配，按高风险处理

### 3. 睡眠 sink 必查清单

- 等待类：`wait_event*`/`schedule*`/`msleep`/`down*`/`sema`
- 用户拷贝：`copy_from_user`/`copy_to_user`/`ka_base_copy_*_user`
- 阻塞锁：`mutex_lock`/`rwsem down_*`
- 阻塞分配：`kmalloc`/`kzalloc`/`kvzalloc`/`vmalloc`（GFP_KERNEL）
- 同步消息：`devdrv_*_msg_send`/`agentdrv_common_msg_send`/`halEschedSubmitEventSync`
- IO/RPC/mbox/sync send：凡可能等对端响应均按可睡眠

### 4. 同步消息专项

- 锁内 `*_msg_send` 必须确认 SYNC/ASYNC
- `DEVDRV_S2S_SYNC_MODE`/同步 mbox/同步 RPC 默认可睡眠
- 接口语义可能等待即禁止锁内调用，不论当前是否 sleep

### 5. 锁内分配专项

- 锁内仅允许 `GFP_ATOMIC`；`GFP_KERNEL`/`__GFP_ACCOUNT` 禁止
- 封装分配（`trs_kvzalloc`/`dbl_kzalloc`）追到实际 gfp

### 6. 异常分支与嵌套

- 每个锁内 `return` 前必须有 `spin_unlock`
- 多锁嵌套按逆序释放；`#ifdef/#ifndef` 分支单独检查
- 漏释放自旋锁直接 FAIL
- 内层自旋锁范围极短，禁发消息/分配/等待/复杂回调

### 7. 分级与修复

- CONFIRMED：锁内到可睡眠接口或异常分支漏解锁
- WARN：疑似可睡眠未完全确认；SAFE：仅纯内存/原子操作且解锁完整
- 修复：锁内只做检查/预留/状态更新；锁外执行消息/分配/等待/用户拷贝，失败重新加锁回滚

---

## 二、自旋锁上下文扫描规则

### 1. 识别共享数据访问上下文

- 进程：`ioctl/open/release/read/write`、内核线程、workqueue
- 软中断/tasklet：tasklet callback、softirq、BH 回调、`in_softirq`
- 硬中断：irq handler、doorbell/interrupt handler
- 跨上下文访问同锁，锁类型按最高中断级别选

### 2. 进程/线程 vs 软中断/tasklet

- 进程侧禁止只用 `spin_lock`，必须 `spin_lock_bh`
- 否则持锁时本 CPU 软中断可二次拿同锁致死锁

### 3. 进程/软中断 vs 硬中断

- 进程侧禁 `spin_lock`/`spin_lock_bh`，软中断侧禁 `spin_lock_bh`
- 均必须 `spin_lock_irq` 或 `spin_lock_irqsave`
- 否则硬中断抢占后拿同锁致死锁

### 4. 硬中断侧

- 通常用 `spin_lock` 或 `spin_lock_irqsave`（视嵌套/重入/跨上下文）
- 同锁被进程或软中断使用时，非硬中断侧须屏蔽对应中断级
- 多处用同锁优先统一 `irqsave/irqrestore`

### 5. 同锁用法一致性

- 禁混用不匹配级别（如一处 `spin_lock`，一处 `spin_lock_bh`，又有硬中断）
- 仅进程上下文访问：`spin_lock` 可接受
- 有软中断访问：进程侧至少 `spin_lock_bh`
- 有硬中断访问：非硬中断侧至少 `spin_lock_irqsave`

### 6. 扫描步骤

- 按锁对象聚合所有加锁点
- 标每点上下文（process/kthread/workqueue/softirq/tasklet/irq）与锁 API
- 判断数据是否跨上下文共享
- 按最高上下文反推每点屏蔽是否充分

### 7. 分级

- FAIL：同锁被硬中断共享但进程/软中断侧未用 `irq/irqsave`
- FAIL：同锁被软中断共享但进程侧只用 `spin_lock`
- WARN：混用不同级别 API 未确认跨上下文抢占
- PASS：锁 API 与最高并发上下文匹配且用法一致

---

## 三、自旋锁嵌套补充规则

### 1. ABBA/BAAB 锁序必查

- 同组锁对象只允许一种固定顺序（如始终 `A -> B`）
- 发现 `A->B` 与 `B->A` 反向锁序直接 FAIL
- 含封装锁、跨函数间接嵌套；不依赖概率即死锁风险

### 2. 线程 vs 软中断：`spin_lock(A) -> spin_lock_bh(B)` 高危

- 线程先 `spin_lock(A)` 再 `spin_lock_bh(B)`
- `spin_unlock_bh(B)` 后内核可能立即处理积压软中断
- 软中断若拿 `A` 而线程仍持 `A`，直接死锁；软中断会拿 `A` 时 FAIL

### 3. 线程/软中断 vs 硬中断：`spin_lock/bh(A) -> spin_lock_irq(B)` 高危

- 外层 `A` 用 `spin_lock`/`spin_lock_bh` 未屏蔽硬中断
- 内层 `spin_lock_irq/irqsave(B)` 释放后可能重开硬中断
- 硬中断拿 `A` 而当前仍持 `A`，直接死锁；外层未屏蔽硬中断时 FAIL

### 4. 嵌套屏蔽级别：外层不弱于内层

- 合理：外层 `irqsave`，内层 `bh` 或普通 `spin_lock`
- 高危：外层普通 `spin_lock`，内层 `bh/irq`
- 高危：外层 `spin_lock_bh`，内层 `irq/irqsave`
- 原则：释放内层不能恢复出能抢占外层的上下文

### 5. 解锁点纳入审计

- `spin_unlock_bh` 是软中断重入点
- `spin_unlock_irq/irqrestore` 是硬中断重入点
- 仍持外层锁时检查被恢复上下文是否会拿外层锁

### 6. 扫描步骤

- 收集锁嵌套路径形成锁序图 `A -> B`
- 标每锁 API 屏蔽级别（普通/BH/IRQ/IRQSAVE）与是否被 softirq/tasklet/irq 访问
- 查反向锁序、查外层弱内层强
- 对每个 `unlock_bh/unlock_irq` 确认恢复上下文不拿仍持外层锁

### 7. 分级

- FAIL：`A->B` 与 `B->A` 反向锁序
- FAIL：`spin_lock(A)->spin_lock_bh(B)` 且软中断拿 `A`
- FAIL：`spin_lock/bh(A)->spin_lock_irq(B)` 且硬中断拿 `A`
- WARN：外层弱于内层但未确认恢复上下文拿外层锁
- PASS：锁序单向一致且外层不弱于内层

---

## 快速检查清单

### 锁内睡眠

- [ ] 锁入口已识别（显式 + 封装）
- [ ] 锁内调用链展开至少 2~3 跳
- [ ] 睡眠 sink 清单已核对
- [ ] 同步消息已确认 SYNC/ASYNC
- [ ] 锁内分配仅 `GFP_ATOMIC`
- [ ] 异常分支解锁完整、多锁逆序释放
- [ ] 条件分支已单独检查

### 上下文匹配

- [ ] 共享数据访问上下文已识别
- [ ] 进程 vs 软中断：进程侧 `spin_lock_bh`
- [ ] 进程 vs 硬中断：进程侧 `spin_lock_irq/irqsave`
- [ ] 软中断 vs 硬中断：软中断侧 `spin_lock_irq/irqsave`
- [ ] 同锁用法按最高上下文统一

### 嵌套锁序

- [ ] 锁嵌套路径已收集成锁序图
- [ ] 无反向锁序（ABBA/BAAB）
- [ ] 外层屏蔽级别不弱于内层
- [ ] `unlock_bh/unlock_irq` 时确认不拿外层锁
- [ ] 封装锁、间接嵌套已纳入
