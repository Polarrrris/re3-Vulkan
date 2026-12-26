# PS2 graphics

Options > Graphics Setup > **PS2 Graphics**, with the Vulkan renderer. Off by
default; kept in `re3.ini` under `[PS2]`. The picture itself is librw-vulkan's
PS2 mode, which reVC uses too.

| row | what it does |
|---|---|
| PS2 Graphics | draws the game at the console's size and puts it on the screen as its video output did |
| Like the Original PS2 | sets all rows as the console had them, Frame Rate 30 (nothing drawn in between) and the trails too |
| Frame Rate | the same row as in Graphics Setup |
| Resolution | 640x448, twice that, or the screen's |
| Screen Shape | 4:3 or the full screen |
| TV Softening | blends neighbouring lines, as the console did against flicker |
| Scaling | smooth or sharp |
| 16 Bit Colours | a dithered 16-bit frame buffer |
| PS2 Alpha Test | the console's order of alpha and depth tests |
| Sharp HUD | the HUD in the screen's resolution, over the finished picture |
| PS2 Sprite Shapes | lights and other sprites as wide as the original made them |
| PS2 Car Reflections | the console's reflections on cars; works without the others |

Not done: nothing here was measured on GTA III's PS2 version. The HUD's
places and the colour filter's exact steps are still PC's.

## The data of the PS2 version

`ps2import DISC.iso NEW_FOLDER` makes a game folder from the American disc
(SLUS-20062), without files of the PC version. re3 reads the disc's models,
textures, collisions, maps, cutscenes and music as they are; `main.scm` is the
same file as on the PC. The tool changes what differs:

- Sounds: 61 banks of ADPCM become `sfx.sdt`/`sfx.raw` in the PC's order (one
  sound, the pager, has another place), mission speech becomes `.wav` files.
  The game plays many sounds at fixed speeds made for the PC's sample rates, so
  sounds with a lower rate on the disc are converted to those.
- `ped.ifp` lacks walking sideways and backwards; they are made from walking
  forwards. The seven `FPS_` movements are listed by the game but never played.
- 134 models get the drawing flags of the PC version. The console doesn't write
  depth where a texture is nearly clear; the PC marks such models instead. Without
  the marks the shadows of trees hid the grass, and the sky or black was seen there.
- `gta3.dat` is split, as re3 loads `default.dat` first.
- The small font has a few signs of the console where the PC has `/ [ ; = # *`.
- The menu's textures, the texts and `particle.cfg` are re3's own.
