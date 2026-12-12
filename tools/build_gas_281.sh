#!/usr/bin/env bash
# Build unmodified historical GNU Binutils 2.8.1 MIPS assembler (tools/gas-2.8.1/as)
# from the official GNU release tarball.
#
# Usage:
#   tools/build_gas_281.sh [path/to/binutils-2.8.1.tar.gz]
#
# If no tarball argument is given, downloads from ftp.gnu.org into tools/gas-2.8.1/.
# Fails closed if the tarball SHA-256 does not match the official release digest.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT_DIR="${ROOT}/tools/gas-2.8.1"
TARBALL_URL="https://ftp.gnu.org/gnu/binutils/binutils-2.8.1.tar.gz"
EXPECTED_SHA256="c7ad94c18f098f0580d0a7cd68638e98aa98571078536934fdc85f5e9047bf5a"

mkdir -p "${OUT_DIR}"

if [ $# -ge 1 ]; then
    TARBALL="$1"
else
    TARBALL="${OUT_DIR}/binutils-2.8.1.tar.gz"
    if [ ! -f "${TARBALL}" ]; then
        echo "Downloading ${TARBALL_URL} ..."
        curl -fsSL "${TARBALL_URL}" -o "${TARBALL}"
    fi
fi

ACTUAL_SHA256="$(sha256sum "${TARBALL}" | awk '{print $1}')"
if [ "${ACTUAL_SHA256}" != "${EXPECTED_SHA256}" ]; then
    echo "ERROR: SHA-256 mismatch for ${TARBALL}" >&2
    echo "  expected: ${EXPECTED_SHA256}" >&2
    echo "  actual:   ${ACTUAL_SHA256}" >&2
    exit 1
fi
echo "Verified binutils-2.8.1.tar.gz SHA-256: ${ACTUAL_SHA256}"

WORK="$(mktemp -d "${OUT_DIR}/build.XXXXXX")"
trap 'rm -rf "${WORK}"' EXIT

tar -xzf "${TARBALL}" -C "${WORK}" --exclude='*/testsuite/*'

mkdir -p "${WORK}/build"
cd "${WORK}/build"

# Build 32-bit (-m32) matching --host=i686-pc-linux-gnu and at -O0 so modern
# GCC does not miscompile 1997 macro_build_lui() in gas/config/tc-mips.c.
CC32="gcc -m32 -std=gnu89 -Wno-implicit-function-declaration -Wno-implicit-int -Wno-int-conversion -Wno-incompatible-pointer-types -fcommon -O0"
CC="${CC32}" "${WORK}/binutils-2.8.1/configure" \
    --host=i686-pc-linux-gnu \
    --target=mipsel-elf \
    --disable-nls >/dev/null

make -j"$(nproc)" all-gas >/dev/null

install -m 0755 "${WORK}/build/gas/as.new" "${OUT_DIR}/as"
echo "Installed unmodified GNU as 2.8.1 to ${OUT_DIR}/as"
"${OUT_DIR}/as" --version | head -n 2
