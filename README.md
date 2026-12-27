# Shader Guard

Stops a crash in `d3dx9_43.dll` once the game uses more than 2 GB of memory.

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- Made for [SA Proper Shaders](https://www.patreon.com/djjr) 12-26 by Junior_Djjr and Jéssica Natália.

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file into a new folder in `modloader`, for example `modloader/Shader Guard/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the file again.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## How it works

AppRecipes.ShaderGuard.asi 1.0.0: makes the constant tables of d3dx9_43.dll work above 2 GB.

D3DX identifies a constant of a shader by a handle: the negated address of the constant, or the address of its name. It
tells them apart by the highest bit. For a constant above 2 GB that is wrong, and D3DX takes the handle for a name and
reads memory at a wrong place. gta_sa.exe can use 4 GB, so this happens once the game has used much memory.

Microsoft has a flag for such programs, D3DXCONSTTABLE_LARGEADDRESSAWARE. With it a handle is always a constant, and
names cannot be used as handles. Proper Shaders calls the function without flags, and it always looks up a constant by
its name first and then uses the handle, so the flag is right for it. D3DX also calls the function itself, and we leave
those calls as they are.

AppRecipes.ShaderGuard.log, next to the .asi, contains whether the add-on is on.

## Build

`sh build.sh`, with the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (i686) in `PATH`.

Tests: `test_shader_guard.c`. The comment at the top of each one says how to run it.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
