<div align="center">

# StreetHoop Recomp

**Native PC recompilation of *Street Hoop / Street Slam / Dunk Dream* (Data East, Neo Geo MVS, 1994)**

![Version](https://img.shields.io/badge/version-v0.2.4-blue)
![Platforms](https://img.shields.io/badge/platforms-Linux%20x86--64%20%7C%20Windows%20x64-lightgrey)
![License](https://img.shields.io/badge/license-GPL--3.0--only-green)
![Recomp by LoVeMaKeRz](https://img.shields.io/badge/Recomp%20by-LoVeMaKeRz-e11d48)
![AI assisted](https://img.shields.io/badge/development-AI--assisted-8b5cf6)

<a href="screenshots/street-hoops-recomp.jpg">
  <img src="screenshots/street-hoops-recomp.jpg" alt="Street Hoops Recomp — 16:9 gameplay, France vs England" width="100%">
</a>

*StreetHoop Recomp running in true 16:9 — France vs England.*

**Recomp by LoVeMaKeRz** · Developed with AI assistance · Développé avec l’aide de l’IA

[English](#english) · [Français](#français) · [Downloads / Téléchargements](#downloads--téléchargements)

</div>

---

## Downloads / Téléchargements

> **No ROMs or BIOS are included / Aucune ROM ni BIOS n’est inclus.**

| Platform | Build | Launch |
|---|---|---|
| **Linux x86-64** | [⬇ StreetHoopsRecomp-linux-x64.zip](https://github.com/lovemakerz/StreetHoop-Recomp/releases/download/v0.2.4/StreetHoopsRecomp-linux-x64.zip) | `./LANCER.sh` or `./StreetHoopsRecomp` |
| **Windows x64** | [⬇ StreetHoopsRecomp-windows-x64.zip](https://github.com/lovemakerz/StreetHoop-Recomp/releases/download/v0.2.4/StreetHoopsRecomp-windows-x64.zip) | `StreetHoopsRecomp.exe` or `LANCER.bat` |

- All releases: [GitHub Releases](https://github.com/lovemakerz/StreetHoop-Recomp/releases)
- Checksums: [`SHA256SUMS.txt`](SHA256SUMS.txt)
- You must provide your own legally obtained MAME sets: `strhoop.zip` and `neogeo.zip` (place them in `roms/`).

---

## English

### About

**StreetHoop Recomp** is a native PC port of Data East’s Neo Geo basketball game *Street Hoop* (also known as *Street Slam* in North America and *Dunk Dream* in Japan). The game’s own 68000 and Z80 code is statically recompiled to C++ with [Neogecomp](https://github.com/tmcleroy/neogecomp); the Neo Geo hardware (LSPC2 video, YM2610 sound via ymfm, inputs, timers, saves) is modelled natively by the port. It is not a ROM-running emulator frontend.

This project is unofficial and not affiliated with or endorsed by Data East or SNK. **Recomp by LoVeMaKeRz**, developed with AI assistance.

### Features (v0.2.4)

- **True 16:9 widescreen**: the original 64-column (1024 px) court panorama is used with a wider 406×224 view, camera bounds, margin sprites, centred overlays and HUD anchored to the corners/centre. Menus and non-match screens stay in 4:3, centred.
- **“Dev preference” profile by default on first launch**: native ×1 resolution (406×224), crisp whole pixels, shader Off, VSync On. Other profiles: **4:3 Original Style** and **Custom**.
- **No internal HD upscaling / HD presets**: the former ×2/×3/×4 internal resolution and 16:9/4:3 HD presets were removed in v0.2.3. The game renders at its native resolution.
- **CRT and retro shaders** through librashader: CRT Guest Advanced, CRT Guest Advanced HD, CRT Lottes, CRT EasyMode, CRT Royale, CRT Geom, Scanlines, xBRZ, ScaleFX, custom presets; shader can be disabled.
- **Clean 16:9 overlays and HUD**: team names at the corners, centred score and timer, full SUPER SHOT gauges with animated flames at the corners, LEVEL/CREDIT line centred, big score and `3 POINT` banners without stale-tile stripes. **v0.2.4**: screen-fixed overlays stay centred when the busy VBlank skips or delays the sprite upload/relocation (flaming 3-point super shots no longer make the big score jump or flicker).
- **White-flash fixes**: pass receptions no longer show white strips on the sides; super dunk / super shot white flashes cover the whole 16:9 picture; court-entry dissolve spans the full width.
- **Exact emulation timing**: widescreen presentation keeps game RAM identical to 4:3 (verified on 23,120 auto frames at 0-byte difference, including super shots/dunks).
- **French/English interface**, automatic language detection, startup hint and “Recompiled by LoVeMaKeRz” credit.
- **Gamepad and keyboard**: SDL3 GameController (Steam Controller, Xbox, DualShock/DualSense, generic pads), hot-plug, 2 players, remapping.
- **Extras**: save states, rewind, match replays, hit boxes, training aids, custom soundtracks and more.
- **Portable**: no installer; `settings.ini` and `saves/` are created beside the executable. ROMs and BIOS are not included.

### Requirements

- **Linux x86-64**: Vulkan driver; OpenGL 3.3 for shaders. SDL3, libmd and zlib are bundled in `lib/`.
- **Windows 10/11 x64**: Vulkan driver; OpenGL 3.3 for shaders. `SDL3.dll`, `librashader.dll`, `libc++.dll` and `libunwind.dll` are included.
- Your own `strhoop.zip` (MAME set `strhoop`) and `neogeo.zip` (MVS/AES BIOS containing `sp-s2.sp1`, `sfix.sfix`, `sm1.sm1`, `000-lo.lo`).

### Run — Linux

```bash
unzip StreetHoopsRecomp-linux-x64.zip
cd StreetHoopsRecomp-linux-x64
cp /path/to/strhoop.zip /path/to/neogeo.zip roms/
./LANCER.sh                  # or ./StreetHoopsRecomp
# optional: ./StreetHoopsRecomp --windowed --window-size 1280x720
```

### Run — Windows

1. Extract `StreetHoopsRecomp-windows-x64.zip`.
2. Copy your `strhoop.zip` and `neogeo.zip` into the `roms\` folder.
3. Run `StreetHoopsRecomp.exe` (or `LANCER.bat`). If SmartScreen warns about an unsigned program, choose **More info → Run anyway**.

### Default profile and menu

- First launch: fullscreen **Dev preference** (16:9, crisp pixels, no shader).
- `Esc`, or `Start + Select` on a gamepad, opens the in-game menu: **Display → Graphic preset** (`Dev preference`, `4:3 Original Style`, `Custom`), shader, scaling, controls, sound, VSync, saves, replays, training, etc.
- Old `settings.ini` files from earlier versions are migrated automatically: old 16:9/HD presets map to `Dev preference`, old 4:3/HD presets to `4:3 Original Style`, `Custom` is kept.

### Build from source

The complete modified Neogecomp source tree is in [`upstream/neogecomp/`](upstream/neogecomp/). No translated code, ROMs or BIOS are stored in this repository; they are generated locally from your own ROMs.

```bash
./BUILD-LINUX.sh /path/to/roms
./BUILD-WINDOWS.sh /path/to/roms
```

See [`BUILD-LINUX.sh`](BUILD-LINUX.sh), [`BUILD-WINDOWS.sh`](BUILD-WINDOWS.sh), [`TEST_REPORT.md`](TEST_REPORT.md), [`PROJECT_STATUS.md`](PROJECT_STATUS.md) and [`CHANGELOG.md`](CHANGELOG.md) for details.

### Notes and limitations

- Windows build is cross-compiled with llvm-mingw/UCRT and has been validated under **Wine 11.23** (the Windows headless runner matches the Linux build pixel-for-pixel and RAM byte-for-byte; v0.2.4: full 23,120 state hashes identical and key frames pixel-identical); it has not yet been run on a native Windows machine. OpenGL shaders could not be tested under Wine.
- CRT shaders are optional; `Dev preference` uses Shader Off. CRT Guest Advanced HD remains selectable as a shader, without any internal resolution upscale.
- Audio is emulated with ymfm and has not been compared sample-for-sample against MAME. Manual long play sessions, physical controllers and 1440p/4K displays were not all tested.

### Credits and legal

- **Recomp by LoVeMaKeRz** — adaptation, widescreen work, UI, packaging, tests and documentation.
- **Developed with AI assistance**: code, documentation and tests were produced with AI assistance under the direction of LoVeMaKeRz.
- **Neogecomp** by Tommy McLeroy — GPL-3.0-only — <https://github.com/tmcleroy/neogecomp> (base commit `781bbe871c3b808a44ea72e08991f0e8033c096b`).
- **librashader** — <https://github.com/SnowflakePowered/librashader> — MPL-2.0 / GPL-3.0.
- **RetroArch slang-shaders** — licences per file.
- **SDL3** (zlib), **ymfm** (BSD-3-Clause), **libarchive**, **libchdr**, **libogg/libvorbis** and other components: see [`THIRD_PARTY.md`](THIRD_PARTY.md) and [`LICENSES/`](LICENSES/).
- *Street Hoop / Street Slam / Dunk Dream* © Data East 1994. All trademarks and game content belong to their respective owners. This is an unofficial fan recompilation; no ROMs, BIOS or Data East/SNK assets are distributed.

---

## Français

### Présentation

**StreetHoop Recomp** est un portage natif PC du jeu de basket Neo Geo de Data East *Street Hoop* (également connu sous le nom de *Street Slam* en Amérique du Nord et *Dunk Dream* au Japon). Le code 68000 et Z80 du jeu est recompilé statiquement en C++ avec [Neogecomp](https://github.com/tmcleroy/neogecomp) ; le matériel Neo Geo (vidéo LSPC2, son YM2610 via ymfm, entrées, timers, sauvegardes) est modélisé nativement par le port. Ce n’est pas un frontend d’émulateur exécutant des ROMs.

Projet non officiel, non affilié à Data East ni à SNK. **Recomp by LoVeMaKeRz**, réalisé avec l’aide de l’IA.

### Fonctionnalités (v0.2.4)

- **Vrai 16:9** : le panorama d’origine de 64 colonnes (1024 px) est utilisé avec une vue large 406×224, des bornes de caméra, les sprites des marges, les overlays centrés et le HUD ancré aux coins/centre. Menus et écrans hors match restent en 4:3 centré.
- **Profil « Dev preference » par défaut au premier lancement** : résolution native ×1 (406×224), pixels nets, shader Désactivé, VSync activé. Autres profils : **4:3 Original Style** et **Personnalisé**.
- **Plus de résolution interne HD ni de préréglages HD** : la résolution interne ×2/×3/×4 et les préréglages 16:9/4:3 HD ont été retirés en v0.2.3. Le jeu reste en résolution native.
- **Shaders CRT et rétro** via librashader : CRT Guest Advanced, CRT Guest Advanced HD, CRT Lottes, CRT EasyMode, CRT Royale, CRT Geom, Scanlines, xBRZ, ScaleFX, préréglages personnalisés ; shader désactivable.
- **HUD et overlays 16:9 propres** : noms d’équipes aux coins, score et chrono centrés, jauges SUPER SHOT complètes avec flammes animées aux coins, ligne LEVEL/CREDIT centrée, grand score et bandeau `3 POINT` sans rayures résiduelles. **v0.2.4** : les overlays fixes restent centrés lorsque le VBlank surchargé saute ou retarde l’upload/relocalisation des sprites (les super shoots à 3 points enflammés ne font plus sauter ni clignoter le grand score).
- **Corrections des flashes blancs** : plus de bandes blanches sur les côtés lors des réceptions de passe ; les flashes des super dunks / super tirs couvrent toute l’image 16:9 ; le dissolve d’entrée de terrain s’étend sur toute la largeur.
- **Timing d’émulation exact** : la présentation 16:9 conserve une RAM de jeu identique au 4:3 (vérifié sur 23 120 images auto, 0 octet d’écart, y compris avec les super shots/dunks).
- **Interface français/anglais**, détection automatique de la langue, message de lancement et mention « Recompiled by LoVeMaKeRz ».
- **Manettes et clavier** : SDL3 GameController (Steam Controller, Xbox, DualShock/DualSense, manettes génériques), branchement à chaud, 2 joueurs, remappage.
- **Extras** : sauvegardes d’état, retour arrière, rediffusions de matchs, boîtes de collision, aides d’entraînement, bandes-son personnalisées, etc.
- **Portable** : sans installateur ; `settings.ini` et `saves/` sont créés à côté de l’exécutable. Aucune ROM ni BIOS inclus.

### Prérequis

- **Linux x86-64** : pilote Vulkan ; OpenGL 3.3 pour les shaders. SDL3, libmd et zlib sont fournis dans `lib/`.
- **Windows 10/11 x64** : pilote Vulkan ; OpenGL 3.3 pour les shaders. `SDL3.dll`, `librashader.dll`, `libc++.dll` et `libunwind.dll` sont fournis.
- Vos propres `strhoop.zip` (set MAME `strhoop`) et `neogeo.zip` (BIOS MVS/AES contenant `sp-s2.sp1`, `sfix.sfix`, `sm1.sm1`, `000-lo.lo`).

### Lancement — Linux

```bash
unzip StreetHoopsRecomp-linux-x64.zip
cd StreetHoopsRecomp-linux-x64
cp /chemin/vers/strhoop.zip /chemin/vers/neogeo.zip roms/
./LANCER.sh                  # ou ./StreetHoopsRecomp
# optionnel : ./StreetHoopsRecomp --windowed --window-size 1280x720
```

### Lancement — Windows

1. Décompressez `StreetHoopsRecomp-windows-x64.zip`.
2. Copiez `strhoop.zip` et `neogeo.zip` dans le dossier `roms\`.
3. Lancez `StreetHoopsRecomp.exe` (ou `LANCER.bat`). Si SmartScreen prévient qu’il s’agit d’un programme non signé : **Informations complémentaires → Exécuter quand même**.

### Profil par défaut et menu

- Premier lancement : plein écran, profil **Dev preference** (16:9, pixels nets, sans shader).
- `Échap`, ou `Start + Select` sur manette, ouvre le menu en jeu : **Affichage → Préréglage graphique** (`Dev preference`, `4:3 Original Style`, `Personnalisé`), shader, mise à l’échelle, manettes, son, VSync, sauvegardes, rediffusions, entraînement, etc.
- Les anciens `settings.ini` sont migrés automatiquement : anciens préréglages 16:9/HD → `Dev preference`, anciens 4:3/HD → `4:3 Original Style`, `Personnalisé` conservé.

### Reconstruction depuis les sources

L’arborescence source modifiée complète de Neogecomp est dans [`upstream/neogecomp/`](upstream/neogecomp/). Aucune ROM, aucun BIOS et aucun code traduit ne sont stockés dans ce dépôt ; ils sont générés localement à partir de vos propres ROMs.

```bash
./BUILD-LINUX.sh /chemin/vers/roms
./BUILD-WINDOWS.sh /chemin/vers/roms
```

Voir [`BUILD-LINUX.sh`](BUILD-LINUX.sh), [`BUILD-WINDOWS.sh`](BUILD-WINDOWS.sh), [`TEST_REPORT.md`](TEST_REPORT.md), [`PROJECT_STATUS.md`](PROJECT_STATUS.md) et [`CHANGELOG.md`](CHANGELOG.md).

### Remarques et limites

- La build Windows est cross-compilée avec llvm-mingw/UCRT et validée sous **Wine 11.23** (le runner headless Windows est identique image pour image et RAM pour RAM à la build Linux ; v0.2.4 : 23 120 hashs d’état identiques sur le run complet et images clés identiques au pixel) ; elle n’a pas encore été lancée sur une machine Windows native. Les shaders OpenGL n’ont pas pu être testés sous Wine.
- Les shaders CRT sont optionnels ; `Dev preference` utilise Shader Désactivé. CRT Guest Advanced HD reste sélectionnable comme shader, sans suréchantillonnage interne.
- L’audio est émulé via ymfm et n’a pas été comparé échantillon par échantillon avec MAME. Les longues sessions manuelles, les manettes physiques et les écrans 1440p/4K n’ont pas tous été testés.

### Crédits et mentions légales

- **Recomp by LoVeMaKeRz** — adaptation, travail 16:9, interface, packaging, tests et documentation.
- **Réalisé avec l’aide de l’IA** : le code, la documentation et les tests ont été produits avec l’assistance de l’IA, sous la direction de LoVeMaKeRz.
- **Neogecomp** par Tommy McLeroy — GPL-3.0-only — <https://github.com/tmcleroy/neogecomp> (commit de base `781bbe871c3b808a44ea72e08991f0e8033c096b`).
- **librashader** — <https://github.com/SnowflakePowered/librashader> — MPL-2.0 / GPL-3.0.
- **RetroArch slang-shaders** — licences par fichier.
- **SDL3** (zlib), **ymfm** (BSD-3-Clause), **libarchive**, **libchdr**, **libogg/libvorbis** et autres composants : voir [`THIRD_PARTY.md`](THIRD_PARTY.md) et [`LICENSES/`](LICENSES/).
- *Street Hoop / Street Slam / Dunk Dream* © Data East 1994. Toutes les marques et contenus appartiennent à leurs ayants droit. Recompilation non officielle ; aucune ROM, aucun BIOS ni aucun contenu Data East/SNK n’est distribué.
