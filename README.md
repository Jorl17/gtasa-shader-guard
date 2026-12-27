# Shader Guard

Fixes a crash in `d3dx9_43.dll` that can happen with [SA Proper Shaders](https://www.patreon.com/djjr) once the game uses more than 2 GB of memory.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- Made for [SA Proper Shaders](https://www.patreon.com/djjr) 12-26 by Junior_Djjr and Jéssica Natália.
- `d3dx9_43.dll`, a part of the DirectX 9 runtime that [Proper Shaders](https://www.patreon.com/djjr) uses.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.ShaderGuard.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Shader Guard`, and copy `AppRecipes.ShaderGuard.asi` into it.
4. Start the game. Then open `AppRecipes.ShaderGuard.log`, which is in the same folder. The line `1.0.0 on.` means that the add-on works.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## How it works

**The problem.** `d3dx9_43.dll` identifies a constant of a shader by a handle. A handle is either the negated address of the constant or the address of its name, and the two are told apart by the highest bit. For a constant above 2 GB this bit is wrong. Then the handle is taken for a name, and memory is read at a wrong address. `gta_sa.exe` can use up to 4 GB, so this can happen after the game has used much memory.

**The fix.** Microsoft has a flag for programs with more than 2 GB, `D3DXCONSTTABLE_LARGEADDRESSAWARE`. With it, a handle is always a constant, and a name cannot be used as a handle. We replace `D3DXGetShaderConstantTable`, which has no flags, with a call that sets this flag. This is right for [Proper Shaders](https://www.patreon.com/djjr), because it always looks up a constant by its name first and then uses the handle. Calls from inside `d3dx9_43.dll` stay without the flag.

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

The test fills all memory below 2 GB and then reads the constants of a shader. It needs no file of the game. Without the add-on it reports `FAILED`, which shows the problem:

    test_shader_guard.exe
    test_shader_guard.exe <full path of AppRecipes.ShaderGuard.asi>

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
