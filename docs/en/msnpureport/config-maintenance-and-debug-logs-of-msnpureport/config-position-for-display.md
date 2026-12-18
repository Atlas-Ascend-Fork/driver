# Configuring the Position for Displaying Maintenance and Debugging Logs of the msnpureport Tool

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

The command is used to configure the position for displaying the maintenance and debugging logs of the msnpureport tool.

## Precautions

- This command is run only by the root user.
- In container scenarios, add `--docker` when running the command, and the environment variable needs to be configured. An example is as follows:

    ```sh
    source /usr/local/Ascend/cann/set_env.sh
    export PATH=/usr/local/Ascend/driver/tools:$PATH
    ```

- The command controls only the log display position during the execution of `msnpureport report [options]`.
- Syslog logs cannot be viewed in Docker. Therefore, you are advised to set --print to 1 in Docker.

## Syntax

```sh
msnpureport report --print <value>
```

## Command-Line Options

|Option|Required/Optional|Description|
|--|--|--|
|--print `<value>`|Required|Sets the position for displaying the msnpureport tool maintenance and debugging logs. The values are as follows:<br>- 0 (default): printed in the log file on the host <br>aarch64: /var/log/messages <br>x86_64: /var/log/syslog <br>- 1: printed on the screen|

## Procedure

1. Log in to the host server.
2. Run the following commands as required.

    ```sh
    msnpureport report --print 1
    ```

## Output Description

None
