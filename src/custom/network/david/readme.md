# 目录结构

```
custom/network/
|
├── david/
|   ├── common/                         # 公共层：三层（hccn_tool、librdfx.so、IMP）共用框架库 
|   └── hccn/                           # 工具/驱动层：网络管理驱动总入口 
|       ├── common/
|       └── host/
|           ├──  tool/                  # host侧用户态二进制、职责：用户传入消息的解析、功能命令消息组装、命令字消息回显、配置功能的落盘 
|           |   ├── lib/
|           |   ├── xsfp/
|           |   ├── port/
|           |   ├── eth/
|           |   ├── udma/
|           |   ├── npu/
|           |   └── dft/
|           └── dsmi/
|               ├── lib/
|               ├── xsfp/
|               ├── port/
|               ├── eth/
|               ├── udma/
|               ├── npu/
|               └── dft/

```
