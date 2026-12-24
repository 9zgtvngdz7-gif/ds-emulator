# GBA-Kern

`gba.wasm` ist [mGBA 0.10.2](https://github.com/mgba-emu/mgba/tree/0.10.2) (Quelltext aus dem Ubuntu-Paket `mgba 0.10.2+dfsg`, unverändert) mit der kleinen Schnittstelle `gba_web.c`, ohne Threads und ohne Dateizugriff. mGBA und diese Dateien stehen unter der [Mozilla Public License 2.0](LICENSE-mGBA.txt).

Bauen unter Ubuntu 24.04:

```bash
sudo apt-get install clang lld wasi-libc libclang-rt-dev-wasm32 binaryen dpkg-dev
apt-get source mgba            # deb-src-Quellen müssen aktiv sein
MGBA_SRC=mgba-0.10.2+dfsg bash build.sh
```
