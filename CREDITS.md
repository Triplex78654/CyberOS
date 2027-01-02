# Credits

The code in this repository is under the [MIT licence](LICENSE). **The pictures are not.** Each one keeps the licence listed here.

## Wallpapers

Each name below is the file name used in `bureau/fonds/`, `bureau/vie/` and `moteur/scenes/`.

| Name | Author | Source | Licence | Changes made |
|---|---|---|---|---|
| `ecarlate` | axo1otl | [Scarlet Tree, KDE Plasma wallpapers](https://github.com/KDE/plasma-workspace-wallpapers/tree/master/ScarletTree) | [CC BY-SA 4.0](licences/CC-BY-SA-4.0.txt) ([metadata](https://github.com/KDE/plasma-workspace-wallpapers/blob/master/ScarletTree/metadata.json)) | Dark version, resized |
| `etoiles` | Rihan | [Aurora Wallpaper 2](https://github.com/ublue-os/artwork/tree/main/wallpapers/aurora/aurora-wallpaper-2) | CC BY-SA, no version stated ([metadata](https://github.com/ublue-os/artwork/blob/main/wallpapers/aurora/aurora-wallpaper-2/metadata.json)) | Resized, sky layer made from it |
| `rouge` | Jacob Schnurr | [Bluefin 09, day](https://github.com/ublue-os/artwork/blob/main/wallpapers/bluefin/images/09-bluefin-day.jxl) | [Apache 2.0](licences/Apache-2.0.txt) | Resized |
| `foret` | Jacob Schnurr | [Bluefin 04, day](https://github.com/ublue-os/artwork/blob/main/wallpapers/bluefin/images/04-bluefin-day.jxl) | [Apache 2.0](licences/Apache-2.0.txt) | Resized |
| `lune` | Jacob Schnurr | [Bluefin 07, night](https://github.com/ublue-os/artwork/blob/main/wallpapers/bluefin/images/07-bluefin-night.jxl) | [Apache 2.0](licences/Apache-2.0.txt) | Resized, sky layer made from it |
| `gare` | Uncle Mugen (mugenjohncel) | [station, night](https://github.com/Iwanttohavegoodsleep/kotatsu-talk/blob/main/web/scenes/station-night-1.webp) | [Author's free terms](licences/Uncle-Mugen-terms.txt) | Upscaled, sky layer made from it |
| `rue` | Uncle Mugen (mugenjohncel) | [street, night](https://github.com/Iwanttohavegoodsleep/kotatsu-talk/blob/main/web/scenes/street-night-1.webp) | [Author's free terms](licences/Uncle-Mugen-terms.txt) | Upscaled, sky layer made from it |
| `plage` | Uncle Mugen (mugenjohncel) | [beach, night](https://github.com/Iwanttohavegoodsleep/kotatsu-talk/blob/main/web/scenes/beach-night-2.webp) | [Author's free terms](licences/Uncle-Mugen-terms.txt) | Upscaled, sky layer made from it |
| `bus` | Uncle Mugen (mugenjohncel) | [bus stop, night](https://github.com/Iwanttohavegoodsleep/kotatsu-talk/blob/main/web/scenes/bus-stop-night-1.webp) | [Author's free terms](licences/Uncle-Mugen-terms.txt) | Upscaled |
| `braise` | Uncle Mugen (mugenjohncel) | [street, evening](https://github.com/Iwanttohavegoodsleep/kotatsu-talk/blob/main/web/scenes/street-evening-2.webp) | [Author's free terms](licences/Uncle-Mugen-terms.txt) | Cropped, upscaled, sky layer made from it |
| `cerisiers` | Uncle Mugen (mugenjohncel) | [park](https://github.com/Iwanttohavegoodsleep/kotatsu-talk/blob/main/web/scenes/park.webp) | [Author's free terms](licences/Uncle-Mugen-terms.txt) | Upscaled, sky layer made from it |

Further changes:

- All wallpapers: converted to WebP or JPEG, with smaller thumbnails. Motion masks (`-m.webp`, `zones.png`) mark the areas that move.
- "Sky layer" (`-c.webp`, `ciel.jpg`): the sky with the foreground removed, so that it can slide.
- "Upscaled": from 1600 px wide (1500 px for `braise`) with [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN) (anime model). The result is held close to the original so that the model sharpens edges and does not invent details.
- The Uncle Mugen pictures come from the [Lemma Soft forum thread](https://lemmasoft.renai.us/forums/viewtopic.php?t=17302). The files linked above are the copies used here.

### Share-alike

`ecarlate` and `etoiles` stay under CC BY-SA, **including our modified versions**: resized files, masks and sky layers. The pictures in `docs/` that show them are shared under CC BY-SA 4.0. Changes made to the originals are listed above. The authors do not endorse this project.

## Fonts, icons and the Moon

| Where | Author | Licence | Changes made |
|---|---|---|---|
| `moteur/polices/` | [Host Grotesk](https://github.com/Element-Type/HostGrotesk), The Host Grotesk Project Authors | [SIL Open Font License 1.1](moteur/polices/OFL.txt) | Latin part only, converted to TrueType, names corrected |
| `moteur/src/traits.h`, `moteur/icones/` | [Phosphor Icons](https://github.com/phosphor-icons/core) | [MIT](licences/Phosphor-MIT.txt) | Shapes converted to curves; the round icons add a coloured background |
| `moteur/images/lune.jpg` | NASA, file from [CesiumJS](https://github.com/CesiumGS/cesium) (`moonSmall.jpg`) | [Apache 2.0](licences/Apache-2.0.txt) for the CesiumJS copy | None; the engine lights it with the real phase of the day |

The sleeping cat on the bar is an original drawing of this project.

The mockup asks Google Fonts for [M PLUS Rounded 1c](https://github.com/google/fonts/tree/main/ofl/mplusrounded1c) (Coji Morishita and the M+ Fonts Project, SIL Open Font License 1.1). That font file is not included in this repository.

## Software used, not included

| Software | Author | Licence | Used for |
|---|---|---|---|
| [DeskGlaze](https://github.com/perfree/deskglaze) | perfree | [MIT](https://github.com/perfree/deskglaze/blob/main/LICENSE) | Hosts the music widget |
| [Win11Debloat](https://github.com/Raphire/Win11Debloat) | Raphire | [MIT](https://github.com/Raphire/Win11Debloat/blob/master/LICENSE) | Reads the cleanup profile |
| [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN) | Xintao Wang | [BSD 3-Clause](https://github.com/xinntao/Real-ESRGAN/blob/master/LICENSE) | Upscaling |
| [ONNX Runtime](https://github.com/microsoft/onnxruntime) | Microsoft | MIT | Running the upscaling model |
| [OpenCV](https://github.com/opencv/opencv) | OpenCV team | Apache 2.0 | Image processing |
| [Pillow](https://github.com/python-pillow/Pillow) | Jeffrey A. Clark and contributors | MIT-CMU | Image processing |
| [glslang](https://github.com/KhronosGroup/glslang) | Khronos Group and contributors | [Several permissive licences](https://github.com/KhronosGroup/glslang/blob/main/LICENSE.txt) | Converting shaders |
| [SPIRV-Cross](https://github.com/KhronosGroup/SPIRV-Cross) | Khronos Group and contributors | [Apache 2.0](https://github.com/KhronosGroup/SPIRV-Cross/blob/main/LICENSE) | Converting shaders |
| [MinGW-w64](https://github.com/mingw-w64/mingw-w64) | MinGW-w64 project | [Notices](licences/MinGW-w64-runtime.txt) | Building the engine |
| [Playwright](https://github.com/microsoft/playwright) | Microsoft | Apache 2.0 | Automated checks and screenshots |

A built copy of the engine (`cyberos_fond.exe`) contains parts of the MinGW-w64 runtime. Keep [their notices](licences/MinGW-w64-runtime.txt) with it.

If lyrics search is turned on (it is off by default), the music widgets ask [lrclib.net](https://lrclib.net).
