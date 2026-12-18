# Setting Whether TaskSchedule Automatically Resets the Accelerator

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

The command is used to set whether the TaskSchedule automatically resets the accelerator to export more detailed and accurate register information for fault locating. However, this configuration affects the execution performance.

## Precautions

- This command is run only by the root user.
- In container scenarios, add `--docker` when running the command, and the environment variable needs to be configured. An example is as follows:

  ```sh
  source /usr/local/Ascend/cann/set_env.sh
  export PATH=/usr/local/Ascend/driver/tools:$PATH
  ```

- You are advised not to run the command when the Ascend AI application process is running. Otherwise, the application process may run abnormally. It is recommended that the command be executed after the application process exits.
<!-- npu="A3,910b" id7 -->

- For the following products, in the AI Core fault locating scenario, after running the command to disable automatic accelerator reset, you need to reproduce the fault and use `--type 2` (see [Exporting Device-Side System Logs and Other Maintenance and Debugging Information at a Time](../export-device-logs-and-files/export-device-logs-and-files-at-one-time.md)) to export more detailed and accurate register information to help locate the fault.
  <!-- npu="910b" id8 -->
  - Atlas A2 training products/Atlas A2 inference products
  <!-- end id8 -->
  <!-- npu="A3" id9 -->
  - Atlas A3 training products/Atlas A3 inference products
  <!-- end id9 -->
  <!-- end id7 -->
  
## Syntax

```sh
msnpureport config --set [--device <deviceId>] --accelerator_recover <recoverflag>
```

## Command-Line Options

|Option|Required/Optional|Description|
|--|--|--|
|-d `<deviceId>` or --device `<deviceId>`|Optional|Sets the device ID (logical ID), which is 0 by default.<br>Some products may work in SMP mode, that is, multiple devices share an OS. In this case, if you specify the ID of any device within the OS, logs of all devices in the OS are exported.|
|--accelerator_recover `<recoverflag>`|Required|Sets whether to reset the accelerator. The values are as follows:<br>- 0: The TaskSchedule does not automatically reset the accelerator.<br>If this option is set to this value and fault locating is complete, you must restart the operating environment to restore AI Core services. After the environment is restarted, the accelerator is automatically reset by default.<br>- 1 (default): The TaskSchedule automatically resets the accelerator.|

## Procedure

1. Log in to the host server.
2. Run the following commands as required.

    ```sh
    msnpureport config --set --device 1 --accelerator_recover 0
    ```
