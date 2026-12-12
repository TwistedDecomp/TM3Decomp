#!/usr/bin/env bash
# Install public build tools locally. SDK discovery is a separate, offline step.
set -euo pipefail
cd "$(dirname "$0")/.."
manifest=docs/rev1_build_inputs.sha256
maspsx=42b862c988fe7a13fe4e7ac0ebec90ed6b9fb763
fail() { echo "setup: $*" >&2; exit 1; }
[[ $(uname -sm) == "Linux x86_64" ]] || fail "This toolchain requires x86-64 Linux."
[[ "$PWD" != *" "* ]] || fail "Use a repository path without spaces."
for tool in git curl python3 gcc tar sha256sum awk; do
    command -v "$tool" >/dev/null || fail "Install $tool first (see docs/BUILD.md)."
done
awk --version 2>/dev/null | grep 'GNU Awk' >/dev/null || fail "Install GNU awk as awk."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
printf 'int main(void) {return 0;}\n' | gcc -m32 -x c - -o "$work/test32" && "$work/test32" ||
    fail "Enable i386 execution and install GCC with 32-bit development libraries (gcc -m32)."

download() {
    curl -fsSL --retry 3 "$1" -o "$2"
    echo "$3  $2" | sha256sum -c -
}
# Read the same executable digests as make verify. Never replace a different local tool.
matches() {
    local expected
    expected=$(awk -v file="$1" '$2 == file {print $1}' "$manifest")
    [[ -n "$expected" ]] || fail "No checksum for $1"
    [[ -f "$1" ]] || return 1
    echo "$expected  $1" | sha256sum -c --quiet - ||
        fail "$1 differs from the manifest. Move it aside and retry."
    [[ -x "$1" ]] || fail "Run chmod +x $1"
}
mkdir -p tools/old-gcc tools/psyq_real
if ! matches tools/old-gcc/cc1.original || ! matches tools/old-gcc/cpp; then
    download https://github.com/decompals/old-gcc/releases/download/0.17/gcc-2.7.2-psx.tar.gz \
        "$work/gcc.tar.gz" 500a459b3485e885a8d302cac23c2a4632f3900e03a09153f6190699fd723571
    tar -xzf "$work/gcc.tar.gz" -C "$work" cc1 cpp
    matches tools/old-gcc/cc1.original || install -m755 "$work/cc1" tools/old-gcc/cc1.original
    matches tools/old-gcc/cpp || install -m755 "$work/cpp" tools/old-gcc/cpp
fi
if ! matches tools/psyq_real/wibo; then
    download https://github.com/decompals/wibo/releases/download/1.1.0/wibo-x86_64 \
        "$work/wibo" "$(awk '$2 == "tools/psyq_real/wibo" {print $1}' "$manifest")"
    install -m755 "$work/wibo" tools/psyq_real/wibo
fi
if [[ ! -d tools/maspsx-upstream ]]; then
    git clone --quiet --no-checkout https://github.com/mkst/maspsx.git tools/maspsx-upstream
    git -C tools/maspsx-upstream checkout --quiet --detach "$maspsx"
fi
awk '$2 ~ /^tools\/(maspsx-upstream|old-gcc)\// || $2 == "tools/psyq_real/wibo"' "$manifest" |
    sha256sum -c --quiet - || fail "Check your existing tool versions in docs/BUILD.md."

if [[ ! -x tools/.venv/bin/pip ]]; then
    python3 -m venv tools/.venv
fi
tools/.venv/bin/python -m pip install --disable-pip-version-check -q 'splat64[mips]==0.40.0' 'spimdisasm==1.40.3' 'libclang==18.1.1'
if [[ ! -x tools/gas-2.8.1/as ]]; then
    bash tools/build_gas_281.sh
fi

# Prefer the host's MIPS tools. Otherwise build the tested release without sudo.
export PATH="$PWD/tools/cross/bin:$PATH"
for tool in as ld objcopy nm readelf objdump; do
    if ! command -v "mipsel-linux-gnu-$tool" >/dev/null; then
        echo "Building GNU binutils 2.45 for mipsel-linux-gnu under tools/cross/"
        download https://ftp.gnu.org/gnu/binutils/binutils-2.45.tar.xz "$work/binutils.tar.xz" \
            c50c0e7f9cb188980e2cc97e4537626b1672441815587f1eab69d2a1bfbef5d2
        tar -xJf "$work/binutils.tar.xz" -C "$work"
        prefix=$PWD/tools/cross
        (cd "$work/binutils-2.45"
         ./configure --prefix="$prefix" --target=mipsel-linux-gnu --disable-werror --disable-nls \
             --disable-gprofng --disable-gdb --disable-sim --disable-gprof
         make -j8 MAKEINFO=true all-binutils all-gas all-ld
         make MAKEINFO=true install-binutils install-gas install-ld)
        break
    fi
done
echo "Public build tools ready."
