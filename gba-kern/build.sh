#!/bin/bash
# Baut gba.wasm aus dem mGBA-Quelltext (Ubuntu: clang lld wasi-libc libclang-rt-dev-wasm32 binaryen, "apt-get source mgba")
set -e
cd "$(dirname "$0")"; S=${MGBA_SRC:-mgba}; mkdir -p obj
F="--target=wasm32-wasi -O3 -flto=thin -std=gnu11 -fno-strict-aliasing -DM_CORE_GBA -DMINIMAL_CORE=2 -DDISABLE_THREADING -DMGBA_STANDALONE -D_GNU_SOURCE -DNDEBUG -DHAVE_STRDUP -DHAVE_STRNDUP -DHAVE_STRLCPY -DHAVE_LOCALTIME_R -DHAVE_LOCALE -Iinc -I$S/include -I$S/src -I$S/src/third-party/inih -Wno-everything"
src=(gba_web.c)
for f in bitmap-cache cache-set cheats config core interface log map-cache mem-search rewind serialize sync tile-cache timing; do src+=("$S/src/core/$f.c"); done
for f in audio bios cart/ereader cart/gpio cart/matrix cart/vfame cheats cheats/codebreaker cheats/gameshark cheats/parv3 core dma gba hle-bios input io memory overrides renderers/cache-set renderers/common renderers/software-bg renderers/software-mode0 renderers/software-obj renderers/video-software savedata serialize sharkport sio sio/gbp sio/joybus timer video; do src+=("$S/src/gba/$f.c"); done
src+=("$S/src/gb/audio.c")
for f in arm decoder-arm decoder-thumb decoder isa-arm isa-thumb; do src+=("$S/src/arm/$f.c"); done
for f in circle-buffer configuration crc32 formatting gbk-table hash string table vfs patch patch-fast patch-ips patch-ups vfs/vfs-mem vfs/vfs-fifo; do src+=("$S/src/util/$f.c"); done
src+=("$S/src/third-party/blip_buf/blip_buf.c" mem.c)
o=(); for f in "${src[@]}"; do b=obj/$(echo "$f" | tr '/+' '__').o; o+=("$b"); [ "$b" -nt "$f" ] || clang $F -c "$f" -o "$b" || { echo "FEHLER $f"; exit 1; }; done
clang --target=wasm32-wasi -O3 -flto=thin -mexec-model=reactor -Wl,--initial-memory=100663296 -Wl,--max-memory=100663296 -Wl,-z,stack-size=1048576 -Wl,--strip-all -Wl,--gc-sections "${o[@]}" -o gba.raw.wasm
wasm-opt -O3 gba.raw.wasm -o gba.wasm; ls -l gba.wasm
