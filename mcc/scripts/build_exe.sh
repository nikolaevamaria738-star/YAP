#!/bin/sh
# Полная цепочка: исходник MiniC -> asm (mcc) -> объектный файл (nasm) -> exe (ld)
# Использование: scripts/build_exe.sh программа.mc [исполняемый_файл]
set -e
src="$1"
exe="${2:-a.out}"
[ -n "$src" ] || { echo "Использование: $0 программа.mc [exe]" >&2; exit 2; }
root="$(cd "$(dirname "$0")/.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
"$root/mcc" -o "$tmp/prog.asm" "$src"
nasm -f elf64 -o "$tmp/prog.o" "$tmp/prog.asm"
ld -o "$exe" "$tmp/prog.o"
