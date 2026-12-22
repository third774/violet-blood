#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
name=${1:-orbloom}
[[ $name =~ ^[a-z][a-z0-9_]{0,11}$ ]] || { echo 'Use a lowercase app ID of 1-12 characters' >&2; exit 2; }
root=$PWD
export PATH="$root/.tools:$root/.tools/deps/ziglang:$PATH" BLOOD_CPU=generic
mkdir -p out
stage=$(mktemp -d "$root/out/$name.XXXXXX")
cp package.blood sdk.blood "$stage/"
cp "examples/$name.blood" "$stage/main.blood"
(
  cd "$stage"
  blood test --engine vm
  blood build --target aarch64-linux-gnu --emit staticlib -o libapp.a
)
zig cc -target aarch64-linux-musl -O2 -static -fPIE -pie -s -Wl,--gc-sections \
  -DVB_NAME=\"$name\" runtime.c "$stage/libapp.a" -o "$stage/$name.elf"
mv "$stage/$name.elf" "out/$name.elf"
file "out/$name.elf"
