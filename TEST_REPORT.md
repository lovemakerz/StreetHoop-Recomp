# Rapport de tests — Street Hoops Recomp v0.2.3

Date : 2026-12-24. Machine : CachyOS Linux x86-64, Ryzen 7 9800X3D, 64 Go, RTX 3090 24 Go (pilote NVIDIA 620.85.02),
KDE Wayland. Les tests headless utilisent `neogecomp-headless` construit avec la même base que `StreetHoopsRecomp` ;
les tests graphiques utilisent `StreetHoopsRecomp` (SDL3 GPU/Vulkan et librashader/OpenGL).

## 1. Fichiers d'entrée

| Fichier | SHA-256 | Remarque |
|---|---|---|
| `StreetHoops_roms/strhoop.zip` | `a64f3adafae4c2b6ece2ff87a8d886cd0f555f8e2374a5283e6f193218831bc6` | 9 fichiers : `079-p1.p1`, `079-c1..c4`, `079-s1.s1`, `079-m1.m1`, `079-v1/v2` |
| `StreetHoops_roms/neogeo.zip` | `bf05cc848e403f8ae457bfe26faa8135cf4725cfff956fa030f5c0a00a26adcc` | BIOS multiples ; `sp-s2.sp1` (MVS) chargé par défaut |

Aucune modification des archives fournies.

## 2. Recompilation statique et exécution

| Test | Résultat |
|---|---|
| Traduction 68000 programme + BIOS (3 passes × 30 000 images) | 34 fichiers C++ ; 41 116 instructions natives (2 139 routines) pour le programme, 9 145 (353 routines) pour le BIOS |
| Traduction Z80 M1/SM1 (2 passes) | OK ; `z80: ~100 % translated` selon les exécutions |
| Exécution 23 120 images auto 1 avec `full_gauge=1` (décembre 2026, build v0.2.2, logique de jeu inchangée en v0.2.3) | Run headless ~25 s (1 471 fps) ; 0 reset watchdog ; 76 111 instructions interprétées côté 68000 (BIOS/démarrage/points non couverts) ; z80 : 631 574 cycles interprétés, 1 562 246 130 traduits ; 426 late frames ; logs 4:3 et 16:9 identiques |
| Build Linux (Vulkan + shaders) | OK, `StreetHoopsRecomp`, RUNPATH `$ORIGIN/lib` |

Non testé : `--cpu check`/`--verify` Musashi sur 20 000 images (outil amont disponible, non exécuté ici).

### 2bis. Correctifs HUD v0.2.1 (captures utilisateur)

| Test | Résultat |
|---|---|
| Noms d'équipes en haut (FRANCE/ITALY, FRANCE/GERMANY) | Blocs fixes déplacés aux coins : FRANCE à x8.., score centré, GERMANY à droite (marge 8) ; vérifié aussi pendant `3 POINT` (score central masqué) |
| Grand score + bandeau `3 POINT` (images 22955, 22965, 22970, 23020, 23030, 23035) | Plus aucune rayure vert/blanc sous le score, sous le `3 POINT` ou autour du dash ; blocs de tuiles complétés avec `00FF 1000` au-delà de `SCB3 & 63` rangées |
| Jauges SUPER SHOT avec flammes (`full_gauge`, images 3000/3100) | Blocs complets 112×40 déplacés aux coins (x8 et x286) ; flammes animées autour de la jauge gauche au coin, aucun fragment resté au centre ; timer x179 et ligne LEVEL/CREDIT x119 centrés |
| Égalité RAM 4:3 vs 16:9 après correctifs (images 3000, 22970, 23030, 23100, 23 120 images au total) | 0 différence de jeu (hors présentation et pile) |
| Transition après overlay (image 23050) | Slots extra nettoyés, HUD aux coins, pas de résidu |

### 2ter. Correctifs flashes blancs, transitions et timing v0.2.2

Run de référence : `--auto 1 --features --feature widescreen=1 --feature full_gauge=1`, 23 120 images,
capture de chaque image (406×224 en match, 320×224 hors match) dans `/tmp/opencode/fullscan2/`.

| Test | Résultat |
|---|---|
| Réceptions de passe (images 1357, 1447, toutes les images du run) | Ancienne bande blanche verticale de 8 px (x≈34..41) disparue : 0 barre blanche étroite hors poteaux de panier du décor sur 23 120 images (les seules bandes blanches persistantes/mobiles sont les poteaux blancs x≈32..34, 48..49 et 388..390, objets du jeu) |
| Flashs de super dunk / super tir (55 rafales de 4 images, soit 220 images) | Couverture homogène sur toute la largeur : blanche moyenne 90,4 % marge gauche, 85,4 % centre, 90,5 % marge droite ; minimum local 69,5 % à gauche / 81,8 % au centre / 75,3 % à droite uniquement à cause des joueurs et du HUD qui restent dessinés devant le fond blanc ; aucune image où le centre est blanc et les marges non |
| Détection de la chaîne affichée | Caméra/Y lus dans la chaîne VRAM (sprite départ non-sticky 27 rangées) : colonnes ajoutées, Y et `sceneShift` alignés sur l'image affichée |
| Dissolve d'entrée de terrain (images 1124..1141) | 1124..1127 : noir 100 % sur toute la largeur ; 1128..1140 : masque fix étendu à tout le 16:9 (noir 81,6 % → 3,4 %) ; 1141 : HUD normal aux coins ; 0 pixel blanc de fond sur les marges (l'image 1125 blanche auparavant est noire) |
| Changements de mode (images 7202, 13067, 14402, 19727) | Plus de marges blanches d'une image : l'image de transition reste large et cohérente, l'image suivante repasse en 4:3 320×224 centré |
| Égalité RAM de jeu 4:3 vs 16:9, `full_gauge=1` | **0 octet d'écart** hors présentation et pile sur 22 points de contrôle (1000, 1500, 3000, 4500, 6000, 7202, 9000, 11000, 12000, 13067, 14402, 15000, 16420, 16500, 18000, 19727, 20000, 20500, 22000, 22970, 23030, 23120) ; logs d'exécution identiques (mêmes instructions, mêmes late frames, mêmes cycles Z80) |
| Préservation exacte du timing 68000 | +16 cycles rendus au hook `2CFE` pour une colonne d'origine à X `-8..-1` (second test visible) et budget de ligne temporairement élargi puis restauré autour des colonnes supplémentaires ; sans ces deux correctifs, divergence RAM apparaissait dès l'image 10985 avec les super shots |
| 5 terrains (`start_stage` 1..5, image 3000) | 5/5 en 406×224, décors distincts et continus dans les marges, HUD aux coins/centré, aucun noir parasite |
| GUI et profils graphiques | Voir section 2quater (v0.2.3 : HD et Résolution interne retirés). |

### 2quater. Profils graphiques et build Windows v0.2.3

| Test | Résultat |
|---|---|
| Premier lancement portable neuf Linux (dossier sans `settings.ini`, ROMs utilisateur) | `settings.ini` créé avec `graphics_preset_id=dev-preference`, `graphics_preset=0`, `widescreen=1`, `aspect=1`, `overscan=1`, `scaling=0`, `shader_id=off`, `shader=0`, `display_vsync=1` ; aucune clé `render_scale` |
| Menu FR onglet Affichage (`RECOMP_LANGUAGE=fr`) | « Préréglage graphique — Dev preference » ; choix : Dev preference (par défaut), 4:3 Original Style, Personnalisé ; aucune ligne « Résolution interne » ; description FR vérifiée |
| Changement de profil dans le menu (vers 4:3 Original Style) | `settings.ini` mis à jour : `graphics_preset_id=4:3-original`, `graphics_preset=1`, `widescreen=0`, `aspect=0`, `overscan=0`, `scaling=0`, `shader_id=off` ; capture vérifiée |
| Migration ancien `settings.ini` `16:9-original` / `16:9-hd` (+ `render_scale=3`, `render_scale_id=4x`, `scaling=1`, `shader_id=crt-guest-hd`) | `graphics_preset_id=dev-preference`, `graphics_preset=0` ; `render_scale` et `render_scale_id` vidés ; `scaling=0`, `shader_id=off`, `shader=0`, `widescreen=1`, `aspect=1`, `overscan=1` |
| Migration ancien `4:3-hd` (+ `render_scale_id=2x`) | `graphics_preset_id=4:3-original`, `graphics_preset=1` ; clés `render_scale` vidées ; `scaling=0`, `shader_id=off`, `widescreen=0`, `aspect=0`, `overscan=0` |
| Build Linux v0.2.3 | OK (`StreetHoopsRecomp` Vulkan + shaders, RUNPATH `$ORIGIN/lib`) |
| Build Windows x64 (llvm-mingw 20261104 UCRT, SDL3 3.4.16, zlib 1.3.1, librashader 0.12.1 Rust `x86_64-pc-windows-gnullvm`) | `strhoop.exe` ~17 Mo et `neogecomp-headless.exe` ~13 Mo produits ; imports : DLL système + `SDL3.dll` pour le jeu ; `librashader.dll` importe `libc++.dll` et `libunwind.dll`, fournis dans le paquet |
| Comparaison headless Windows (Wine 11.23) vs Linux, image 3000, auto 1, `full_gauge=1`, 16:9 | Image 406×224 **identique au pixel près** (0 différence) ; RAM identique **0 octet** ; logs identiques (69 870 instructions interprétées, 213 late frames, mêmes cycles Z80) ; 3005 images en 3,87 s sous Wine |
| GUI Windows sous Wine 11.23 (Vulkan) | `gpu: vulkan, NVIDIA GeForce RTX 3090` ; état chargé, capture 1200×675 ; menu FR onglet Affichage : Dev preference par défaut, pas de Résolution interne |
| Shaders OpenGL Windows sous Wine | Non testable dans cet environnement : SDL renvoie « No matching GL pixel format available » sous Wine/X11 ; `librashader.dll` et ses DLL sont fournis, non validés sur Windows natif |
| Portable Windows extrait du ZIP final (Wine 11.23, sans `settings.ini`, ROMs utilisateur copiées dans `roms/`) | `StreetHoopsRecomp.exe --windowed --window-size 1280x720 --mute --frames 5 --menu 2:n:...` : `gpu: vulkan, NVIDIA GeForce RTX 3090`, `settings.ini` créé avec `graphics_preset_id=dev-preference` et les valeurs du profil, `saves/` créé, menu FR capturé (Dev preference par défaut, pas de Résolution interne) ; aucune ROM/BIOS dans le ZIP |

## 3. Correctif 16:9 — scène, caméra, HUD, marges

| Test | Résultat |
|---|---|
| Structure réelle du décor | Panorama 64 colonnes (1024 px) dans le buffer `10C060`, recopié dans les sprites VRAM 1..63 ; chaîne de 21 colonnes à partir de `floor((cameraX - E00)/16)` ; caméra observée de `0xE15` à `0x10B0` (au-delà des bornes habituelles E20..1090) |
| 5 terrains (`start_stage` 1 à 5, auto 1, 406×224, images 1200..4800) | 5/5 en 406×224, décor continu sans bande noire ni déchirure, HUD aux coins/centré, sprites des marges présents |
| Caméras aux limites et dépassements (images 9540, 9560, 9580, 16490..16510 vers 0x10B0, 18740..18760 vers 0xE15) | Décor et joueurs alignés, aucun glissement ; colonnes du panorama ajoutées depuis les tuiles VRAM d'origine |
| Égalité RAM 4:3 vs 16:9, auto 1 (images 1500, 4500, 9000, 12000, 15000, 16500, 18750, 19250, 20000) | **0 différence d'état de jeu** (hors buffers de présentation `0x109A00..0x10BFFF` et pile `0x10F000..0x10FFFF`), soit 20 000 images vérifiées |
| HUD dynamique noms longs (FRANCE, ANGLETERRE, TAIWAN…) | Détection par groupes de colonnes ; noms aux coins, score centré ; tailles d'origine |
| Écrans hors match (team select image 1000, logo Data East 6000, continue 16200, game over 11000) | Restent en 4:3 (320×224 centré dans la fenêtre), pas de déformation |
| Écrans de mi-temps (`FIRST HALF`, `END OF FIRST HALF`, `SECOND HALF`) | Centrés en 16:9, HUD aux coins/centré |

Non testé : comparaison pixel à pixel automatisée contre MAME/MiSTer sur les 5 terrains ; lecture complète d'un match
jusqu'à la fin en 16:9 avec tous les cas limites.

## 4. Correctif grand score / overlays après panier

| Test | Résultat |
|---|---|
| Repérage des colonnes en coordonnées écran (bit 3 des objets, `d3 == 0`) | 12 colonnes du grand score repérées et recentrées ; 0 colonne fixe comptée comme extra monde |
| Animation après panier (images 17252..17278, score passant à 00-02) | Grand score `00 - 02` centré dans la vue 406 px (pixels verts x=135..281, centre 208 pour un écran de 406) ; immobile pendant l'animation ; plus de débordement ni de décalage |
| Overlays `FIRST HALF`, `END OF FIRST HALF` (images 1200..4800, 15950..16350) | Centrés dans la vue 16:9 |
| RAM de jeu pendant/après ces séquences | Identique au 4:3 (incluse dans les points de contrôle 16500/18750/19500) |

Non testé : chaque type d'overlay du jeu (autres messages) un par un ; contrôle visuel de toutes les variantes de score.

## 5. Résolution interne et préréglages HD — retirés en v0.2.3

La « Résolution interne » ×2/×3/×4 et les préréglages `16:9 HD` / `4:3 HD` introduits en v0.2.0 ont été retirés
en v0.2.3 : ce suréchantillonnage ne convient pas à Street Hoop. Le rendu reste à la résolution native ×1
(406×224 en 16:9, 320×224 en 4:3), et le profil **Dev preference** (16:9, pixels nets, sans shader) est le profil
par défaut. Les tests de migration et de menu sont dans la section 2quater ; les résultats HD de la v0.2.1 ne
s'appliquent plus à cette version.

## 6. Interface, portabilité, manettes

| Test | Résultat |
|---|---|
| Démarrage GUI | `gpu: vulkan, NVIDIA GeForce RTX 3090, NVIDIA, 620.85.02` ; `gamepad: Steam Controller` détecté |
| Message de lancement (FR) | « Échap ou Start + Select ouvre le menu » + « Recompiled by LoVeMaKeRz » pendant ~4 s |
| Lancement direct portable Linux | Vérifié depuis le ZIP final extrait dans `/tmp/opencode/final_linux_v023` : ROMs utilisateur copiées dans `roms/`, `LANCER.sh --windowed --window-size 1280x720 --mute --frames 5 --menu 2:n:...` : `settings.ini` créé avec `graphics_preset_id=dev-preference` et les valeurs du profil, `saves/` créé, `gpu: vulkan, NVIDIA GeForce RTX 3090`, menu FR capturé, `librashader.so` et `shaders/` chargés, RUNPATH `$ORIGIN/lib` ; aucune ROM/BIOS dans le ZIP |
| Lancement direct portable Windows | Vérifié sous Wine 11.23 depuis le ZIP final extrait dans `/tmp/opencode/final_win_v023` (détail section 2quater) |
| Menu FR | Vérifié en v0.2.3 (onglet Affichage, profils Dev preference / 4:3 Original Style / Personnalisé, pas de Résolution interne, descriptions françaises) ; note : quelques libellés très spécifiques restent en anglais |
| Steam Controller | Détecté au démarrage sans modification système ; boutons/stick non testés physiquement dans cette session |

Non testé : captures 1440p/4K, audio haut-parleurs, 2 joueurs en simultané, Xbox/DualShock/DualSense physiques,
`--record-video`, lancement sur un Windows natif.

## 7. Limites et éléments non vérifiés

- **Windows x64** : build fournie et testée sous Wine 11.23 (headless identique au Linux, GUI Vulkan et menu),
  mais **pas lancée sur un Windows natif** ; les shaders OpenGL n'ont pas pu être testés sous Wine (pas de format
  de pixel GL).
- **Rendu** : résolution native ×1 uniquement (406×224 en 16:9, 320×224 en 4:3) ; la Résolution interne ×2/×3/×4
  et les préréglages HD ont été retirés en v0.2.3.
- **CRT Guest Advanced HD** : reste un shader sélectionnable (comme les autres), sans résolution interne augmentée ;
  les réglages par défaut peuvent être ajustés ou remplacés par CRT Lottes / EasyMode / Shader désactivé.
- **Audio** : YM2610/ymfm non réécrit ; pas de comparaison WAV contre MAME.
- **RAM de jeu** : identique au 4:3 dans les tests auto 1 jusqu'à 23 120 images, y compris avec `full_gauge=1`
  (super shots/dunks) ; non testé sur des parties manuelles longues avec sauvegardes/rediffusions.

## 8. Build Windows x64

| Test | Résultat |
|---|---|
| Cross-compilation | llvm-mingw 20261104 (UCRT), CMake/Ninja, SDL3 3.4.16 MinGW, zlib 1.3.1, librashader 0.12.1 (Rust 1.100.1, cible `x86_64-pc-windows-gnullvm`, lien statique) ; build headless et GUI sans erreur |
| Validation croisée headless | Voir section 2quater : image et RAM identiques au binaire Linux à l'image 3000 |
| Validation GUI sous Wine | Lancement Vulkan, état chargé, capture 1200×675, menu français Dev preference ; aucune erreur de lancement |
| Archive ZIP | Vérifiée sans ROM/BIOS/settings/saves/picture ; extraction et lancement portable Linux et Wine OK (Windows 135 entrées, Linux 129 entrées) |
| Limites | Pas de test sur Windows natif ; shaders OpenGL non testés sous Wine ; bibliothèques `libc++.dll`/`libunwind.dll` fournies pour `librashader.dll` (le jeu lui-même n'importe que SDL3.dll et les DLL système) |
