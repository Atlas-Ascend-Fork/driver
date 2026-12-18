# Setting the Device-Side System Log Level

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

The command is used to set the device-side system log level.

## Precautions

- This command is run only by the root user.
- In container scenarios, add `--docker` when running the command, and the environment variable needs to be configured. An example is as follows:

    ```sh
    source /usr/local/Ascend/cann/set_env.sh
    export PATH=/usr/local/Ascend/driver/tools:$PATH
    ```

## Syntax

```sh
msnpureport config --set --log [options]
```

## Command-Line Options

**Table 1**  options

|Option|Required/Optional|Description|
|--|--|--|
|-d `<deviceId>` or --device `<deviceId>`|Optional|Sets the device ID (logical ID), which is 0 by default.<br>Some products may work in SMP mode, that is, multiple devices share an OS. In this case, if you specify the ID of any device within the OS, logs of all devices in the OS are exported.|
|-g `<level>` or --global `<level>`|Optional|Sets the global log level.<br>- debug: DEBUG level<br>- info: INFO level<br>- warning: WARNING level<br>- error: ERROR level<br>- null: NULL level (no log output)|
|-m `<module:level>` or --module `<module:level>`|Optional|Sets the log level of a module.<br>- module:  module name, for example, SLOG<br>- level: module level. Possible values are: debug: DEBUG level; info: INFO level; warning: WARNING level; error: ERROR level; null: level (no log output)|
|-e `<level>` or --event `<level>`|Optional|Enables or disables event logging.<br>- enable (default): enabled<br>- disable: disabled|

## Procedure

1. Log in to the host server.
2. Run the following commands as required.

    Use -g or --global to set the global log level on the device. For example, to set the global log level to info, run the following command:

    ```sh
    msnpureport config --set --log -g info
    ```

    Use -m or --module to set the log level of a module. For example, to set the log level of the CCE module to debug, run the following command:

    ```sh
    msnpureport config --set --log -m CCE:debug
    ```

    Use -e or --event to enable or disable event logging. For example, to enable event logging, run the following command:

    ```sh
    msnpureport config --set --log -e enable
    ```

    In addition to the preceding methods of setting the log level, you can also use -d or --device to specify the logical ID of a device. For example, to set the global log level of the device whose logical ID is 1 to info, run the following command:

    ```sh
    msnpureport config --set --log -g info -d 1
    ```

## Output Description

None

## SMP Description

Some products may work in SMP mode, that is, multiple devices share an OS. The process modules shared by the devices are deployed on the OS, and the unique modules, such as the TS, LP, IMP, and IMU modules, are deployed on the E-cores of the devices. In this case, when you use the -g and -d commands to set the log level, the log level of the shared process modules on the OS and all modules on the E-cores of the device specified by -d are set.

Physical and logical IDs:

- Run the npu-smi info command to view the NPU device IDs, which are the physical IDs. Assume that the value range of the physical ID is 0–7. Devices 0–3 are in a group and devices 4–7 are in another group. The physical ID group varies according to the actual situation.
- The queried physical IDs are arranged from top to bottom in ascending order by number. The corresponding logical IDs are numbered from 0 to n in ascending order. For example, if the queried physical IDs are 0, 1, 4, and 5, the corresponding logical IDs are 0, 1, 2, and 3. According to the preceding grouping information, physical IDs 0 and 1 form a group, and 4 and 5 form another group. Accordingly, logical IDs 0 and 1 form a group, and 2 and 3 form another group.
