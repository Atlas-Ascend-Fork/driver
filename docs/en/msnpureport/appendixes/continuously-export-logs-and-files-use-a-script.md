# Continuously Exporting Logs and Files Using a Script

When a model inference or training job is running, executing the related msnpureport command to export device-side logs and files or host-side driver kernel logs may result in incomplete logs. For instance, logs might not be exported due to device exceptions, or they might be cleared because of prolonged task execution times. In this case, before executing the job, you can run the msnpureport\_auto\_export.sh script on the host to continuously export device-side logs and files to ensure that all log files generated before the device becomes abnormal can be obtained for fault locating.

- You are advised to run commands to continuously export logs and files. For details, see [Continuously Exporting Device-Side System Logs and Other Maintenance and Debugging Information](../export-device-logs-and-files/consecutively-export-device-logs-and-files.md)
- Only the root user is authorized to perform this operation. Ensure that common users cannot access the storage path specified by `<logAbsolutePath>`. Otherwise, common users can also operate the exported log files, which may cause security risks, such as malicious deletion of log files or system information leakage.
- Do not map the mmsnpureport\_auto\_export.sh script to a container when deploying a container as the script cannot run in a container.
- The msnpureport\_auto\_export.sh script continuously collects all device-side logs. Concurrent execution may cause redundant collection, wasting system resources. Therefore, concurrent execution is not recommended.
- In abnormal scenarios, device-side logs and files may fail to be exported continuously.
- If you want to stop exporting device-side logs and files or model inference/training is completed, press Ctrl+C or run the `kill -15 pid` command to stop the process.

  In the preceding command, pid indicates the process ID of the script for continuously exporting logs and files. You can run the `ps -elf | grep msnpureport_auto_export.sh` command to query it.

## Procedure

1. Log in to the server on the host as the root user.
2. Obtain msnpureport\_auto\_export.sh.

    msnpureport\_auto\_export.sh is stored in Driver installation directory,  _Driver_installation_path_/driver/tools/msnpureport\_auto\_export.sh

3. Run the following command in a directory (for example, /home/work) on which you have the execute permission to run the script:

    ```sh
    Driver_installation_path/driver/tools/msnpureport_auto_export.sh <timeInterval> <logAbsolutePathCapacity> <logAbsolutePath>
    ```

    Command example:

    ```sh
    /usr/local/Ascend/driver/tools/msnpureport_auto_export.sh 2 10 /home/log/
    ```

    You do not have the permission to run the msnpureport\_auto\_export.sh script in a locked directory. Run the lsattr command to check the directory attribute. A directory whose attribute has the i option is a locked directory. To run the script in the locked directory, run the `chattr -i <locked_directory`> command to remove the i option. After the script is executed, you are advised to run the `chattr +i <locked_directory>` command to add the i option to the directory. For security purposes, you are advised not to run the script in a locked directory.

    Table 1 describes the options.

**Table 1**  Command-line options

|Option|Description|
|--|--|
|`<timeInterval>`|Interval for exporting logs and files. The value is an integer greater than 0 (unit: second), for example, 2s.|
|`<logAbsolutePathCapacity>`|Capacity of the directory for storing exported logs and files. The value is an integer greater than or equal to 2 (unit: GB), for example, 10 GB.|
|`<logAbsolutePath>`|Path for storing exported logs and files. Only absolute paths are supported, for example, /home/log/.|
|`<logClearFlag>`|Whether to clear logs in the path when the script is started. The values are 1 (clear) and 0 (not clear). The default value is 1.|

After the script is executed successfully, the logs and files are stored in the directory (for example, /home/log/) specified when the script is executed. If the directory does not exist, it is automatically created. The following subdirectories are automatically created in this directory.

**Table 2**  Main directories and files

|Directory|Description|
|--|--|
|msnpureport_log_new|Directory for storing exported logs and files. It contains the following subdirectories:<br>- hisi_logs<br>- message<br>- system_info<br>- slog<br>- stackcore<br>The history.log file in the hisi_logs directory and the messages and messages.0 files in the message directory are aged in the files with the same names on the device. Therefore, after each export, add the exported content to the history_new.log and message_new.log files in the same directory and deduplicate the content to obtain all log files.<br>The log files in other directories are named after timestamps on the device. They are aged by deleting the log files with earlier timestamps. Therefore, after each export, you only need to copy the exported content to overwrite the original content to obtain all log files.|
|msnpureport_log_old|Directory for storing aged logs and files.<br>If the size of the logs stored in the msnpureport_log_new directory exceeds half of the size of the storage directory (for example, 10/2 = 5 G) specified when the script is executed, the logs and files in the msnpureport_log_old directory are automatically cleared. Then, all logs and files in the msnpureport_log_new directory are moved to the msnpureport_log_old directory.|
