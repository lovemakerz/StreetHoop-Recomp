#!/bin/sh
# Street Hoops Recomp — compilation Windows x64 depuis Linux (cross-compilation) et vos ROMs.
# Usage : ./BUILD-WINDOWS.sh [DOSSIER_ROMS]   (défaut : ./StreetHoops_roms)
#
# Outils téléchargés localement dans upstream/neogecomp/build/deps (aucune installation système) :
#   llvm-mingw 20261104 UCRT, SDL3 3.4.16 MinGW, zlib 1.3.1, librashader 0.12.1 (Rust local + cible
#   x86_64-pc-windows-gnullvm), traductions 68000/Z80 de work/strhoop.
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
U="$ROOT/upstream/neogecomp"
DEPS="$U/build/deps"
ROMS="${1:-$ROOT/StreetHoops_roms}"
ROMS="$(CDPATH= cd -- "$ROMS" && pwd)"
LLVM="$DEPS/llvm-mingw-20261104-ucrt-x86_64"
SDL="$DEPS/SDL3-mingw-3.4.16/x86_64-w64-mingw32"
ZOUT="$DEPS/zlib-mingw"
OUT="$ROOT/release/StreetHoopsRecomp-windows-x64"
mkdir -p "$DEPS" "$U/build" "$U/work/strhoop"
cd "$U"

if [ ! -f work/strhoop/gen/native_000.cpp ]; then
    echo "== Traduction statique 68000/Z80 depuis vos ROMs"
    GAME=strhoop tools/translate68k.sh "$ROMS" 3 30000
    GAME=strhoop tools/translatez80.sh "$ROMS" 2 30000
fi

echo "== 1/5 llvm-mingw + SDL3 MinGW + zlib"
if [ ! -x "$LLVM/bin/x86_64-w64-mingw32-clang" ]; then
    n="llvm-mingw-20261104-ucrt-ubuntu-22.04-x86_64"
    curl -fsSL -o "$DEPS/$n.tar.xz" \
        "https://github.com/mstorsjo/llvm-mingw/releases/download/20261104/$n.tar.xz"
    echo "919380403de87dca3c581c2053230cd298af5e891286628ba0613b7fed370926  $DEPS/$n.tar.xz" | sha256sum -c -
    python3 -c 'import sys,tarfile; tarfile.open(sys.argv[1]).extractall(sys.argv[2], filter="data")' "$DEPS/$n.tar.xz" "$DEPS"
    mv "$DEPS/$n" "$LLVM"
fi
if [ ! -d "$SDL" ]; then
    curl -fsSL -o "$DEPS/sdl3-mingw.tar.gz" \
        "https://github.com/libsdl-org/SDL/releases/download/release-3.4.16/SDL3-devel-3.4.16-mingw.tar.gz"
    echo "c7ef65bd72eabac6e5b535411dbd8d5824d0aab24fd62ff8812666b336f18a9c  $DEPS/sdl3-mingw.tar.gz" | sha256sum -c -
    mkdir -p "$DEPS/SDL3-mingw-3.4.16"
    tar -xzf "$DEPS/sdl3-mingw.tar.gz" -C "$DEPS/SDL3-mingw-3.4.16" --strip-components=1
fi
if [ ! -f "$ZOUT/lib/libz.a" ]; then
    [ -d "$DEPS/zlib-1.3.1" ] || { curl -fsSL -o "$DEPS/zlib-1.3.1.tar.gz" \
        "https://github.com/madler/zlib/archive/refs/tags/v1.3.1.tar.gz"; tar -xzf "$DEPS/zlib-1.3.1.tar.gz" -C "$DEPS"; }
    mkdir -p "$ZOUT/include" "$ZOUT/lib" "$DEPS/zlib-1.3.1/obj-win"
    (cd "$DEPS/zlib-1.3.1" &&
        for f in adler32 compress crc32 deflate gzclose gzlib gzread gzwrite infback inffast inflate inftrees trees uncompr zutil; do
            "$LLVM/bin/x86_64-w64-mingw32-clang" -O2 -I. -c "$f.c" -o "obj-win/$f.o"
        done &&
        "$LLVM/bin/x86_64-w64-mingw32-ar" rcs "$ZOUT/lib/libz.a" obj-win/*.o &&
        cp zlib.h zconf.h "$ZOUT/include/")
fi

echo "== 2/5 librashader.dll (Rust local, cible x86_64-pc-windows-gnullvm)"
export RUSTUP_HOME="${TMPDIR:-/tmp}/street-hoops-rustup" CARGO_HOME="${TMPDIR:-/tmp}/street-hoops-cargo"
mkdir -p "$RUSTUP_HOME" "$CARGO_HOME"
if [ ! -x "$CARGO_HOME/bin/rustup" ]; then
    curl -fsSL -o "$CARGO_HOME/rustup-init" "https://static.rust-lang.org/rustup/dist/x86_64-unknown-linux-gnu/rustup-init"
    echo "dd881cd289f588cae10e098b675fe77e2dc66cba7246a2ef2381f33a0f363c13  $CARGO_HOME/rustup-init" | sha256sum -c -
    chmod +x "$CARGO_HOME/rustup-init"
    "$CARGO_HOME/rustup-init" -y --no-modify-path --profile minimal --default-toolchain 1.100.1 >/dev/null
fi
export PATH="$LLVM/bin:$CARGO_HOME/bin:$PATH"
"$CARGO_HOME/bin/rustup" target add x86_64-pc-windows-gnullvm >/dev/null 2>&1 || true
LIBRA="$DEPS/librashader-windows-x64"
if [ ! -f "$LIBRA/librashader.dll" ]; then
    [ -f "$DEPS/librashader-0.12.1.tar.gz" ] || curl -fsSL -o "$DEPS/librashader-0.12.1.tar.gz" \
        "https://github.com/SnowflakePowered/librashader/archive/refs/tags/librashader-v0.12.1.tar.gz"
    echo "dfa1098ac5bda745bf0e0fc4797b0af441baaaae4b3c7f2982503d468cec9548  $DEPS/librashader-0.12.1.tar.gz" | sha256sum -c -
    [ -d "$DEPS/librashader-librashader-v0.12.1" ] || tar -xzf "$DEPS/librashader-0.12.1.tar.gz" -C "$DEPS"
    SRC="$DEPS/librashader-librashader-v0.12.1"
    (cd "$SRC" &&
        CC_x86_64_pc_windows_gnullvm=x86_64-w64-mingw32-clang \
        CXX_x86_64_pc_windows_gnullvm=x86_64-w64-mingw32-clang++ \
        AR_x86_64_pc_windows_gnullvm=llvm-ar CXXSTDLIB= \
        CARGO_TARGET_X86_64_PC_WINDOWS_GNULLVM_LINKER=x86_64-w64-mingw32-clang++ \
        RUSTFLAGS="-C link-arg=-static" \
        cargo build --release --locked -p librashader-capi --lib --no-default-features --features runtime-opengl \
            --target x86_64-pc-windows-gnullvm)
    mkdir -p "$LIBRA"
    cp "$SRC/target/x86_64-pc-windows-gnullvm/release/librashader_capi.dll" "$LIBRA/librashader.dll"
    cp "$SRC/LICENSE.md" "$LIBRA/librashader-LICENSE.md"
    cp "$SRC/LICENSE-GPL.md" "$LIBRA/librashader-LICENSE-GPL.md"
fi
if [ ! -d "$LIBRA/shaders" ]; then
    [ -d "$DEPS/slang-shaders-2b0530bac0e8083d9d643c194929dc0a6b69bd35" ] || {
        curl -fsSL -o "$DEPS/slang-shaders.tar.gz" \
            "https://github.com/libretro/slang-shaders/archive/2b0530bac0e8083d9d643c194929dc0a6b69bd35.tar.gz";
        echo "97427ee7a2b61257f2419314684ae5694ae68b645bae34d820c05254bb14551c  $DEPS/slang-shaders.tar.gz" | sha256sum -c -;
        tar -xzf "$DEPS/slang-shaders.tar.gz" -C "$DEPS";
    }
    python3 "$U/tools/shaders.py" "$DEPS/slang-shaders-2b0530bac0e8083d9d643c194929dc0a6b69bd35" "$LIBRA/shaders" >/dev/null
fi

echo "== 3/5 Configuration CMake Windows x64"
export LLVM_MINGW="$LLVM"
FETCH=""
[ -d build/strhoop/_deps/faac-src ] && FETCH="$FETCH -DFETCHCONTENT_SOURCE_DIR_FAAC=$U/build/strhoop/_deps/faac-src"
[ -d build/strhoop/_deps/libchdr-src ] && FETCH="$FETCH -DFETCHCONTENT_SOURCE_DIR_LIBCHDR=$U/build/strhoop/_deps/libchdr-src"
[ -d build/strhoop/_deps/libogg-src ] && FETCH="$FETCH -DFETCHCONTENT_SOURCE_DIR_LIBOGG=$U/build/strhoop/_deps/libogg-src"
[ -d build/strhoop/_deps/libvorbis-src ] && FETCH="$FETCH -DFETCHCONTENT_SOURCE_DIR_LIBVORBIS=$U/build/strhoop/_deps/libvorbis-src"
[ -d build/strhoop/_deps/libarchive-src ] && FETCH="$FETCH -DFETCHCONTENT_SOURCE_DIR_LIBARCHIVE=$U/build/strhoop/_deps/libarchive-src"
cmake -S "$U" -B "$U/build/win-strhoop" -G Ninja -DCMAKE_BUILD_TYPE=Release -DGAME=strhoop -DWORK_DIR="$U/work" \
    -DCMAKE_TOOLCHAIN_FILE="$U/tools/release/mingw-w64-clang.cmake" -DCMAKE_PREFIX_PATH="$SDL" \
    -DZLIB_INCLUDE_DIR="$ZOUT/include" -DZLIB_LIBRARY="$ZOUT/lib/libz.a" -DCMAKE_EXE_LINKER_FLAGS="-static" $FETCH

echo "== 4/5 Compilation"
ninja -C "$U/build/win-strhoop" game neogecomp-headless

echo "== 5/5 Paquet portable Windows"
mkdir -p "$OUT/LICENSES" "$OUT/DOCS" "$OUT/roms"
cp "$U/build/win-strhoop/strhoop.exe" "$OUT/StreetHoopsRecomp.exe"
cp "$SDL/bin/SDL3.dll" "$OUT/"
cp "$LIBRA/librashader.dll" "$OUT/"
cp "$LLVM/x86_64-w64-mingw32/bin/libc++.dll" "$LLVM/x86_64-w64-mingw32/bin/libunwind.dll" "$OUT/"
rm -rf "$OUT/shaders" && cp -a "$LIBRA/shaders" "$OUT/"
cp "$ROOT/README.md" "$ROOT/CHANGELOG.md" "$ROOT/TEST_REPORT.md" "$ROOT/PROJECT_STATUS.md" "$ROOT/THIRD_PARTY.md" "$OUT/DOCS/"
cp "$ROOT/BUILD-LINUX.sh" "$OUT/DOCS/BUILD-LINUX.sh.txt"
cp "$ROOT/BUILD-WINDOWS.sh" "$OUT/DOCS/BUILD-WINDOWS.sh.txt"
cp "$DEPS/SDL3-mingw-3.4.16/LICENSE.txt" "$OUT/LICENSES/SDL3.txt"
cp "$DEPS/zlib-1.3.1/LICENSE" "$OUT/LICENSES/zlib.txt"
cp "$LLVM/LICENSE.TXT" "$OUT/LICENSES/LLVM-runtime.txt"
cp "$LLVM/x86_64-w64-mingw32/share/mingw32/COPYING.MinGW-w64-runtime.txt" "$OUT/LICENSES/MinGW-w64-runtime.txt"
cp "$LLVM/x86_64-w64-mingw32/share/mingw32/COPYING.winpthreads.txt" "$OUT/LICENSES/winpthreads.txt"
cp "$LIBRA/librashader-LICENSE.md" "$LIBRA/librashader-LICENSE-GPL.md" "$OUT/LICENSES/"
if [ -d "$ROOT/LICENSES" ]; then
    cp "$ROOT/LICENSES/"* "$OUT/LICENSES/"
elif [ -d "$ROOT/release/StreetHoopsRecomp-linux-x64/LICENSES" ]; then
    cp "$ROOT/release/StreetHoopsRecomp-linux-x64/LICENSES/"* "$OUT/LICENSES/"
fi
if [ -f "$ROOT/roms/LISEZ-MOI.txt" ]; then
    cp "$ROOT/roms/LISEZ-MOI.txt" "$OUT/roms/"
elif [ -f "$ROOT/release/StreetHoopsRecomp-linux-x64/roms/LISEZ-MOI.txt" ]; then
    cp "$ROOT/release/StreetHoopsRecomp-linux-x64/roms/LISEZ-MOI.txt" "$OUT/roms/"
fi
echo "OK : $OUT/StreetHoopsRecomp.exe"
