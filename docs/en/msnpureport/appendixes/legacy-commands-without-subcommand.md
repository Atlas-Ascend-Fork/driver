# Legacy Commands Without a Subcommand

msnpureport supports exporting logs, setting log levels, and querying log levels by using options without a subcommand. This command form is retained for compatibility with earlier versions. Use the `report` and `config` subcommands where possible.

A command without a subcommand is parsed as a legacy command only when the first option is `-a`, `-f`, `-g`, `-m`, `-e`, `-t`, `-r`, `-d`, `--docker`, or a corresponding long option. `help`, `-h`, and `--help` always print the new-command help. The legacy command help is printed only when parsing or executing a legacy command fails.

## Precautions

- Only the root user can export logs and files. Ensure that common users cannot access the current path where the command is executed.
- Only the root user can set log levels. Querying log levels is not restricted to a specific user.
- Exporting logs and files without any options is not supported in containers. In container scenarios, use `msnpureport report --docker`.
- `-a`, `-f`, `-t`, and the log level options `-g`, `-m`, `-e`, and `-r` are mutually exclusive. Only one of them can be specified at a time.
- In container scenarios, add `--docker` when running the command, and the environment variable needs to be configured. An example is as follows:

    ```sh
    source /usr/local/Ascend/cann/set_env.sh
    export PATH=/usr/local/Ascend/driver/tools:$PATH
    ```

## Syntax

```sh
msnpureport [options]
```

## Command-Line Options

|Option|Required/Optional|Description|
|--|--|--|
|None|Optional|Exports device-side system logs, host-side driver kernel logs, black box logs, and other maintenance and debugging information. This is equivalent to `msnpureport report`.|
|-a or --all|Optional|Exports device-side system logs, host-side driver kernel logs, black box logs, and black box device events. This is equivalent to `msnpureport report --all`.|
|-f or --force|Optional|Exports device-side system logs, host-side driver kernel logs, black box logs, black box device events, and maintenance and debugging history in the black box storage space. This is equivalent to `msnpureport report --force`.|
|-t \<type_id\> or --type \<type_id\>|Optional|Specifies the type of logs to be exported. The value range is 0 to 5. This is equivalent to `msnpureport report --type \<type_id\>`. For details about the content exported for each value, see [Exporting Device-Side System Logs and Other Maintenance and Debugging Information at a Time](../export-device-logs-and-files/export-device-logs-and-files-at-one-time.md).|
|-g \<level\> or --global \<level\>|Optional|Sets the global device-side log level. This is equivalent to `msnpureport config --set --log --global \<level\>`.|
|-m \<module:level\> or --module \<module:level\>|Optional|Sets the log level of a specified device-side module. This is equivalent to `msnpureport config --set --log --module \<module:level\>`.|
|-e \<level\> or --event \<level\>|Optional|Enables or disables device-side event logging. This is equivalent to `msnpureport config --set --log --event \<level\>`.|
|-r or --request|Optional|Queries the device-side slog log level. This is equivalent to `msnpureport config --get`.|
|-d \<deviceId\> or --device \<deviceId\>|Optional|Specifies the device ID (logical ID). The default value is 0. This option can be used only with `-g`, `-m`, `-e`, or `-r` and cannot be used with the export options `-a`, `-f`, or `-t`.|
|--docker|Optional|Mandatory when the command is executed in a container.|

For details about the values of `-g`, `-m`, and `-e`, see [Setting the Device-Side System Log Level](../query-and-set-device-maintenance-and-configurations/set-device-log-level.md).

## Procedure

1. Log in to the host server as the root user.
2. Go to the directory for storing exported files and run one of the following commands.

    In non-container scenarios, export all logs and files:

    ```sh
    msnpureport
    ```

    Export device-side system logs, host-side driver kernel logs, black box logs, and black box device events:

    ```sh
    msnpureport -a
    ```

    Export device-side system logs, host-side driver kernel logs, black box logs, black box device events, and maintenance and debugging history in the black box storage space:

    ```sh
    msnpureport -f
    ```

    Export logs of a specified type. For example, export only device-side system logs:

    ```sh
    msnpureport -t 1
    ```

3. Set or query the device-side log level.

    Set the global device-side log level to info:

    ```sh
    msnpureport -g info
    ```

    Set the log level of the device-side CCE module to debug:

    ```sh
    msnpureport -m CCE:debug
    ```

    Enable device-side event logging:

    ```sh
    msnpureport -e enable
    ```

    Query the log level of device 0:

    ```sh
    msnpureport -r
    ```

    Set the global log level of device 1 to info:

    ```sh
    msnpureport -g info -d 1
    ```

## Output Description

When logs and files are exported, device-side logs and files are exported to the host and stored in a folder named after the timestamp in the current directory. For details about the directory structure, see [Exporting Device-Side System Logs and Other Maintenance and Debugging Information at a Time](../export-device-logs-and-files/export-device-logs-and-files-at-one-time.md).

For details about the output when setting or querying log levels, see [Setting the Device-Side System Log Level](../query-and-set-device-maintenance-and-configurations/set-device-log-level.md) and [Querying Device Maintenance and Debugging Configurations](../query-and-set-device-maintenance-and-configurations/query-device-maintenance.md).
