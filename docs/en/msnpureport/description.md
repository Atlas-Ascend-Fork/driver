# Description

The msnpureport tool is used to export device-side system logs and other maintenance and debugging information, and query and set the device-side maintenance and debugging information.

This tool is deployed in the path of the Ascend driver package (_Driver installation directory_/driver/tools/msnpureport). After the driver package is deployed, you can run msnpureport commands in any directory in the installation environment.

## Functions

This tool has the following functions:

- Exporting device-sde system logs and other maintenance and debugging information
  The information includes device-side system logs of Ctrl and non-Ctrl CPUs and black box logs, call stack information during device process coredump, and host-side driver kernel logs.
- Setting device configurations
  The configuration options include adjusting the device log level, enabling/disabling automatic accelerator reset in TaskSchedule, and defining task execution modes (serial or parallel) for operations on the AI Core.
- Querying device configurations
  The information that can be queried includes the device log level, automatic accelerator reset status in TaskSchedule, and the execution mode (serial or parallel) of tasks on the AI Core.

## Restrictions

- The msnpureport tool applies only to Ascend EP.
- The msnpureport tool cannot be used in the Ascend Virtual Instance scenario.
- For security purposes, you are not advised to run commands in the locked directory.

    You do not have the permission to run msnpureport commands in the locked directory. Run the `lsattr` command to check the directory attribute. A directory attribute with the i option is a locked directory. To run a script in the locked directory, run the `chattr -i <locked_directory>` command to remove the i option. After the command is executed, you are advised to run the `chattr +i <locked_directory>` command to add the i option to the directory.

- If a non-root user needs to use msnpureport, the `--install-for-all` parameter must be included during driver installation to ensure that the non-root user is granted Device-side permissions.
