# Masking Task Execution on a Specified Vector Core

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
- Atlas 200I/500 A2 inference product: Not Supported
<!-- end id4 -->
<!-- npu="310p" id5 -->
- Atlas inference products: Supported
<!-- end id5 -->
<!-- npu="910" id6 -->
- Atlas training products: Not Supported
<!-- end id6 -->

## Command Function

The command is used to mask task execution on a specified Vector Core to locate the faulty Vector Core.

You are advised to use this command to locate faults in single-operator call scenarios.

<!-- npu="950,A3,910b" id7 -->
For products using the AI Core separated architecture, AI Core refers to AIC. The separated architecture splits an AI Core into two independent cores, AI Cube (AIC) and AI Vector (AIV), decoupling matrix computing from vector computing. Products using the separated architecture include:
<!-- end id7 -->

<!-- npu="910b" id8 -->

- Atlas A2 training products/Atlas A2 inference products
<!-- end id8 -->
<!-- npu="A3" id9 -->
- Atlas A3 training products/Atlas A3 inference products
<!-- end id9 -->
<!-- npu="950" id10 -->
- Ascend 950PR/Ascend 950DT
<!-- end id10 -->

## Precautions

- This command is run only by the root user.
- In container scenarios, add `--docker` when running the command, and the environment variable needs to be configured. An example is as follows:

    ```sh
    source /usr/local/Ascend/cann/set_env.sh
    export PATH=/usr/local/Ascend/driver/tools:$PATH
    ```

- You are advised not to run the command when the Ascend AI application process is running. Otherwise, the application process may run abnormally. It is recommended that the command be executed after the application process exits.
- An operator involving inter-core synchronization must obtain the required number of cores at once. After the command is used to mask a specified core, if the actual number of cores after masking is less than the number of cores required by the operator, the operator fails to be executed.

    You can run the command in [Querying Device Maintenance and Debugging Configurations](../query-and-set-device-maintenance-and-configurations/query-device-maintenance.md) to query the actual number of cores after masking. You can view the number of cores required by the operator in the debugging logs of the application on the host. The default path of the debugging logs is$HOME/ascend/log/debug/plog/plog-_pid_\_\*.log. You can search for core\_num to view the number of cores required by the operator.

## Syntax

```sh
msnpureport config --set [--device <deviceId>] --aiv_switch <switchflag> --coreid <coreid>
```

## Command-Line Options

|Option|Required/Optional|Description|
|--|--|--|
|-d `<deviceId>` or --device `<deviceId>`|Optional|Sets the device ID (logical ID), which is 0 by default.<br>Some products may work in SMP mode, that is, multiple devices share an OS. In this case, if you specify the ID of any device within the OS, logs of all devices in the OS are exported.|
|--aiv_switch `<switchflag>`|Required|Masks the Vector Core or not. The values are as follows:<br>- 0: masks the Vector Core. After you set the option to this value, the Vector Core is not masked by default if the operating environment is restarted.<br>- 1 (default): does not mask the Vector Core.|
|--coreid `<coreid>`|Required|Specifies the core ID. Multiple core IDs are separated by commas (,). A maximum of four Vector Cores can be specified at the same time. If one core ID is invalid, an error is reported.<br>To restore the initial value, set --aiv_switch to 1 and --coreid to 0xFFFF.|

## Procedure

1. Log in to the host server.
2. Run the following commands as required.

    ```sh
    msnpureport config --set --device 0 --aiv_switch 0 --coreid 5,6
    ```
