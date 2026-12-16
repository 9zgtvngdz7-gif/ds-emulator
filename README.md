# DS-Emulator

Web-App zum Spielen eigener `.nds`-Dateien im Browser – auch offline als App auf dem Home-Bildschirm (iPhone: Safari → Teilen → „Zum Home-Bildschirm“).

Es sind keine Spiele enthalten. Spiele und Spielstände bleiben auf dem Gerät und werden nirgends hochgeladen.

## Technik und Lizenz

- Emulation: [DeSmuME](https://github.com/TASEmulators/desmume) (GNU GPL v2, siehe `COPYING.txt`) als WebAssembly-Port von [desmume-wasm](https://github.com/44670/desmume-wasm), eingebettet über [Desmond](https://github.com/js-emulators/desmond)
- Upscaling: xBR-lv2-Shader von Hyllian (MIT-Lizenz, aus [libretro/glsl-shaders](https://github.com/libretro/glsl-shaders))
- ZIP-Unterstützung: [fflate](https://github.com/101arrowz/fflate) (MIT)
- Schrift: Rubik (SIL Open Font License, über Fontsource)
