# 配置msnpureport工具维测日志级别

## 产品支持情况

<!-- npu="950" id1 -->

- Ascend 950PR&950DT系列产品：支持
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3系列产品：支持
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2系列产品：支持
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2推理产品：支持
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas推理系列产品：支持
<!-- end id5 -->
<!-- npu="910" id6 -->
- Atlas训练系列产品：支持
<!-- end id6 -->

## 命令功能

通过该命令可配置msnpureport工具维测日志级别。

## 注意事项

- 该命令仅支持root用户执行。
- 容器场景下，命令执行时需要添加--docker参数，且需要配置msnpureport环境变量，示例如下：

    ```sh
    export PATH=/usr/local/Ascend/driver/tools:$PATH
    ```

## 命令格式

```sh
msnpureport report --log_level <value>
```

## 参数说明

|参数|可选/必选|说明|
|--|--|--|
|--log_level `<value>`|必选|设置msnpureport工具维测日志级别。<br>- debug：表示DEBUG级别。<br>- info：表示INFO级别，默认为INFO级别。<br>- warning：表示WARNING级别。<br>- error：表示ERROR级别。|

## 使用示例

1. 登录Host侧服务器。
2. 执行以下命令。

    ```sh
    msnpureport report --log_level info
    ```

## 输出说明

无。
