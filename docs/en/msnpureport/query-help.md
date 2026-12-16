# Querying the Help Information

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

The command is used to query the help information about the msnpureport tool.

## Precautions

None

## Syntax

Query the help information about the msnpureport tool.

```sh
msnpureport help
msnpureport -h
msnpureport --help
```

These commands print the same new-command help.

Query the help information about the config subcommand of the msnpureport tool.

```sh
msnpureport config --help
```

Query the help information about the report subcommand of the msnpureport tool.

```sh
msnpureport report --help
```

## Command-Line Options

None

## Procedure

1. Log in to the host server.
2. Run the following commands as required.

    ```sh
    msnpureport help
    ```

## Output Description

The following command output is for reference only. The actual command output varies depending on the version.

```sh
Usage:  msnpureport <subcommand> [OPTIONS]
subcommand:
  config               configure settings and queries
  report               get device log
  version              get version information

get options information by msnpureport <subcommand> --help
Example:
      msnpureport config --help
```
