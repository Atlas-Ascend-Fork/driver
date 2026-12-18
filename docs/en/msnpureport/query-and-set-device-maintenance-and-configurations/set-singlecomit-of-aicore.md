# Setting singlecommit of the AI Core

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

The command is used to set singlecommit of the AI Core.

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
msnpureport config --set [--device <deviceId>] --singlecommit <singlecommitflag>
```

## Command-Line Options

|Option|Required/Optional|Description|
|--|--|--|
|-d `<deviceId>` or --device `<deviceId>`|Optional|Sets the device ID (logical ID), which is 0 by default.<br>Some products may work in SMP mode, that is, multiple devices share an OS. In this case, if you specify the ID of any device within the OS, logs of all devices in the OS are exported.|
|--singlecommit `<singlecommitflag>`|Required|Sets the serial or parallel execution mode of tasks on the AI Core. The values are as follows: <br>- 0: The AI Core singlecommit mode is disabled. In this case, multiple instructions in the AI Core are parallel. This option is the default value.<br>- 1: The AI Core singlecommit mode is enabled. In this case, multiple instructions in the AI Core are serial. If this value is used, the AI Core singlecommit mode needs to be disabled in a timely manner after the fault locating is completed. If the operating environment is restarted, the AI Core singlecommit mode is disabled by default.|

## Procedure

1. Log in to the host server.
2. Run the following commands as required.

    ```sh
    msnpureport config --set --device 1 --singlecommit 0
    ```
