# re3-Vulkan

re3 (GTA III, reverse engineered) for Linux with a Vulkan renderer, smooth high refresh rates and an optional PlayStation 2 look. This repository has the **complete source**, including the history of the project it is based on.

- **Vulkan** through [librw-vulkan](https://github.com/Polarrrris/librw-vulkan)
- **30 Hz gameplay with independent rendering**: the game logic keeps its original rate, while the camera, characters, vehicles and moving parts are interpolated up to the refresh rate of the screen
- **PS2 graphics** as an option, with a menu page for every part of it
- **ps2import**: plays from your disc of the **PS2 version**, no PC version needed

The models, maps and sounds of the game aren't included, nor its executable. `gamefiles/` holds the additions of the re3 project, among them its versions of the texts, a mission script and a few textures, which are based on those of the game. You need your own copy of the original GTA III for PC or PlayStation 2, not the Definitive Edition.

**Looking for the R36S / PortMaster package?** Use the [re3-PortMaster releases](https://github.com/Polarrrris/re3-PortMaster/releases).

[繁體中文說明](#繁體中文說明)

## Build on Linux

You need Bash, Git, CMake, Ninja, a C/C++ toolchain, pkg-config and development files for SDL2, OpenAL, mpg123, Vulkan, glslang and SPIRV-Tools. Running the game needs a Vulkan driver. The script doesn't install packages or touch any game folder.

```bash
git clone https://github.com/Polarrrris/re3-Vulkan.git
cd re3-Vulkan
./build.sh
```

This gets librw, builds `build/src/re3` and `build/ps2import`, and runs the timing tests, which need no game files or display. `./build.sh OTHER_DIRECTORY OFF` builds with the original frame timing instead. Set `JOBS` to choose the number of parallel jobs.

## Run

### With the PS2 version

Make an image (`.iso`) of your disc, then:

```bash
./build/ps2import "GTA III.iso" ~/Games/gta3-ps2
cp build/src/re3 ~/Games/gta3-ps2/
cd ~/Games/gta3-ps2 && ./re3
```

The folder must be new and needs about 1.2 GB. The disc image is only read. No files of the PC version are needed. PS2 Graphics is switched on in the new folder; for 30 frames a second and the trails too, choose **Like the Original PS2** in the menu.

- Only the American version (SLUS-20062) was tested. Discs with a different arrangement of sounds are refused.
- Models, textures, maps, missions, radio, speech and cutscenes are those of the PS2 version. Sounds are converted to the form the game needs.
- The menu's pictures and the texts are re3's. Walking sideways and backwards, which only the PC version has, is derived from walking forwards and looks simpler. The movies at the start aren't played.
- Don't exchange saves with the PC version, this wasn't tested.

### With the PC version

1. Make a separate working copy of your game directory. Keep your existing installation, settings and saves backed up.
2. Merge the **contents** of `gamefiles/` into that copy, put the built `re3` in its root and run `./re3` from there.
3. In the `ON` build, choose the **Frame Rate** in Options > Graphics Setup: 40, 60, 90, 120 or no limit draws interpolated frames between the 30 steps of the game, 30 draws the steps alone. VSync is independent. Menus, pause, cutscenes and replay use the original update path.

### Options

**PS2 Alpha Test**, in Graphics Setup, is on: it keeps the soft edges of plants and tree shadows from hiding what is behind them (blue or black outlines). It draws such models twice.

**PS2 Graphics**, in Graphics Setup, draws the game as the PlayStation 2 put it on the screen: 640x448, 4:3, TV softening, the console's alpha test and more, each with its own row. **Like the Original PS2** sets them all, with 30 frames a second and the trails. It is a simple version and wasn't measured against the original; the places of the HUD are the PC version's. It works with the data of either version.

Interpolation adds up to one simulation tick of visual latency. Set `RE3_NO_PLAYER_INTERPOLATION=1` to turn it off for the player only.

## Origin and credits

The source is based on [nosro1/re3, `sdl2`](https://github.com/nosro1/re3/tree/ead2747eadbbdbf0e134eea6679364153dd6c4b8) at `ead2747`, the SDL2 version of re3 by aap, erorcun, Fire_Head, Nick007J, Serge, shfil and other contributors. Their commits are part of the history here, and [their README](docs/README-re3.md) has more about the game's options. librw is by aap and contributors, see [its license](https://github.com/Polarrrris/librw-vulkan/blob/vulkan/LICENSE).

Up to `02be7227` this repository only had a patch for that source.

The notice of the re3/reVC authors applies here too:

> We don't feel like we're in a position to give this code a license.\
> The code should only be used for educational, documentation and modding purposes.\
> We do not encourage piracy or commercial use.\
> Please keep derivate work open source and give proper credit.

This project is unofficial, isn't connected to Rockstar Games or Take-Two, and gives no rights to the original game.

## 繁體中文說明

這是 re3（GTA III 逆向工程版）的完整原始碼，使用 Vulkan 繪圖，支援高更新率，並可選用 PS2 版的畫面風格。這裡不含遊戲的模型、地圖、聲音與執行檔；`gamefiles/` 是 re3 專案原有的附加檔案，其中的文字、一份任務腳本與少數貼圖是以原版遊戲為基礎修改的。請自備原版遊戲（PC 版或 PS2 版皆可，不是最終版三部曲）。

**建置**：備妥上面列出的開發套件後執行 `./build.sh`，完成後會有 `build/src/re3`（遊戲）與 `build/ps2import`（匯入工具）。

**只有 PS2 版也能玩**:把自己的光碟做成 `.iso`,執行

```bash
./build/ps2import "GTA III.iso" ~/Games/gta3-ps2
cp build/src/re3 ~/Games/gta3-ps2/
cd ~/Games/gta3-ps2 && ./re3
```

- 目標必須是新資料夾,約需 1.2 GB;光碟映像只會被讀取,不需要 PC 版的檔案。
- 只測試過美版(SLUS-20062)。
- 模型、貼圖、地圖、任務、電台、語音和過場都來自 PS2 版;選單圖片與文字是 re3 自己的,側走和倒走的動作由工具產生,較為簡單。不播放開頭影片。
- 請勿與 PC 版互換存檔,這點沒有測試過。

**使用 PC 版**:

複製一份遊戲資料夾，把 `gamefiles/` 的內容合併進去，再放入 `build/src/re3` 執行。`ON` 版在 Options > Graphics Setup 的 **Frame Rate** 選擇幀率:選 40、60、90、120 或不限時,遊戲邏輯仍是每秒 30 步,中間的畫面由補幀產生;選 30 則不補幀。垂直同步可另行設定。同一頁的 **PS2 Graphics** 可開啟 PS2 風格的畫面,**Like the Original PS2** 一次設成原版的樣子(30 幀、不補幀)。`OFF` 版保留原有計時方式。
