#!/usr/bin/env bash
# Builds pinball.pdx with code for both the Playdate and the Windows simulator.
set -euo pipefail
cd "$(dirname "$0")"

arm="/c/Program Files (x86)/Arm GNU Toolchain arm-none-eabi/14.2 rel1/bin"
command -v arm-none-eabi-gcc >/dev/null || export PATH="$arm:$PATH"
sdk="$(cygpath -m "$PLAYDATE_SDK_PATH")"

[ -f build-device/CMakeCache.txt ] || cmake -B build-device -G "Unix Makefiles" \
	-DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$sdk/C_API/buildsupport/arm.cmake"
[ -f build-sim/CMakeCache.txt ] || cmake -B build-sim -A x64

# The simulator build runs last: it packages the device code from Source/ too.
cmake --build build-device
cmake --build build-sim --config Release
./build-sim/Release/table_test.exe
rm -rf pinball_DEVICE.pdx
echo "Built $(pwd)/pinball.pdx"
