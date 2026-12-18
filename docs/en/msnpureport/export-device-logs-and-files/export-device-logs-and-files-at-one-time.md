# Exporting Device-Side System Logs and Other Maintenance and Debugging Information at a Time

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

## Function

The msnpureport tool can export device-side system logs, including:

- System logs of the Ctrl CPU (kernel-mode logs and user-mode logs generated during system process running), which reflect the overall running status of the AI Processor.
- System logs of the non-Ctrl CPU (for example, low-power electronics), which reflect the running status of components such as the low-power electronics, Task Scheduler, and ISP.

In addition, the msnpureport tool can export other maintenance and debugging information, such as black box logs, call stack information during device process coredump, and host-side driver kernel logs.

## Precautions

- This command is run only by the root user. Ensure that common users cannot access the current path where the command is executed. Otherwise, common users can also operate the exported log files, which may cause security risks, such as malicious deletion of log files or system information leakage.
- This command can be executed in multiple processes. You are advised to run no more than four processes at a time. Otherwise, the execution may fail due to insufficient resources. Concurrent use of the command in the same directory at the same time is not recommended because timestamp directory name conflicts may occur.
- In an unprivileged container, this command can only export host-side driver kernel logs. Other logs cannot be exported by this command. To export other logs, run this command as the root user on the host machine, or use a privileged container.
- In container scenarios, add `--docker` when running the command, and the environment variable needs to be configured. An example is as follows:

    ```sh
    source /usr/local/Ascend/cann/set_env.sh
    export PATH=/usr/local/Ascend/driver/tools:$PATH
    ```

## Syntax

```sh
msnpureport report [options]
```

## Command-Line Options

### -d `<deviceId>` or --device `<deviceId>`

Optional.Specifies the device ID (logical ID). By default, logs of all devices are exported.Some products may work in SMP mode, that is, multiple devices share an OS. In this case, if you specify the ID of any device within the OS, logs of all devices in the OS are exported.

### None

Optional.Exports the following information:

- Device-side system logs:
  - System logs of Ctrl CPUs
  - System logs of non-Ctrl CPUs
- Other maintenance and debugging information:
  - Call stack information during device process coredump
  - Black box logs
  - Maintenance and debugging information of the event scheduling module
  - Host-side driver kernel logs
  - Device-side OS logs

### -a or --all

Optional.Exports the following information:

- Device-side system logs:
  - System logs of Ctrl CPUs
  - System logs of non-Ctrl CPUs
- Other maintenance and debugging information:
  - Call stack information during device process coredump
  - Black box logs and device events
  - Maintenance and debugging information of the event scheduling module
  - Host-side driver kernel logs
  - Device-side OS logs

> [!NOTE]NOTE
> When you use the `-a` option to export black box information, if the export is suspended or slow, you are advised to run the `npu-smi set -t reset` command to reset the chip and then perform the export again. For details, see [《 npu-smi Command Reference》](https://support.huawei.com/enterprise/zh/ascend-computing/ascend-hdk-pid-252764743?category=reference-guides).

### -f or --force

Optional.Exports the following information:

- Device-side system logs:
  - System logs of Ctrl CPUs
  - System logs of non-Ctrl CPUs
- Other maintenance and debugging information:
  - Call stack information during device process coredump
  - Black box logs, black box device events, and maintenance and debugging history of the black box storage space
  - Maintenance and debugging information of the event scheduling module
  - Host-side driver kernel logs
  - Device-side OS logs

> [!NOTE]NOTE
> When you use the `-f` option to export black box information, if the export is suspended or slow, you are advised to run the `npu-smi set -t reset` command to reset the chip and then perform the export again. For details, see [《 npu-smi Command Reference》](https://support.huawei.com/enterprise/zh/ascend-computing/ascend-hdk-pid-252764743?category=reference-guides).

### -t `<type_id>` or --type `<type_id>`

Optional.Specifies the type of logs to be exported. The values are as follows:

- 0: exports the following information.
  - Device-side system logs: include System logs of Ctrl CPUs and System logs of non-Ctrl CPUs.
  - Other maintenance and debugging information: include Call stack information during device process coredump、Black box logs and device events、Maintenance and debugging information of the event scheduling module、Host-side driver kernel logs and Device-side OS logs.

- 1: exports the following information:
  - Device-side system logs:: include System logs of Ctrl CPUs and System logs of non-Ctrl CPUs.
  - Other maintenance and debugging information: include Maintenance and debugging information of the event scheduling module、Device-side OS logs and Logs of other modules, like DVPP、TEE、driver proc logs. Supported log types vary slightly depending on the product model; please refer to the actual product for details.

- 2: exports black box logs, black box device events, and maintenance and debugging history of the black box storage space.`-t 2` does not support concurrent execution of multiple processes. <!-- npu="A3,910b" id7 --><br>For the following products, the current hardware register information can also be exported. After the export, you are advised to reset the chip by running`npu-smi set -t reset`. For details, see[《 npu-smi Command Reference》](https://support.huawei.com/enterprise/zh/ascend-computing/ascend-hdk-pid-252764743?category=reference-guides).<!-- end id7 -->
  <!-- npu="910b" id8 -->
  - Atlas A2 training products/Atlas A2  inference products
  <!-- end id8 -->
  <!-- npu="A3" id9 -->
  - Atlas A3 training products/Atlas A3  inference products
  <!-- end id9 -->

- 3: exports call stack information during device process coredump.

  <!-- npu="950,A3,910b" id10 -->
- 4: exports vmcore files.For the following products, when the device OS heartbeat is lost, both vmcore files and black box logs are generated. For other products, vmcore files are not generated. `-t 4` does not support concurrent execution of multiple processes.
  <!-- npu="910b" id11 -->
  - Atlas A2 training products/Atlas A2  inference products
   <!-- end id11 -->
  <!-- npu="A3" id12 -->
  - A3 training products/Atlas A3  inference products
  <!-- end id12 -->

  <!-- npu="950" id13 -->
  - Ascend 950PR/Ascend 950DT
  <!-- end id13 -->

  <!-- end id10 -->

- 5: exports logs of other modules, like DVPP、TEE、driver proc logs. Supported log types vary slightly depending on the product model; please refer to the actual product for details.
- 6: The Maintenance and Debugging Information of Unified Bus.
  <!-- npu="310b" id14 -->
  - Atlas 200I/500 A2 inference product: Not Supported
  <!-- end id14 -->
  <!-- npu="310p" id15 -->
  - Atlas  inference products: Not Supported
  <!-- end id15 -->
  <!-- npu="910" id47 -->
  - Atlas training products: Not Supported
  <!-- end id47 -->
  <!-- npu="910b" id16 -->
  - Atlas A2 training products/Atlas A2  inference products: Not Supported
  <!-- end id16 -->
  <!-- npu="A3" id17 -->
  - Atlas A3 training products/Atlas A3  inference products: Not Supported
  <!-- end id17 -->
  <!-- npu="950" id18 -->
  - Ascend 950PR/Ascend 950DT: Supported
  <!-- end id18 -->
- 7: Log of AO(Always Online).
  <!-- npu="310b" id26 -->
  - Atlas 200I/500 A2 inference product: Not Supported
  <!-- end id26 -->
  <!-- npu="310p" id27 -->
  - Atlas  inference products: Not Supported
  <!-- end id27 -->
  <!-- npu="910" id48 -->
  - Atlas training products: Not Supported
  <!-- end id48 -->
  <!-- npu="910b" id28 -->
  - Atlas A2 training products/Atlas A2  inference products: Not Supported
  <!-- end id28 -->
  <!-- npu="A3" id29 -->
  - Atlas A3 training products/Atlas A3  inference products: Not Supported
  <!-- end id29 -->
  <!-- npu="950" id30 -->
  - Ascend 950PR/Ascend 950DT: Supported
  <!-- end id30 -->
- 8: The Count of AO(Always Online).
  <!-- npu="310b" id31 -->
  - Atlas 200I/500 A2 inference product: Not Supported
  <!-- end id31 -->
  <!-- npu="310p" id32 -->
  - Atlas  inference products: Not Supported
  <!-- end id32 -->
  <!-- npu="910" id49 -->
  - Atlas training products: Not Supported
  <!-- end id49 -->
  <!-- npu="910b" id33 -->
  - Atlas A2 training products/Atlas A2  inference products: Not Supported
  <!-- end id33 -->
  <!-- npu="A3" id34 -->
  - Atlas A3 training products/Atlas A3  inference products: Not Supported
  <!-- end id34 -->
  <!-- npu="950" id35 -->
  - Ascend 950PR/Ascend 950DT: Only accelerator cards (Atlas 150, Atlas 350) are supported
  <!-- end id35 -->
- 9: Serial port audio recording.
  <!-- npu="310b" id36 -->
  - Atlas 200I/500 A2 inference product: Not Supported
  <!-- end id36 -->
  <!-- npu="310p" id37 -->
  - Atlas  inference products: Not Supported
  <!-- end id37 -->
  <!-- npu="910" id50 -->
  - Atlas training products: Not Supported
  <!-- end id50 -->
  <!-- npu="910b" id38 -->
  - Atlas A2 training products/Atlas A2  inference products: Not Supported
  <!-- end id38 -->
  <!-- npu="A3" id39 -->
  - Atlas A3 training products/Atlas A3  inference products: Not Supported
  <!-- end id39 -->
  <!-- npu="950" id40 -->
  - Ascend 950PR/Ascend 950DT: Supported
  <!-- end id40 -->
- 10: CCU (Collective Communication Unit) logs.
  <!-- npu="310b" id42 -->
  - Atlas 200I/500 A2 inference product: Not Supported
  <!-- end id42 -->
  <!-- npu="310p" id43 -->
  - Atlas inference products: Not Supported
  <!-- end id43 -->
  <!-- npu="910" id51 -->
  - Atlas training products: Not Supported
  <!-- end id51 -->
  <!-- npu="910b" id44 -->
  - Atlas A2 training products/Atlas A2 inference products: Not Supported
  <!-- end id44 -->
  <!-- npu="A3" id45 -->
  - Atlas A3 training products/Atlas A3 inference products: Not Supported
  <!-- end id45 -->
  <!-- npu="950" id46 -->
  - Ascend 950PR/Ascend 950DT: Supported
  <!-- end id46 -->
- 11: network logs.
  <!-- npu="310b" id52 -->
  - Atlas 200I/500 A2 inference product: Not Supported
  <!-- end id52 -->
  <!-- npu="310p" id53 -->
  - Atlas inference products: Not Supported
  <!-- end id53 -->
  <!-- npu="910" id54 -->
  - Atlas training products: Not Supported
  <!-- end id54 -->
  <!-- npu="910b" id55 -->
  - Atlas A2 training products/Atlas A2 inference products: Not Supported
  <!-- end id55 -->
  <!-- npu="A3" id56 -->
  - Atlas A3 training products/Atlas A3 inference products: Not Supported
  <!-- end id56 -->
  <!-- npu="950" id41 -->
  - Ascend 950PR/Ascend 950DT: Supported
  <!-- end id41 -->
- 12: pageowner logs.
  <!-- npu="310b" id58 -->
  - Atlas 200I/500 A2 inference product: Not Supported
  <!-- end id58 -->
  <!-- npu="310p" id59 -->
  - Atlas inference products: Not Supported
  <!-- end id59 -->
  <!-- npu="910" id60 -->
  - Atlas training products: Not Supported
  <!-- end id60 -->
  <!-- npu="910b" id61 -->
  - Atlas A2 training products/Atlas A2 inference products: Supported
  <!-- end id61 -->
  <!-- npu="A3" id62 -->
  - Atlas A3 training products/Atlas A3 inference products: Supported
  <!-- end id62 -->
  <!-- npu="950" id63 -->
  - Ascend 950PR/Ascend 950DT: Supported
  <!-- end id63 -->
## Procedure

1. Log in to the server on the host as the root user.
2. Create a directory, for example, /var/log/npu/report, for storing exported files and ensure that the current user has the read, write, and execute permissions.
3. Run the data exporting command.

    ```sh
    msnpureport report
    ```

## Output Description

The device-side logs and files are exported to the host and stored in a folder named after the timestamp in the current directory (for example, /var/log/npu/report).

```sh
├── hisi_logs
│   └── device-id   //xception information of the corresponding device.
│       ├── Timestamp  //Folder named after the timestamp, which records the black box logs, black box device events, and maintenance and debugging history of the black box storage space.
│       │   ├── bin
│       │   │   └── vmcore //vmcore file, which is generated only when the device OS heartbeat is lost.
│       ├── ub      //The Maintenance and Debugging Information of Unified Bus.This directory is currently soft-linked to ub_info/mami and will be deprecated in the future; please refer to ub_info/mami for relevant information.
│       │    ...
│       └── history.log  //Records the exceptions generated in each folder.
│   └── device_info.txt  //Records the device information.
├── slog
│   └── dev-os-id
│       ├── debug
│       │   ├── device-id
│       │   │   └── device-id_*.log  //System logs of non-Ctrl CPUs on the device
│       │   ├── device-app-pid
│       │   │   └── device-app-pid.log  //ebug logs generated by application processes on the device. They are generated only when the data fails to be sent back to the host.
│       │   └── device-os
│       │       └──device-os_*.log  //Debug logs generated by system processes on the device
│       ├── run
│       │   ├── device-app-pid
│       │   │   └── device-app-pid.log  //Run logs generated by application processes on the device. They are generated only when the data fails to be sent back to the host.
│       │   ├── device-os
│       │   │   └── device-os_*.log  //Run logs generated by system processes on the device  
│       │   └── event
│       │       └── event_*.log  //Event logs generated by system processes on the device
│       ├── security
│       │   ├── device-app-pid
│       │   │   └── device-app-pid.log  /Security logs generated by application processes on the device. They are generated only when the data fails to be sent back to the host.
│       │   └── device-os
│       │       └──device-os_*.log  //Security logs generated by system processes on the device
│       └── slogd  //Maintenance and debugging logs generated by the log tool
│   └── host
│       └──host_kernel.log  //Host-side driver kernel logs
├── stackcore   // Call stack information during process coredump
│   └── dev-os-id
│       │    ... //File names may vary depending on the product model (for example, stackcore.slogd.xx or coretrace.slogd.xx). The asys tool can be used to parse this file.
├── message  //Device-side OS logs
└── system_info
│   └── dev-os-id
│       │      ├── event_sched  //Maintenance and debugging information of the event scheduling module
│       │      ├── hal  //Driver proc logs
│       │      ├── start_dmesg  //Driver proc logs
│       │      └── tee  //TEE module logs
│       │      └── ...
├── ub_info // The Maintenance and Debugging Information of UB.
│   └── dev-os-{id}
│       ├── ubctl //The information of ubctl
│       ├── ...
│       └── mami  //The Maintenance and Debugging Information of mami. The asys tool can be used to parse this file.
│           ├── ubnl_dfx_statistic.bin
│           ├── ubnl_dfx_ssu_schedule.bin
│           ├── ubnl_dfx_config_item.bin
│           ├── ubmem_daw.bin
│           ├── ubtpl_acl_src.bin
│           ├── sl_to_vl.bin
│           └── ...     
├── ao_info // The Maintenance and Debugging Information of AO.
│   └── dev-os-{id}
│       ├── ao_self //Log of AO (Always Online).
│       ├── ao_cnt //The Count of AO (Always Online).
│       ├── ao_uart //Serial port audio recording.
├── ccu_info // The Maintenance and Debugging Information of CCU.
│   └── dev-os-{id}
│       └── {timestamp}
│           └── ccu_dfx.log // CCU maintenance and debugging log
├── network_info // The Maintenance and Debugging Information of network.
│   └── dev-os-{id}
│       └── network_sys_init.log // Network initialization log
├── pageowner_info // The Maintenance and Debugging Information of pageowner.
│   └── dev-os-{id}
│       └── pageowner_info.txt // Pageowner maintenance and debugging information
```

> [!NOTE]NOTE
> The asys tool can be used to parse the Maintenance and Debugging Information of UB. For details, see [《Troubleshooting》](https://hiascend.com/document/redirect/CannCommunityasys).

Replace id and pid with the device ID (physical ID) and the process ID, respectively. The asterisk (*) in each file name indicates the timestamp when the log file is created.

<!-- npu="950" id19 -->
Device ID in following products, Represents Logic ID.

Ascend 950PR/Ascend 950DT
<!-- end id19 -->
<!-- npu="A3,910b,910,310p,310b" id20 -->
Device ID in following products, Represents Physical ID.
<!-- end id20 -->
<!-- npu="310b" id21 -->
- Atlas 200I/500 A2 inference product
<!-- end id21 -->
<!-- npu="310p" id22 -->
- Atlas  inference products
<!-- end id22 -->
<!-- npu="910" id23 -->
- Atlas training products
<!-- end id23 -->
<!-- npu="910b" id24 -->
- Atlas A2 training products/Atlas A2  inference products
<!-- end id24 -->
<!-- npu="A3" id25 -->
- Atlas A3 training products/Atlas A3  inference products
<!-- end id25 -->
