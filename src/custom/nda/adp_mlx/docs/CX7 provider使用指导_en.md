# CX7 Provider User Guide

## Table of Contents

- [1. Introduction](#1-introduction)
- [2. Use Cases](#2-use-cases)
- [3. Installation](#3-installation)
  - [3.1 Build the CX7 Provider](#31-build-the-cx7-provider)
- [4. Usage](#4-usage)

## 1. Introduction

CX7 Provider is a user-space NDA (NPU Direct Async) adaptation component for ConnectX-7 network adapters. Through the ibv_extend extension framework, it provides applications with device queries, QP/CQ/SRQ creation and destruction, and QP UDP source port modification.

| Component | Purpose |
|---|---|
| `libibv_extend.so` | Extension interface framework responsible for Provider loading, device matching, extension context management, and interface dispatch |
| `libadp_mlx.so` | Unified mlx5 V2 Provider that retains the NDA resource interfaces and provides a UDP source port modification interface |

Applications provide memory allocation, deallocation, copying, and doorbell mapping callbacks through `ibv_extend_ops`. When the callbacks return NPU memory, queues and DBRs (doorbell records) can reside on the NPU; resource management objects remain on the host. See [ibv_extend.h](../../ibv_extend/ibv_extend.h) for interface definitions and [adp_mlx.c](../adp_mlx.c) for the Provider entry point.

## 2. Use Cases

NPU Direct Async is intended for communication scenarios in which Ascend NPU communication operators directly operate CX7 queues and doorbells. The application on the CPU creates resources, registers application memory, establishes connections, and passes queue layouts and doorbell information to the NPU operators. The NPU operators generate WQEs, update DBRs, notify the network adapter, and read CQEs, reducing the overhead of having the host CPU post and process each communication request.

```mermaid
flowchart LR
    subgraph CPU[Host CPU]
        APP[Application]
        EXT[libibv_extend.so]
        ADP[libadp_mlx.so]
        RDMA[RDMA user-space libraries and kernel driver]
        APP --> EXT --> ADP --> RDMA
    end
    subgraph NPU[Ascend NPU]
        OP[Communication operator]
        QUEUE[SQ / RQ or SRQ / CQ / DBR]
        OP -->|Generate WQEs, update DBRs, read CQEs| QUEUE
    end
    NIC[CX7 network adapter]
    ADP -->|Call application callbacks: allocate and initialize| QUEUE
    APP -->|Pass resource information and launch operator| OP
    RDMA -->|Create network adapter resources| NIC
    OP -->|Write doorbells through mapped UAR| NIC
    NIC <-->|DMA| QUEUE
```

This scenario requires application-provided NPU memory callbacks, communication operators adapted to the CX7 format, and platform support for DMA to NPU memory and doorbell mapping. The Provider manages resources and exports information; passing interface resource tests does not mean that NPU data-plane communication has been verified.

## 3. Installation

Install matching `2410mlnx54` series `rdma-core-devel` and `libibverbs` packages in the build environment to provide verbs/mlx5 headers and RDMA user-space libraries. Use the NVIDIA RDMA packages that match the runtime environment.

### 3.1 Build the CX7 Provider

The following example uses the repository at `/home/test/driver_8587`. Adjust the path to match your directory.

**1. Build the CX7 Provider and the extension interface framework.**

```bash
cd /home/test/driver_8587/src/custom/nda/adp_mlx

bash build.sh
```

Confirm that the build succeeds and that `Staged NDA in .../output` is printed. Inspect the build artifacts:

```bash
ls -l output/include/ibv_extend.h output/lib/libibv_extend.so* output/lib/libadp_mlx.so*
```

**2. Install the shared libraries and header.**

Run the following in the `adp_mlx` directory:

```bash
install -d /usr/local/lib64 /usr/local/include
cp -a output/lib/libadp_mlx.so* /usr/local/lib64/
cp -a output/lib/libibv_extend.so* /usr/local/lib64/
install -m 644 output/include/ibv_extend.h /usr/local/include/
ldconfig
```

Use `output/lib` or the installation directory above to configure Provider loading as described in Section 4.

## 4. Usage

### 4.1 Configure Provider Loading

The extension framework supports both environment variables and configuration files; choose either method.

**Method 1: Environment variable.** Specify the Provider's absolute path, adjusting the installation directory as needed:

```bash
export IBV_EXTEND_DRIVERS=/usr/local/lib64/libadp_mlx.so
```

Separate multiple Providers with `:` or `;`.

**Method 2: Configuration file.** Once the libraries are installed and can be loaded dynamically, create the configuration as root:

```bash
install -d /etc/libibverbs_extend.d
printf 'driver adp_mlx\n' > /etc/libibverbs_extend.d/adp_mlx.conf
unset IBV_EXTEND_DRIVERS
```

The `adp_mlx` entry in the configuration corresponds to `libadp_mlx.so`.
