# Setting the iCache Bit Flipping Check Range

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
- Atlas training products: Not Supported
<!-- end id6 -->

## Command Function

The command is used to set the iCache bit flipping check range to locate operator problems.

## Precautions

- This command is run only by the root user.
- In container scenarios, add `--docker` when running the command, and the environment variable needs to be configured. An example is as follows:

    ```sh
    source /usr/local/Ascend/cann/set_env.sh
    export PATH=/usr/local/Ascend/driver/tools:$PATH
    ```

- You are advised not to run the command when the Ascend AI application process is running. Otherwise, the application process may run abnormally. It is recommended that the command be executed after the application process exits.

## Syntax

```sh
msnpureport config --set [--device <deviceId>] --icachecheck <value>
```

## Command-Line Options

|Option|Required/Optional|Description|
|--|--|--|
|-d `<deviceId>` or --device `<deviceId>`|Optional|Sets the device ID (logical ID), which is 0 by default.<br>Some products may work in SMP mode, that is, multiple devices share an OS. In this case, if you specify the ID of any device within the OS, logs of all devices in the OS are exported.|
|--icachecheck `<value>`|Required|Sets the option value whose range is [0, 131072], in KB. For example, if the value is 128, the system checks whether the iCache (from 128 KB before the PC error to 128 KB after the PC error) is the same as the global memory (GM).<br>Before setting this option, you can obtain the iCache bit flipping check range (that is, the value of Icache check range) in the current environment by referring to [Querying Device Maintenance and Debugging Configurations](./query-device-maintenance.md)|

## Procedure

1. Log in to the host server.
2. Run the following commands as required.

    ```sh
    msnpureport config --set --device 0 --icachecheck 128
    ```
