#!/usr/bin/env bash
# Builds QuickTest stage1 and stage2, then assembles dist/ so it can be copied to the SD card root.
#
# dist/ layout:
#   dist/bootloader/payloads/quicktest_stage1.bin   <- launched from hekate's Payloads menu
#   dist/config/horizon-oc/quicktest.bin            <- stage2, loaded by stage1
set -euo pipefail

cd "$(dirname "$0")"

if [ -z "${DEVKITARM:-}" ]; then
	echo "error: DEVKITARM is not set. Point it at your devkitARM install, e.g.:" >&2
	echo "       export DEVKITARM=/opt/devkitpro/devkitARM" >&2
	exit 1
fi

make -j"$(nproc 2>/dev/null || echo 4)" all

rm -rf dist
mkdir -p dist/bootloader/payloads dist/config/horizon-oc

cp build/quicktest_stage1.bin dist/bootloader/payloads/quicktest_stage1.bin
cp build/quicktest_stage2.bin dist/config/horizon-oc/quicktest.bin

echo
echo "dist/ ready. Copy its contents to the SD card root:"
find dist -type f | sort | sed 's/^/  /'
