#!/bin/sh
# Street Hoops Recomp — reconstruction Linux x86-64 depuis les sources et vos ROMs.
# Usage : ./BUILD-LINUX.sh [DOSSIER_ROMS]   (défaut : ./StreetHoops_roms)
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
U="$ROOT/upstream/neogecomp"
ROMS="${1:-$ROOT/StreetHoops_roms}"
ROMS="$(CDPATH= cd -- "$ROMS" && pwd)"
echo "== Sources : $U"
echo "== ROMs    : $ROMS"
cd "$U"

echo "== 1/5 Traduction statique 68000 (programme + BIOS)"
GAME=strhoop tools/translate68k.sh "$ROMS" "${RUNS68K:-3}" "${FRAMES:-30000}"
echo "== 2/5 Traduction statique Z80 (M1 + SM1)"
GAME=strhoop tools/translatez80.sh "$ROMS" "${RUNSZ80:-2}" "${FRAMES:-30000}"
echo "== 3/5 librashader + shaders RetroArch"
# (le script amont n'accepte pas les espaces dans --remap-path-prefix : on passe par un lien symbolique sans espace)
LINK="${TMPDIR:-/tmp}/street-hoops-neogecomp-build"
ln -sfn "$U" "$LINK"
(cd "$LINK" && tools/librashader.sh)
echo "== 4/5 Configuration CMake"
cmake -S . -B build/strhoop -G Ninja -DGAME=strhoop -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_BUILD_RPATH='$ORIGIN/lib'
echo "== 5/5 Compilation"
ninja -C build/strhoop strhoop neogecomp-headless
echo "OK : $U/build/strhoop/strhoop"
