#!/usr/bin/env bash
# Сборка и запуск исполняемого файла из LLVM bitcode, созданного компилятором.
#
#   ./run_bc.sh path/to/file.bc

set -euo pipefail

[ $# -eq 1 ] || { echo "usage: $0 <file.bc>" >&2; exit 2; }
bc="${1%/}"

[ -f "$bc" ] || { echo "error: file not found: $bc" >&2; exit 2; }
[[ "$bc" == *.bc ]] || { echo "error: not a .bc file: $bc" >&2; exit 2; }

# Рантайм лежит относительно корня репозитория.
root="$(cd "$(dirname "$0")" && pwd)"
llvm_dir="$(brew --prefix llvm)"
[ -x "$llvm_dir/bin/llc" ] || { echo "error: llc not found (brew install llvm)" >&2; exit 1; }

base="${bc%.bc}"
obj="$base.o"
bin="$base"

"$llvm_dir/bin/llc" -filetype=obj -relocation-model=pic "$bc" -o "$obj"
c++ -std=c++20 -I"$root" -I"$llvm_dir/include" \
    "$obj" "$root"/codegen/*.cpp \
    -L"$llvm_dir/lib" -lLLVM -lm \
    -o "$bin"

"$bin"
