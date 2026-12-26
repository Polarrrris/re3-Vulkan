#!/usr/bin/env bash
# Build in a fresh directory. Never modify an existing checkout or game install.
set -euo pipefail

if (( $# < 1 || $# > 2 )) || [[ -z ${1:-} ]]; then
    echo "Usage: $0 NEW_DIRECTORY [ON|OFF]" >&2
    exit 2
fi
mode=${2-ON}
jobs=${JOBS:-4}
case "$mode" in ON|OFF) ;; *) echo 'Expected ON or OFF for RE3_FIXED30.' >&2; exit 2 ;; esac
if [[ ! $jobs =~ ^[1-9][0-9]*$ ]]; then
    echo 'JOBS must be a positive integer.' >&2
    exit 2
fi
for tool in git cmake ninja; do
    command -v "$tool" >/dev/null || { echo "Missing tool: $tool" >&2; exit 1; }
done

patch_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
patch=$patch_dir/re3-vulkan-highfps.patch
base=ead2747eadbbdbf0e134eea6679364153dd6c4b8
expected_tree=00bc75f46130db807bc9b608a3129194a507f8c8
librw=417d786c6adcb0d38c45956ff1ecc675c9616cf9
[[ -r $patch ]] || { echo "Missing patch: $patch" >&2; exit 1; }
mkdir -- "$1"
cd -- "$1"
work=$(pwd -P)

echo "Fetching re3 base $base"
git init -q source
git -C source fetch --no-tags --depth=1 https://github.com/nosro1/re3.git "$base"
git -C source checkout -q --detach "$base"
# The patch omits unchanged upstream context. Require the exact input and output.
git -C source apply --index --unidiff-zero --whitespace=error-all "$patch"
git -C source diff --cached --check
if [[ $(git -C source write-tree) != "$expected_tree" ]]; then
    echo 'Patched tree does not match the tested revision. Stopping before build.' >&2
    exit 1
fi
git -C source submodule update --init --depth=1 -- vendor/librw
if [[ $(git -C source/vendor/librw rev-parse HEAD) != "$librw" ]]; then
    echo 'Unexpected librw revision.' >&2
    exit 1
fi

cmake -S source -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_C_FLAGS='-fno-strict-aliasing -fwrapv' \
    -DCMAKE_CXX_FLAGS='-fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks' \
    -DLIBRW_PLATFORM=GL3 -DLIBRW_GL3_GFXLIB=SDL2 -DLIBRW_GL3_VULKAN=ON \
    -DLIBRW_TOOLS=OFF -DLIBRW_INSTALL=OFF -DRE3_INSTALL=OFF \
    -DRE3_FIXED30="$mode"

targets=(re3 ps2import)
if [[ $mode == ON ]]; then targets+=(re3_fixed30_test); fi
cmake --build build --parallel "$jobs" --target "${targets[@]}"
if [[ $mode == ON ]]; then ./build/re3_fixed30_test; fi
printf 'Built RE3_FIXED30=%s: %s/build/src/re3 and build/ps2import\n' "$mode" "$work"
