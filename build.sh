#!/bin/sh
# Builds AppRecipes.ShaderGuard.asi and its test. The 32-bit clang of llvm-mingw must be in PATH.
set -e
cd "$(dirname "$0")"
i686-w64-mingw32-clang -O2 -Wall -Wextra -Werror -shared -static -s -o AppRecipes.ShaderGuard.asi shader_guard.c -ld3dx9_43
i686-w64-mingw32-clang -O1 -Wall -Wextra -static -Wl,--large-address-aware -o test_shader_guard.exe test_shader_guard.c -ld3dx9_43
