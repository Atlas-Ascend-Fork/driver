# Querying Device Maintenance and Debugging Configurations

## Product Support

<!-- npu="950" id1 -->

- Ascend 950PR/Ascend 950DT: Supported
<!-- end id1 -->
<!-- npu="A3" id2 -->
- Atlas A3 training products/Atlas A3 inference products: Supported
<!-- end id2 -->
<!-- npu="910b" id3 -->
- Atlas A2 training products/Atlas A2 inference products: Supported
<!-- end id3 -->
<!-- npu="310b" id4 -->
- Atlas 200I/500 A2 inference product: Supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products: Supported
<!-- end id5 -->
<!-- npu="910" id6 -->
- Atlas training products: Supported
<!-- end id6 -->

## Command Function

The command can query device configurations, including the device log level, automatic accelerator reset status in TaskSchedule, and the execution mode (serial or parallel) of tasks on the AI Core.

## Precautions

In container scenarios, add `--docker` when running the command, and the environment variable needs to be configured. An example is as follows:

```sh
source /usr/local/Ascend/cann/set_env.sh
export PATH=/usr/local/Ascend/driver/tools:$PATH
```

## Syntax

```sh
msnpureport config --get [--device <deviceId>]
```

## Command-Line Options

|Option|Required/Optional|Description|
|--|--|--|
|-d `<deviceId>` or --device `<deviceId>`|Optional|Sets the device ID (logical ID), which is 0 by default.<br>Some products may work in SMP mode, that is, multiple devices share an OS. In this case, if you specify the ID of any device within the OS, logs of all devices in the OS are exported.|

## Procedure

1. Log in to the host server.
2. Run the following command:

    ```sh
    msnpureport config --get
    ```

## Output Description

After the command is executed, the following information is displayed.

```sh
+--------------------------------+--------------------------------+
| Device ID: 0                   | Current Configuration          |
+================================+================================+
| Icache check Range             | 1000                           |
| Accelerator Recover            | Enable                         |
| Aic Coremask                   | 0x1ff1cff                      |
| Aiv Coremask                   | 0x3ffff03f0ffff                |
| Aic Singlecommit               | Enable                         |
+-------- Log Level -------------+--------------------------------+
| Global Level                   | ERROR                          |
| Event Level                    | ENABLE                         |
| Module [IMP]                   | ERROR                          |
| Module [IMU]                   | ERROR                          |
| Module [LP]                    | ERROR                          |
| Module [TSDUMP]                | ERROR                          |
| Module [TS]                    | ERROR                          |
...
```

The Aic Coremask and Aiv Coremask fields are in the bitmap structure.
