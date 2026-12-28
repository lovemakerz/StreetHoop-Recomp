# Composants tiers — Street Hoops Recomp

Ce projet réutilise massivement des composants open source. Aucune ROM de jeu, aucun BIOS et aucun code traduit
issu des ROMs ne sont distribués.

## Composants intégrés

| Composant | Dépôt / origine | Version / commit | Licence | Usage dans le projet |
|---|---|---|---|---|
| **Neogecomp** (Tommy McLeroy) | https://github.com/tmcleroy/neogecomp | `781bbe871c3b808a44ea72e08991f0e8033c096b` (2026-12-23), branche de travail `street-hoops-recomp` | GPL-3.0-only | Base complète : générateur 68000→C++ (`tools/m68k`), générateur Z80→C++ (`tools/z80`), modèle de carte Neo Geo MVS/AES (LSPC2, mémoire, entrées, timers, YM2610), menu en jeu, entrées SDL3, sauvegardes/états, shaders RetroArch, sous-module de menus `recomp-common`. Fichiers modifiés : `games/strhoop/*`, `machine/neogeo{.h,.cpp}`, `machine/neogeo_video{.h,.cpp}`, `runtime/sports{.h,.cpp}`, `runtime/own_shader.h`, `runtime/features.cpp`, `port/main.cpp`, `port/i18n*`, `port/headless.cpp`. |
| **recomp-common** (inclus dans Neogecomp) | https://github.com/tmcleroy/recomp-common | copie du dépôt Neogecomp ci-dessus | GPL-3.0-only | Menu, réglages, launcher, tables de langues existantes (es, pt-BR, ko), shaders personnels. `i18n.h` étendu localement pour le français. |
| **librashader** (SnowflakePowered) | https://github.com/SnowflakePowered/librashader | v0.12.1 (archive SHA-256 `dfa1098ac5bda745bf0e0fc4797b0af441baaaae4b3c7f2982503d468cec9548`) | MPL-2.0 ou GPL-3.0 (double licence) | Exécution des presets de shaders RetroArch ; compilé localement en `liblibrashader_capi` avec `runtime-opengl` pour Linux (`librashader.so`) et Windows (`librashader.dll`, cible Rust `x86_64-pc-windows-gnullvm`, liens statiques + `libc++.dll`/`libunwind.dll` fournis) avec leurs textes de licence. |
| **RetroArch slang-shaders** | https://github.com/libretro/slang-shaders | `2b0530bac0e8083d9d643c194929dc0a6b69bd35` (archive SHA-256 `97427ee7a2b61257f2419314684ae5694ae68b645bae34d820c05254bb14551c`) | Licences par fichier (GPL-2.0/3.0, MIT, domaine public selon le shader) | 15 presets et 109 fichiers copiés dans `shaders/` : CRT Geom Mini, CRT Lottes, CRT Royale, CRT Guest Advanced Fast, CRT Guest Advanced, CRT Guest Advanced HD, CRT EasyMode, CRT Light (zfast), CRT Newpixie, scanlines, xBRZ Freescale, ScaleFX, etc. |
| **ymfm** (Aaron Giles) | https://github.com/aaronsgiles/ymfm | révision `81aec25` (telle que reprise par Neogecomp) | BSD-3-Clause | Émulation du YM2610 (FM, SSG, ADPCM-A/B) via `third_party/ymfm*` de Neogecomp. |
| **SDL 3** | https://github.com/libsdl-org/SDL | 3.4.22 (Linux, bibliothèque système, `libSDL3.so.0` fourni dans `lib/`) ; 3.4.16 (Windows MinGW, `SDL3.dll` fournie) | zlib | Fenêtre, Vulkan via SDL GPU, audio, manettes (GameController), événements. |
| **llvm-mingw** | https://github.com/mstorsjo/llvm-mingw | 20261104 (UCRT, archive SHA-256 `919380403de87dca3c581c2053230cd298af5e891286628ba0613b7fed370926`) | Apache-2.0 avec exception LLVM / licences MinGW-w64 et libc++ | Chaîne de cross-compilation Windows x64 et bibliothèques d'exécution fournies (`libc++.dll`, `libunwind.dll`) ; textes de licence dans `LICENSES/`. |
| **zlib** | https://github.com/madler/zlib | 1.3.1 (source compilée en `libz.a` statique pour Windows x64) | zlib | Décompression des archives ZIP/7z des sets ; aussi fourni par le système sous Linux. |
| **Musashi** (Karl Stenerud) | https://github.com/kstenerud/Musashi | copie Neogecomp | MIT (avec `m68kmmu.h` BSD-3-Clause) | Interpréteur 68000 de référence/fallback. |
| **libarchive** | https://github.com/libarchive/libarchive | via Neogecomp | BSD-2-Clause | Lecture des archives ZIP/7z des sets. |
| **libchdr / LZMA / zstd / zlib / libogg / libvorbis** | divers, via Neogecomp | versions épinglées par Neogecomp | BSD/MIT/zlib | Lecture CHD, décompression, encodage audio. |
| **MD5 / libmd**, **zlib** | système, copiés dans `lib/` | versions CachyOS 2026-12 | domaine public / BSD / zlib | Dépendances dynamiques de l'exécutable. |
| **Polices Inter, Gowun Dodum, Galmuri** | via Neogecomp/recomp-common | versions Neogecomp | SIL OFL 1.1 | Police du menu (copie dans le menu en jeu) ; voir `recomp-common/*OFL.txt`. |

Les textes de licence complets de Neogecomp et librashader sont dans `LICENSES/` des paquets Linux et Windows et dans
`upstream/neogecomp/` (`LICENSE`, `THIRD_PARTY_NOTICES.md`).

## Projets évalués non intégrés

| Projet | Licence | Constat |
|---|---|---|
| **RetroRecomp** (ArthurReboulSalze) — https://github.com/ArthurReboulSalze/RetroRecomp | Contributions MIT ; composants 68000 `mstan/m68k-recomp-core` et `segagenesisrecomp` sous PolyForm Noncommercial 1.0.0 ; Geolith BSD-3-Clause | Connaît Street Hoop (`strhoop`) et traduit 68000/Z80. Évalué : rendu 320×224 par moteur de référence Geolith non étendu, pas de 16:9/HUD large, et composants 68000 non commerciaux incompatibles avec une réutilisation propre dans une base GPL-3.0. Non copié ; les notes sur le son YM2610 (« enhanced mode ») n'ont pas été nécessaires. |
| **NeoGeoRecomp** (sp00nznet) — https://github.com/sp00nznet/neogeorecomp | MIT | Boîte à outils d'origine reprise par Neogecomp ; non intégrée séparément (Neogecomp la contient déjà). |
| **neogeo-recomp** (sunkpoet-lang) — https://github.com/sunkpoet-lang/neogeo-recomp | GPL-3.0 | Traduction 68000 encore au stade interpréteur d'après son README ; non retenu. |
| **Neo Geo Launcher** (vornoff) — https://github.com/vornoff/neogeo-launcher | MIT | Modèle vidéo et tables de cartouches déjà repris par Neogecomp ; pas de 16:9 natif étendu. |
| **kof98recomp** (danilopaulinodasilva), **breakers-recomp** (omegakatana92), **cps2recomp** (tmcleroy) | MIT / PolyForm / GPL-3.0 | Étudiés pour les techniques widescreen Neo Geo ; l'implémentation 16:9 de Street Hoop (scène 640 px, HUD, sprites en marge) a été développée spécifiquement dans Neogecomp. |
| **Run-And-Gun-2-Recomp** (lovemakerz) — https://github.com/lovemakerz/Run-And-Gun-2-Recomp | MIT (dépôt) | Étudié pour l'ergonomie des préréglages graphiques et du menu ; matériel Konami GX différent (rendu interne propre au GX). A inspiré l'idée des préréglages, le menu français et le démarrage direct portable. Aucun code copié. La résolution interne ×2/×3/×4 et les préréglages HD essayés en v0.2.0 ont été retirés en v0.2.3 ; seul le profil Dev preference (rendu natif ×1) reste par défaut. |

## Remarques

- Les ROMs `strhoop.zip` et `neogeo.zip` restent la propriété de leurs ayants droit ; l'utilisateur doit fournir ses
  propres copies légales. Aucune archive livrée ne contient de ROM, de BIOS, de code traduit ou de données dérivées.
- Street Hoop / Street Slam / Dunk Dream est une œuvre de Data East (1994). Ce projet n'est ni approuvé ni sponsorisé
  par Data East, SNK ou leurs ayants droit.
