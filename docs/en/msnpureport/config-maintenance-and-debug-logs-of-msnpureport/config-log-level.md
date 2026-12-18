# Configuring the Maintenance and Debugging Log Level of the msnpureport Tool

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

The command is used to set the maintenance and debugging log level of the msnpureport tool.

## Precautions

- This command is run only by the root user.
- In container scenarios, add `--docker` when running the command, and the environment variable needs to be configured. An example is as follows:

    ```sh
    source /usr/local/Ascend/cann/set_env.sh
    export PATH=/usr/local/Ascend/driver/tools:$PATH
    ```

## Syntax

```sh
msnpureport report --log_level <value>
```

## Command-Line Options

|Option|Required/Optional|Description|
|--|--|--|
|--log_level `<value>`|Required|Sets the maintenance and debugging log level of the msnpureport tool. <br>- debug: DEBUG level <br>- info (default): INFO level <br>- warning: WARNING level <br>- error: ERROR level|

## Procedure

1. Log in to the host server.
2. Run the following commands as required.

    ```sh
    msnpureport report --log_level info
    ```

## Output Description

None
