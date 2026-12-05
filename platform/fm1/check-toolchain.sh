#!/bin/sh
# Cross-compile the framework from the current checkout and check its object header.
set -eu
export LC_ALL=C
if [ "$#" -gt 1 ]; then
    echo "Usage: sh platform/fm1/check-toolchain.sh [downloaded-toolchain.tar.xz]" >&2
    exit 2
fi
if [ "$(uname -sm)" != "Linux x86_64" ]; then
    echo "This pin supports a Linux x86_64 host." >&2
    exit 2
fi

root=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
package=pi32v2-llvm-23.1.6-2-linux-x64
release=https://github.com/jvitkauskas/pi32v2-llvm/releases/download/pi32v2-23.1.6-2
digest=b9aa6878a3e9863d54f7dea96ec5dd2e4f438b02a1503f7b042fa601bb5e4c22

scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
trap 'exit 1' HUP INT TERM
if [ "$#" -eq 1 ]; then
    archive=$1
else
    archive=$scratch/$package.tar.xz
    curl --proto '=https' --proto-redir '=https' --fail --location --show-error --silent \
        --retry 2 --max-time 120 --output "$archive" "$release/$package.tar.xz"
fi

if [ "$(sha256sum < "$archive" | cut -d' ' -f1)" != "$digest" ]; then
    echo "PI32V2 toolchain archive SHA-256 mismatch." >&2
    exit 1
fi
tar -xJf "$archive" -C "$scratch"
tools=$scratch/$package/bin
object=$scratch/instrument.o
cd "$root"
"$tools/clang" --target=pi32v2 -mcpu=ac791n -std=c11 -Os -ffreestanding -Wall -Wextra -Werror \
    -I. -c framework/instrument.c -o "$object"
"$tools/llvm-readelf" -h "$object" > "$scratch/header"
grep -Eq 'Type: +REL ' "$scratch/header"
grep -Eq 'Machine: +JieLi pi32v2$' "$scratch/header"
"$tools/llvm-nm" --defined-only "$object" | grep -Eq ' T fm_render_block$'
printf 'PASS framework/instrument.c -> PI32V2 relocatable object; SHA-256 '
sha256sum < "$object" | cut -d' ' -f1
