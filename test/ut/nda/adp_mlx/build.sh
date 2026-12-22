#!/bin/bash
# ------------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ------------------------------------------------------------------------------------------------------------

set -euo pipefail
ut_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
provider="$(cd -- "$ut_dir/../../../../src/custom/nda/adp_mlx" && pwd)"
build="$ut_dir/build"
prefix="${NDA_RDMA_PREFIX:-}"
while (($#)); do
    case "$1" in
        -o=?*) build="${1#*=}" ;;
        --rdma-prefix)
            [[ -n "${2:-}" && "$2" != -* ]] || { echo "Missing RDMA prefix" >&2; exit 2; }
            prefix="$2"
            shift ;;
        -h|--help)
            cat <<'EOF'
Usage: bash build.sh [-o=BUILD_DIR] [--rdma-prefix DIR]
Build and run all CX7 unit tests. No hardware is required.
Default build directory: build/ next to this script.
Offline: set NDA_RDMA_SOURCE_DIR or NDA_RDMA_SOURCE_RPM.
For an existing safety library, set NDA_SECUREC_INCLUDE_DIR and NDA_SECUREC_LIBRARY.
Missing sources are downloaded and cached in the build directory.
EOF
            exit 0 ;;
        *) echo "Unknown option: $1 (see --help)" >&2; exit 2 ;;
    esac
    shift
done

mkdir -p -- "$build"
build="$(cd -- "$build" && pwd)"
source_dir="$(bash "$provider/tools/prepare_rdma_source.sh" "$build/dependencies/rdma-source")"
echo "[UT] RDMA source: $source_dir"
cmake -S "$ut_dir" -B "$build" -DCMAKE_BUILD_TYPE=Debug \
    -UNDA_IBVERBS_LIBRARY -UNDA_MLX5_LIBRARY -UNDA_RDMA_INCLUDE_DIR \
    -UNDA_SECUREC_INCLUDE_DIR -UNDA_SECUREC_LIBRARY \
    "-DNDA_RDMA_PREFIX=$prefix" "-DNDA_RDMA_SOURCE_DIR=$source_dir" \
    "-DNDA_RDMA_UAPI_INCLUDE_DIR=${NDA_RDMA_UAPI_INCLUDE_DIR:-$source_dir/kernel-headers}" \
    "-DNDA_CCAN_INCLUDE_DIR=${NDA_CCAN_INCLUDE_DIR:-$source_dir}" \
    -DNDA_UT_FETCH_SECUREC=ON
cmake --build "$build" --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-4}"
cd -- "$build"
ctest --output-on-failure --no-tests=error
