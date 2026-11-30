# ibv_extend - NDA(NPUDirect Async) function extension library based on ibverbs

## 概述

`ibv_extend` 是一个基于 libibverbs 的扩展库，用于支持 RDMA NDA (NPU Direct Async) 场景下的队列资源管理。该库扩展了标准 RDMA verbs 接口，允许在 NPU 侧管理 rdma 设备相关资源，支撑 NPU 内存与网卡之间的直接数据传输。

### 主要特性

- **NPU 内存队列管理**: 支持 NPU 侧 QP、CQ、SRQ 的创建和管理
- **多种 DMA 模式**: 支持 PCIe 总线 DMA 和独立 UB 总线 DMA 两种模式
- **灵活的 Doorbell 映射**: 支持 Host VA 映射和 UB 资源描述映射
- **可扩展驱动架构**: 支持动态加载厂商驱动，实现设备特定功能

## 目录结构

```
src/driver/nda/ibv_extend/
├── ibv_extend.h          # 公共头文件，定义扩展接口和数据结构
├── ibv_extend.c          # 核心实现文件
├── config.h.in           # 配置文件模板
├── CMakeLists.txt        # CMake 构建配置
├── build.sh              # 编译脚本
└── README.md             # 本文档
llt/
├── st/nda/               # 单元测试目录
│   ├── CMakeLists.txt    # 单元测试构建配置
│   ├── ut_main.c         # 单元测试主程序
│   ├── ut_test_basic.c   # 基础测试用例实现
│   ├── ut_test_advanced.c # 高级测试用例实现（边界情况、错误处理、驱动加载等）
│   ├── ut_test_coverage.c # 覆盖率补充测试用例实现
│   ├── ut_test_common.c  # 通用测试辅助函数实现
│   ├── ut_mock_driver.c  # Mock驱动实现
│   └── ut_common.h       # 单元测试公共定义
└── ut/nda/               # 系统测试程序目录
    ├── CMakeLists.txt    # 测试程序构建配置
    ├── main_test.c       # 主测试程序
    └── driver_test.c     # 驱动测试程序（模拟厂商驱动）
```

## 编译说明

### 编译依赖

- CMake >= 3.13
- GCC 或 Clang 编译器

### 使用 build.sh 脚本编译

#### 基本用法

```bash
# 默认编译（Release 模式，自动下载 rdma-core）
./build.sh

# Debug 模式编译
./build.sh -t=debug

# 查看帮助信息
./build.sh -h
```

#### 编译参数说明

| 参数 | 长参数 | 说明 |
|------|--------|------|
| `-b=PATH` | `--libibverbs-build-dir=PATH` | 指定预编译的 libibverbs 构建目录 |
| `-s=PATH` | `--libibverbs-source-dir=PATH` | 指定 rdma-core 源码目录 |
| `-t=TYPE` | `--type=TYPE` | 编译类型：`release` 或 `debug`（默认：release） |
| `-h` | `--help` | 显示帮助信息 |

**注意**: `-b` 和 `-s` 参数互斥，不能同时使用。

#### 编译示例

```bash
# 使用预编译的 libibverbs
./build.sh -b=/path/to/rdma-core/build

# 使用自定义 rdma-core 源码
./build.sh -s=/path/to/rdma-core

# Debug 模式 + 自定义源码
./build.sh -t=debug -s=/path/to/rdma-core
```

### 编译输出

编译完成后，输出文件位于以下目录：

#### output/ 目录（正式发布文件）

```
output/
├── lib/
│   └── libibv_extend.so      # 共享库
└── include/
    └── ibv_extend.h          # 头文件
```

#### build/ 目录（构建产物）

```
build/
├── libibv_extend.so         # 共享库（构建目录）
├── ut/
│   └── ibv_extend_ut        # 单元测试可执行文件
└── st/
    ├── main_test            # 系统测试主程序
    └── libdriver_test.so    # 测试驱动共享库
```

### CMake 编译选项

| 选项 | 默认值 | 说明 |
|------|--------|------|
| `BUILD_TESTS` | ON | 是否编译测试程序 |
| `LIBIBVERBS_BUILD_DIR` | - | 预编译 libibverbs 目录 |
| `LIBIBVERBS_SOURCE_DIR` | `3rd/rdma-core` | rdma-core 源码目录 |
| `CMAKE_BUILD_TYPE` | Release | 编译类型 |

## 运行配置

### 环境变量

| 环境变量 | 说明 |
|----------|------|
| `IBV_EXTEND_DRIVERS` | 指定要加载的扩展驱动，多个驱动用 `:` 或 `;` 分隔 |

示例：
```bash
export IBV_EXTEND_DRIVERS="/path1/driver1.so:/path2/driver2.so"
```

### 配置文件

扩展驱动配置文件位于 `/etc/libibverbs_extend.d/` 目录，配置文件格式：

```
driver <driver_name>
```

示例配置文件 `/etc/libibverbs_extend.d/my_driver.conf`：
```
driver my_driver
```

### 驱动搜索路径

扩展驱动库按以下顺序搜索：

1. 环境变量 `IBV_EXTEND_DRIVERS` 中指定的绝对路径
2. 系统库目录（根据架构自动选择，如 `/usr/local/lib64`、`/usr/lib64`、`/usr/local/lib` 或 `/usr/lib`）
3. 当前目录

### 运行时依赖

运行时需要确保以下库可被找到：
- `libibverbs.so`
- `libibv_extend.so`

设置库路径：
```bash
export LD_LIBRARY_PATH=/path/to/lib:$LD_LIBRARY_PATH
```

## 核心接口说明

详见 [ibv_extend.h](./ibv_extend.h) 头文件

## 测试说明

### 测试程序

测试程序分为单元测试(ut)和系统测试(st)两个目录：

| 目录 | 程序 | 类型 | 说明 |
|------|------|------|------|
| `ut/` | `ibv_extend_ut` | 可执行文件 | 单元测试程序，测试所有接口和边界条件 |
| `st/` | `main_test` | 可执行文件 | 系统测试程序，测试基本功能流程 |
| `st/` | `libdriver_test.so` | 共享库 | 模拟厂商驱动，用于系统测试 |

### 单元测试 (ut/)

单元测试使用Mock驱动模拟真实设备行为，测试覆盖所有API接口和边界条件。

#### 编译和运行单元测试

使用build.sh脚本可以方便地编译和运行单元测试：

```bash
# 编译并运行单元测试
./build.sh -u

# 编译、运行单元测试并生成覆盖率报告
./build.sh -c

# Debug模式编译并运行单元测试
./build.sh -t=debug -u

# Debug模式编译、运行测试并生成覆盖率报告
./build.sh -t=debug -c
```

#### build.sh 单元测试相关参数

| 参数 | 长参数 | 说明 |
|------|--------|------|
| `-u` | `--run-ut` | 编译后运行单元测试 |
| `-c` | `--coverage` | 启用覆盖率并运行单元测试，生成覆盖率报告 |

#### 手动编译和运行

也可以手动编译和运行：

```bash
# 进入构建目录
cd build

# 编译单元测试（启用覆盖率）
cmake -DENABLE_COVERAGE=ON ..
make ibv_extend_ut

# 运行单元测试
./ut/ibv_extend_ut
```

#### 单元测试覆盖范围

单元测试包含以下测试套件：

| 测试套件 | 测试内容 |
|----------|----------|
| `test_ibv_open_extend` | 打开扩展上下文、NULL参数、alloc_context失败 |
| `test_ibv_close_extend` | 关闭扩展上下文、NULL参数、驱动不匹配 |
| `test_ibv_query_device_extend` | 查询设备扩展能力、NULL参数、query_device为NULL |
| `test_ibv_create_qp_extend` | 创建QP、NULL参数、ops为NULL、create_qp为NULL |
| `test_ibv_destroy_qp_extend` | 销毁QP、NULL参数、ops为NULL、destroy_qp为NULL |
| `test_ibv_create_cq_extend` | 创建CQ、NULL参数、ops为NULL、create_cq为NULL |
| `test_ibv_destroy_cq_extend` | 销毁CQ、NULL参数、ops为NULL、destroy_cq为NULL |
| `test_ibv_create_srq_extend` | 创建SRQ、NULL参数、ops为NULL、create_srq为NULL |
| `test_ibv_destroy_srq_extend` | 销毁SRQ、NULL参数、ops为NULL、destroy_srq为NULL |
| `test_null_parameter_handling` | 所有接口的NULL参数处理 |
| `test_driver_registration` | 驱动注册和查找 |
| `test_verbs_register_driver_extend` | 驱动注册函数、NULL ops、重复注册 |
| `test_try_extend_driver` | 驱动匹配、NULL设备 |
| `test_ibv_open_extend_edge_cases` | NULL设备、边界情况 |
| `test_ibv_close_extend_edge_cases` | 设备不匹配场景 |
| `test_create_destroy_with_null_ops` | ops为NULL、create/destroy函数为NULL |
| `test_destroy_null_parameters` | destroy函数NULL参数处理 |
| `test_full_lifecycle` | 完整生命周期测试 |
| `test_multiple_create_destroy` | 多次创建销毁 |
| `test_different_dma_modes` | 不同DMA模式 (DEFAULT/INDEP_UB) |
| `test_different_qp_types` | 不同QP类型 (RC/UC/UD) |
| `test_driver_loading_flow` | 驱动加载流程 |
| `test_ibv_open_extend_driver_search` | 驱动查找流程 |
| `test_ibv_close_extend_error_handling` | 错误处理 |
| `test_verbs_register_driver_extend_edge_cases` | 多驱动注册、重复注册 |
| `test_ibv_open_extend_null_device` | NULL设备处理 |
| `test_ibv_create_qp_extend_edge_cases` | QP创建边界情况 |
| `test_ibv_create_cq_extend_edge_cases` | CQ创建边界情况 |
| `test_ibv_create_srq_extend_edge_cases` | SRQ创建边界情况 |
| `test_concurrent_like_scenarios` | 并发场景模拟 |
| `test_error_recovery` | 错误恢复测试 |
| `test_ibv_extend_get_version` | 版本获取接口测试 |
| `test_ibv_extend_check_version` | 版本兼容性检查测试（各种版本组合） |
| `test_version_boundary_values` | 版本边界值测试 |
| `test_version_string_format` | 版本字符串格式验证 |

#### 代码覆盖率

单元测试支持代码覆盖率统计，使用gcov/lcov工具生成覆盖率报告。

##### 生成覆盖率报告

使用build.sh脚本自动生成覆盖率报告：

```bash
# 编译、运行测试并生成覆盖率报告
./build.sh -t=debug -c

# 报告生成位置
# - HTML报告: coverage_report/index.html
# - 打包文件: coverage_report_YYYYMMDD_HHMMSS.tar.gz
```

脚本会自动完成以下步骤：
1. 启用覆盖率编译选项
2. 编译项目
3. 运行单元测试
4. 生成覆盖率数据
5. 过滤并只保留ibv_extend.c的覆盖率
6. 生成HTML报告
7. 打包覆盖率报告

##### 手动生成覆盖率报告

也可以手动生成：

```bash
# 编译时启用覆盖率
cmake -DENABLE_COVERAGE=ON ..
make

# 运行测试
./ut/ibv_extend_ut

# 生成覆盖率报告
lcov --capture --directory . --output-file coverage.info
lcov --extract coverage.info "*/ibv_extend.c" --output-file coverage.info
genhtml coverage.info --output-directory coverage_report

# 查看报告
open coverage_report/index.html
```

### 系统测试 (st/)

系统测试程序位于 `st/` 目录，用于测试基本功能流程。编译后的测试程序位于 `build/st/` 目录。

#### 运行系统测试

```bash
# 进入构建目录
cd build/st

# 设置库路径（包含主库和测试驱动）
export LD_LIBRARY_PATH=$PWD:$PWD/..:$LD_LIBRARY_PATH

# 运行主测试程序（不加载驱动）
./main_test

# 加载驱动测试程序运行
export IBV_EXTEND_DRIVERS="$PWD/libdriver_test.so"
./main_test
```

#### 系统测试覆盖

`main_test` 测试以下接口：

1. `ibv_extend_get_version()` - 获取库版本号
2. `ibv_extend_check_version()` - 检查版本兼容性
3. `ibv_open_extend()` - 打开扩展上下文
4. `ibv_query_device_extend()` - 查询设备扩展能力
5. `ibv_create_qp_extend()` - 创建 QP
6. `ibv_destroy_qp_extend()` - 销毁 QP
7. `ibv_create_cq_extend()` - 创建 CQ
8. `ibv_destroy_cq_extend()` - 销毁 CQ
9. `ibv_create_srq_extend()` - 创建 SRQ
10. `ibv_destroy_srq_extend()` - 销毁 SRQ
11. `ibv_close_extend()` - 关闭扩展上下文

### 驱动测试程序说明

`driver_test.c` 实现了一个模拟的厂商驱动，用于验证驱动注册和回调机制：

- 注册为 `mlx5` 设备驱动
- 实现所有必需的回调函数
- 打印调试信息便于追踪调用流程

## 使用示例

### 基本使用流程

```c
#include <infiniband/verbs.h>
#include "ibv_extend.h"

int main() {
    struct ibv_device **dev_list;
    struct ibv_context *context;
    struct ibv_context_extend *ctx_extend;
    struct ibv_qp_init_attr_extend qp_attr;
    struct ibv_qp_extend *qp;
    struct ibv_extend_ops ops;
    int num_devices;

    /* 1. 获取设备列表 */
    dev_list = ibv_get_device_list(&num_devices);
    if (!dev_list || num_devices == 0) {
        return -1;
    }

    /* 2. 打开设备 */
    context = ibv_open_device(dev_list[0]);
    if (!context) {
        ibv_free_device_list(dev_list);
        return -1;
    }

    /* 3. 打开扩展上下文 */
    ctx_extend = ibv_open_extend(context);
    if (!ctx_extend) {
        ibv_close_device(context);
        ibv_free_device_list(dev_list);
        return -1;
    }

    /* 4. 查询设备扩展能力 */
    struct ibv_device_attr_extend ext_attr;
    int ret = ibv_query_device_extend(ctx_extend, &ext_attr);
    if (ret != 0) {
        fprintf(stderr, "Failed to query device extend capabilities\n");
        ibv_close_extend(ctx_extend);
        ibv_close_device(context);
        ibv_free_device_list(dev_list);
        return -1;
    }

    /* 5. 检查设备是否支持 NDA */
    if (!(ext_attr.ext_cap & IBV_EXTEND_DEV_NDA)) {
        fprintf(stderr, "Device does not support NDA\n");
        ibv_close_extend(ctx_extend);
        ibv_close_device(context);
        ibv_free_device_list(dev_list);
        return -1;
    }

    /* 6. 设置回调函数 */
    memset(&ops, 0, sizeof(ops));
    ops.alloc = my_alloc;
    ops.free = my_free;
    /* ... 设置其他回调 ... */

    /* 7. 创建 CQ */
    struct ibv_cq_init_attr_extend cq_attr;
    struct ibv_cq_extend *cq;

    memset(&cq_attr, 0, sizeof(cq_attr));
    cq_attr.attr.cqe = 32;
    cq_attr.type = QU_BUF_DMA_MODE_DEFAULT;
    cq_attr.ops = &ops;

    cq = ibv_create_cq_extend(ctx_extend, &cq_attr);
    if (!cq) {
        fprintf(stderr, "Failed to create CQ\n");
        ibv_close_extend(ctx_extend);
        ibv_close_device(context);
        ibv_free_device_list(dev_list);
        return -1;
    }

    /* 8. 创建 QP */
    memset(&qp_attr, 0, sizeof(qp_attr));
    qp_attr.attr.cap.max_send_wr = 16;
    qp_attr.attr.cap.max_recv_wr = 16;
    qp_attr.attr.qp_type = IBV_QPT_RC;
    qp_attr.type = QU_BUF_DMA_MODE_DEFAULT;
    qp_attr.ops = &ops;

    qp = ibv_create_qp_extend(ctx_extend, &qp_attr);
    if (!qp) {
        fprintf(stderr, "Failed to create QP\n");
        ibv_destroy_cq_extend(ctx_extend, cq);
        ibv_close_extend(ctx_extend);
        ibv_close_device(context);
        ibv_free_device_list(dev_list);
        return -1;
    }

    /* 9. 使用 qp->sq_info 和 qp->rq_info 访问队列信息 */
    /* 使用 cq->cq_info 访问 CQ 信息 */

    /* 10. 销毁资源 */
    ibv_destroy_qp_extend(ctx_extend, qp);
    ibv_destroy_cq_extend(ctx_extend, cq);
    ibv_close_extend(ctx_extend);
    ibv_close_device(context);
    ibv_free_device_list(dev_list);

    return 0;
}
```

## 版本信息

- **版本**: v3.1.0
- **创建日期**: 2026/2/14
- **最后更新**: 2026/3/16
- **版权**: Copyright (c) Huawei Technologies Co., Ltd. 2026-2026. All rights reserved.

## 许可证

本软件受版权保护，未经授权不得复制、修改或分发。
