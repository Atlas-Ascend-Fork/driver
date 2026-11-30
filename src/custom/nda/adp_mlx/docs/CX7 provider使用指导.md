# CX7 provider使用指导

## 目录

- [1. 简介](#1-简介)
- [2. 应用场景](#2-应用场景)
- [3. 安装](#3-安装)
  - [3.1 CX7 Provider 编译](#31-cx7-provider-编译)
- [4. 使用](#4-使用)

## 1. 简介

CX7 Provider 是 ConnectX-7 网卡的 NDA（NPU Direct Async）用户态适配组件，通过 ibv_extend 扩展框架向上层应用提供设备查询、QP/CQ/SRQ 创建销毁及 QP UDP 源端口修改能力。

| 组件 | 作用 |
|---|---|
| `libibv_extend.so` | 扩展接口框架，负责 Provider 加载、设备匹配、扩展上下文管理和接口分派 |
| `libadp_mlx.so` | 统一的 mlx5 V2 Provider，保留 NDA 资源接口，并提供 UDP 源端口修改接口 |

应用通过 `ibv_extend_ops` 提供内存分配、释放、拷贝和门铃映射回调。回调返回 NPU 内存时，队列和 DBR（门铃记录）可位于 NPU；资源管理对象保留在 Host。接口定义见 [ibv_extend.h](../../ibv_extend/ibv_extend.h)，Provider 入口见 [adp_mlx.c](../adp_mlx.c)。

## 2. 应用场景

NPU Direct Async 适用于由昇腾 NPU 通信算子直接操作 CX7 队列和门铃的通信场景。CPU 上的应用负责创建资源、注册业务内存、建立连接，并将队列布局与门铃信息传递给 NPU 算子。NPU 算子生成 WQE、更新 DBR、通知网卡并读取 CQE，减少逐条通信请求由 Host CPU 投递和处理的开销。

```mermaid
flowchart LR
    subgraph CPU[主机 CPU]
        APP[上层应用]
        EXT[libibv_extend.so]
        ADP[libadp_mlx.so]
        RDMA[RDMA 用户态库与内核驱动]
        APP --> EXT --> ADP --> RDMA
    end
    subgraph NPU[昇腾 NPU]
        OP[通信算子]
        QUEUE[SQ / RQ或SRQ / CQ / DBR]
        OP -->|生成 WQE、更新 DBR、读取 CQE| QUEUE
    end
    NIC[CX7 网卡]
    ADP -->|调用应用回调：分配与初始化| QUEUE
    APP -->|传递资源信息、启动算子| OP
    RDMA -->|创建网卡资源| NIC
    OP -->|通过映射的 UAR 写门铃| NIC
    NIC <-->|DMA| QUEUE
```

该场景需要应用提供 NPU 内存回调、适配 CX7 格式的通信算子，以及平台对 NPU 内存 DMA 和门铃映射的支持。Provider 负责资源管理和信息导出；接口资源测试通过不等于 NPU 数据面通信已经验证。

## 3. 安装

编译环境需安装配套的 `2410mlnx54` 系列 `rdma-core-devel` 和 `libibverbs`，提供 verbs/mlx5 头文件及 RDMA 用户态库。请使用与运行环境配套的 NVIDIA RDMA 软件包。

### 3.1 CX7 Provider 编译

以下以仓库 `/home/test/driver_8587` 为例，请按实际目录调整路径。

**1. 编译 CX7 Provider 和扩展接口框架。**

```bash
cd /home/test/driver_8587/src/custom/nda/adp_mlx

bash build.sh
```

确认构建成功并输出 `Staged NDA in .../output`。查看编译产物：

```bash
ls -l output/include/ibv_extend.h output/lib/libibv_extend.so* output/lib/libadp_mlx.so*
```

**2. 安装共享库和头文件。**

在 `adp_mlx` 目录执行：

```bash
install -d /usr/local/lib64 /usr/local/include
cp -a output/lib/libadp_mlx.so* /usr/local/lib64/
cp -a output/lib/libibv_extend.so* /usr/local/lib64/
install -m 644 output/include/ibv_extend.h /usr/local/include/
ldconfig
```

使用 `output/lib` 或上述安装目录，按第 4 节配置 Provider 加载方式。

## 4. 使用

### 4.1 配置 Provider 加载

扩展框架支持环境变量和配置文件两种方式，选择一种即可。

**方式一：环境变量。** 指定 Provider 的绝对路径，按实际安装目录调整：

```bash
export IBV_EXTEND_DRIVERS=/usr/local/lib64/libadp_mlx.so
```

多个 Provider 可使用 `:` 或 `;` 分隔。

**方式二：配置文件。** 库已安装且可被动态加载时，以 root 创建配置：

```bash
install -d /etc/libibverbs_extend.d
printf 'driver adp_mlx\n' > /etc/libibverbs_extend.d/adp_mlx.conf
unset IBV_EXTEND_DRIVERS
```

配置中的 `adp_mlx` 对应 `libadp_mlx.so`。
