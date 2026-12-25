# re3-Vulkan

Build re3 (GTA III) for Linux with SDL2, [librw-vulkan](https://github.com/Polarrrris/librw-vulkan) and optional **30 Hz gameplay with independent rendering**. The simulation stays at 30 ticks per second while the camera, characters, vehicles and moving parts are interpolated for higher refresh rates. This is the GTA III counterpart of [reVC-Vulkan](https://github.com/Polarrrris/reVC-Vulkan).

This is a patch, a build script and this guide. No game assets, executables or saves are included. You need your own legally obtained copy of the classic GTA III for PC **or PlayStation 2**, not the Definitive Edition.

**Looking for the R36S / PortMaster package?** Use [re3-PortMaster releases](https://github.com/Polarrrris/re3-PortMaster/releases) instead.

## Build on Linux

You need Bash, Git, CMake, Ninja, a C/C++ toolchain, pkg-config and development files for SDL2, OpenAL, mpg123, Vulkan, glslang and SPIRV-Tools. Running the game also requires a Vulkan driver. The script does not install packages, run the game or deploy anything.

```bash
git clone https://github.com/Polarrrris/re3-Vulkan.git
cd re3-Vulkan
./build.sh ../re3-build ON
```

Choose a **new directory** for each build. The script fetches the pinned upstream sources from GitHub, applies `re3-vulkan-highfps.patch` in a fresh checkout and checks the complete patched Git tree. It then builds the executable and, in `ON` mode, runs the headless regression at 20, 30, 60, 90, 120, 144, 165 and 240 FPS. These tests need no game data or display. Set `JOBS` to change the number of parallel jobs (default 4).

- Executable: `../re3-build/build/src/re3`
- Import tool for the PS2 version: `../re3-build/build/ps2import`
- Patched checkout: `../re3-build/source` (changes staged, no commit created)
- Implementation notes: `../re3-build/source/docs/fixed30.md` and `docs/ps2-graphics.md`

For the original timing with the same Vulkan backend:

```bash
./build.sh ../re3-build-legacy OFF
```

## Run

### With the PS2 version

Make an image (`.iso`) of your disc, then:

```bash
../re3-build/build/ps2import "GTA III.iso" ~/Games/gta3-ps2
cp ../re3-build/build/src/re3 ~/Games/gta3-ps2/
cd ~/Games/gta3-ps2 && ./re3
```

The folder must be new and needs about 1.2 GB. The disc image is only read. No files of the PC version are needed. PS2 Graphics is switched on in the new folder; for 30 frames a second and the trails too, choose **Like the Original PS2** in the menu.

- Only the American version (SLUS-20062) was tested. Discs with a different arrangement of sounds are refused.
- Models, textures, maps, missions, radio, speech and cutscenes are those of the PS2 version. Sounds are converted to the form the game needs.
- The menu's pictures and the texts are re3's. Walking sideways and backwards, which only the PC version has, is derived from walking forwards and looks simpler. The movies at the start aren't played.
- Don't exchange saves with the PC version, this wasn't tested.

### With the PC version

1. Make a separate working copy of your game directory. Keep your existing installation, settings and saves backed up.
2. Merge the **contents** of `../re3-build/source/gamefiles/` into that copy, put the built `re3` in its root and run `./re3` from there.
3. In the `ON` build, choose the **Frame Rate** in Options > Graphics Setup: 40, 60, 90, 120 or no limit draws interpolated frames between the 30 steps of the game, 30 draws the steps alone. VSync is independent. Menus, pause, cutscenes and replay use the original update path.

### Options

**PS2 Alpha Test**, in Graphics Setup, is on: it keeps the soft edges of plants and tree shadows from hiding what is behind them (blue or black outlines). It draws such models twice.

**PS2 Graphics**, in Graphics Setup, draws the game as the PlayStation 2 put it on the screen: 640x448, 4:3, TV softening, the console's alpha test and more, each with its own row. **Like the Original PS2** sets them all, with 30 frames a second and the trails. It is a simple version and wasn't measured against the original; the places of the HUD are the PC version's. It works with the data of either version.

Interpolation adds up to one simulation tick of visual latency. Set `RE3_NO_PLAYER_INTERPOLATION=1` to turn it off for the player only.

## Source and verification

| Input | Pinned revision |
| --- | --- |
| [nosro1/re3, `sdl2`](https://github.com/nosro1/re3/tree/ead2747eadbbdbf0e134eea6679364153dd6c4b8) | `ead2747eadbbdbf0e134eea6679364153dd6c4b8` |
| [Polarrrris/librw-vulkan, `vulkan`](https://github.com/Polarrrris/librw-vulkan/tree/5e11c7fa0acab64f05feac6c676edf61254629c7) | `5e11c7fa0acab64f05feac6c676edf61254629c7` |
| Expected patched Git tree, including the librw gitlink | `1f9786e58ea0b56fef70748263b26d1f3ddc7043` |

The patch already contains the changes of `re3-vulkan.patch` from the PortMaster package. Do not apply it on top of that patch or on a different upstream revision. To apply it by hand, use a fresh checkout of the base commit, run `git apply --index --unidiff-zero --whitespace=error-all /absolute/path/to/re3-vulkan-highfps.patch` and compare `git write-tree` with the value above.

Credit to the re3/reVC contributors, the SDL2 port maintainers and the librw contributors. This project is unofficial and does not grant rights to the original game or third-party material.

## 繁體中文快速說明

這裡只有 GTA III(re3)的 Linux Vulkan 高刷新率補丁、建置腳本與說明,不含遊戲本體。PC 版或 PS2 版的遊戲都可以使用。

**只有 PS2 版也能玩**:把自己的光碟做成 `.iso`,執行

```bash
../re3-build/build/ps2import "GTA III.iso" ~/Games/gta3-ps2
cp ../re3-build/build/src/re3 ~/Games/gta3-ps2/
cd ~/Games/gta3-ps2 && ./re3
```

- 目標必須是新資料夾,約需 1.2 GB;光碟映像只會被讀取,不需要 PC 版的檔案。
- 只測試過美版(SLUS-20062)。
- 模型、貼圖、地圖、任務、電台、語音和過場都來自 PS2 版;選單圖片與文字是 re3 自己的,側走和倒走的動作由工具產生,較為簡單。不播放開頭影片。
- 請勿與 PC 版互換存檔,這點沒有測試過。

**使用 PC 版**:

用上面的指令建置到**全新目錄**,再把 `source/gamefiles/` 的內容合併到遊戲目錄的副本,並將 `re3` 放進副本根目錄執行。`ON` 版在 Options > Graphics Setup 的 **Frame Rate** 選擇幀率:選 40、60、90、120 或不限時,遊戲邏輯仍是每秒 30 步,中間的畫面由補幀產生;選 30 則不補幀。垂直同步可另行設定。同一頁的 **PS2 Graphics** 可開啟 PS2 風格的畫面,**Like the Original PS2** 一次設成原版的樣子(30 幀、不補幀)。`OFF` 版保留原有計時方式。
