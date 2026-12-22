# re3-Vulkan

Build re3 (GTA III) for Linux with SDL2, [librw-vulkan](https://github.com/Polarrrris/librw-vulkan) and optional **30 Hz gameplay with independent rendering**. The simulation stays at 30 ticks per second while the camera, characters, vehicles and moving parts are interpolated for higher refresh rates. This is the GTA III counterpart of [reVC-Vulkan](https://github.com/Polarrrris/reVC-Vulkan).

This is a patch, a build script and this guide. No game assets, executables or saves are included. You need your own legally obtained copy of the classic PC version of GTA III, not the Definitive Edition.

**Looking for the R36S / PortMaster package?** Use [re3-PortMaster releases](https://github.com/Polarrrris/re3-PortMaster/releases) instead. That package does not include the interpolation yet.

## Build on Linux

You need Bash, Git, CMake, Ninja, a C/C++ toolchain, pkg-config and development files for SDL2, OpenAL, mpg123, Vulkan, glslang and SPIRV-Tools. Running the game also requires a Vulkan driver. The script does not install packages, run the game or deploy anything.

```bash
git clone https://github.com/Polarrrris/re3-Vulkan.git
cd re3-Vulkan
./build.sh ../re3-build ON
```

Choose a **new directory** for each build. The script fetches the pinned upstream sources from GitHub, applies `re3-vulkan-highfps.patch` in a fresh checkout and checks the complete patched Git tree. It then builds the executable and, in `ON` mode, runs the headless regression at 20, 30, 60, 90, 120, 144, 165 and 240 FPS. These tests need no game data or display. Set `JOBS` to change the number of parallel jobs (default 4).

- Executable: `../re3-build/build/src/re3`
- Patched checkout: `../re3-build/source` (changes staged, no commit created)
- Implementation notes: `../re3-build/source/docs/fixed30.md`

For the original timing with the same Vulkan backend:

```bash
./build.sh ../re3-build-legacy OFF
```

## Run

1. Make a separate working copy of your game directory. Keep your existing installation, settings and saves backed up.
2. Merge the **contents** of `../re3-build/source/gamefiles/` into that copy, put the built `re3` in its root and run `./re3` from there.
3. In the `ON` build, turn **Frame Limiter OFF** in the display settings to activate fixed-step gameplay. VSync is independent. Menus, pause, cutscenes and replay use the original update path.

Interpolation adds up to one simulation tick of visual latency. Set `RE3_NO_PLAYER_INTERPOLATION=1` to turn it off for the player only.

## Source and verification

| Input | Pinned revision |
| --- | --- |
| [nosro1/re3, `sdl2`](https://github.com/nosro1/re3/tree/ead2747eadbbdbf0e134eea6679364153dd6c4b8) | `ead2747eadbbdbf0e134eea6679364153dd6c4b8` |
| [Polarrrris/librw-vulkan, `vulkan`](https://github.com/Polarrrris/librw-vulkan/tree/e9e7fa7ee06da13fbf17f7149ca045677a7e213a) | `e9e7fa7ee06da13fbf17f7149ca045677a7e213a` |
| Expected patched Git tree, including the librw gitlink | `110a5ba288cb6f6f2e4a53e7701bd08fe4c693ab` |

The patch already contains the changes of `re3-vulkan.patch` from the PortMaster package. Do not apply it on top of that patch or on a different upstream revision. To apply it by hand, use a fresh checkout of the base commit, run `git apply --index --unidiff-zero --whitespace=error-all /absolute/path/to/re3-vulkan-highfps.patch` and compare `git write-tree` with the value above.

Credit to the re3/reVC contributors, the SDL2 port maintainers and the librw contributors. This project is unofficial and does not grant rights to the original game or third-party material.

## 繁體中文快速說明

這裡只有 GTA III(re3)的 Linux Vulkan 高刷新率補丁、建置腳本與說明,不含遊戲本體。

用上面的指令建置到**全新目錄**,再把 `source/gamefiles/` 的內容合併到遊戲目錄的副本,並將 `re3` 放進副本根目錄執行。`ON` 版要在遊戲的顯示設定中**關閉幀率限制器(Frame Limiter)**,才會啟用固定 30 Hz 邏輯與獨立渲染;垂直同步可另行設定。`OFF` 版保留原有計時方式。
