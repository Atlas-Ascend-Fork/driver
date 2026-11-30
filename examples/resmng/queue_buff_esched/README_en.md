<!-- Copyright (c) 2026 Huawei Technologies Co., Ltd. All rights reserved. -->
# queue_buff_esched

## Description

This example demonstrates the main process from buff/queue/esched initialization, creating queue, applying for buff, creating esched group, queue enqueue, waiting for events and dequeue to release buff, which is a basic example of using queue/buff/esched.

## Supported Product Models

- Atlas A3 Training Series Products/Atlas A3 Inference Series Products
- Atlas A2 Training Series Products/Atlas 800I A2 Inference Products/A200I A2 Box Heterogeneous Components
- Atlas 200I/500 A2 Inference Products
- Atlas Inference Series Products
- Atlas Training Series Products

## Compilation and Running

For environment installation details and running details, refer to the [README](../../README.md) in the examples directory.

## QUEUE/BUFF/ESCHED API

In this sample, the key features and key interfaces involved are shown below:

- Initialization
    - Call halGrpCreate, halGrpAddProc, halGrpAttach, and halBuffInit interfaces to complete buff group creation and initialization.
    - Call halQueueSet, halQueueInit interfaces to complete queue initialization.
    - Call halEschedAttachDevice interface to complete esched initialization.
- Queue creation
    - Call halQueueCreate interface to create queue.
- Esched group creation
    - Call halEschedCreateGrp interface to create esched group.
- Subscribe dequeue event and wait for dequeue event
    - Call halQueueSubscribe interface to subscribe queue.
    - Call halEschedSubscribeEvent interface to subscribe dequeue event.
    - Call halEschedWaitEvent interface to wait for dequeue event.
- Buff application and enqueue
    - Call halMbufAlloc interface to apply for buff.
    - Call halQueueEnQueue interface to enqueue buff.
- Wait for event then dequeue and release buff
    - When halEschedWaitEvent interface returns 0, call halQueueDeQueue interface to dequeue buff.
    - Call halMbufFree interface to release buff.
- Queue information query
    - Call halQueueGetStatus interface to query queue status.
    - Call halQueueQueryInfo interface to query queue information.
- Esched deinitialization and queue destruction
    - Call halEschedDettachDevice interface to complete esched deinitialization.
    - Call halQueueDestroy interface to complete queue destruction.

## Known Issues

  None
