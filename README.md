# DS-Emulator

Web-App zum Spielen eigener `.nds`- und `.gba`-Dateien im Browser – auch offline als App auf dem Home-Bildschirm (iPhone: Safari → Teilen → „Zum Home-Bildschirm“).

Es sind keine Spiele enthalten. Spiele bleiben auf dem Gerät. Auch Spielstände bleiben dort, außer du verbindest die App unter „Einstellungen → Spielstand“ selbst mit deiner Dropbox: Dann legt sie Spielstände, Cheats und Spielzeit im eigenen App-Ordner deiner Dropbox ab und gleicht sie zwischen deinen Geräten ab. Die Zugangsdaten dafür liegen nur auf dem Gerät.

## Technik und Lizenz

- Emulation: [DeSmuME](https://github.com/TASEmulators/desmume) (GNU GPL v2, siehe `COPYING.txt`) als WebAssembly-Port von [desmume-wasm](https://github.com/44670/desmume-wasm), eingebettet über [Desmond](https://github.com/js-emulators/desmond)
- GBA-Emulation: [mGBA 0.10.2](https://github.com/mgba-emu/mgba/tree/0.10.2) von Vicki Pfau (Mozilla Public License 2.0), unverändert zu WebAssembly übersetzt. Schnittstelle, Bauanleitung und Lizenztext liegen in [`gba-kern/`](gba-kern)
- Cheat-Sammlung für Pokémon-Spiele (`cheats/`): aus der [libretro-database](https://github.com/libretro/libretro-database), bearbeitet, [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/); Pokémon- und Attackennamen aus [PokéAPI](https://github.com/PokeAPI/pokeapi). Einzelheiten in [`cheats/LIZENZ.txt`](cheats/LIZENZ.txt)
- Eingebaute GBA-Cheats: eigene Umsetzung, Adressen und Datenaufbau nach den Disassemblies von [pret](https://github.com/pret) und [PokeLua](https://github.com/Real96/PokeLua)
- Upscaling: xBR-lv2-Shader von Hyllian (MIT-Lizenz, aus [libretro/glsl-shaders](https://github.com/libretro/glsl-shaders))
- ZIP-Unterstützung: [fflate](https://github.com/101arrowz/fflate) (MIT)
- Schrift: Rubik (SIL Open Font License, über Fontsource)
