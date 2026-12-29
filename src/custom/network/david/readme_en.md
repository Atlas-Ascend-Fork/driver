# Directory structure

```
custom/network/
|
├── david/
|   ├── common/                         # public layer: (hccn_tool、librdfx.so、IMP) share the same public lib.
|   └── hccn/                           # tools/driver: network manager driver entry.
|       ├── common/
|       └── host/
|           ├──  tool/                  # HOST user-mode binary: parsing messages, assembly command messages, flushing configuration to disk. 
|           |   ├── lib/
|           |   ├── xsfp/
|           |   ├── port/
|           |   ├── eth/
|           |   ├── udma/
|           |   ├── npu/
|           |   └── dft/
|           └── dsmi/
|               ├── lib/
|               ├── xsfp/
|               ├── port/
|               ├── eth/
|               ├── udma/
|               ├── npu/
|               └── dft/

```
