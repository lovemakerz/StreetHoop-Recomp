# Street Hoops Recomp — état du projet

Dernière mise à jour : 2026-12-29 (CachyOS Linux x86-64, Ryzen 7 9800X3D, RTX 3090 24 Go).

## Résumé

Street Hoops Recomp **v0.2.4** est une recompilation native de Street Hoop / Street Slam / Dunk Dream (Data East,
Neo Geo MVS, 1994, set MAME `strhoop`) construite sur **Neogecomp** (`tmcleroy/neogecomp`, commit `781bbe871c3b808a44ea72e08991f0e8033c096b`, GPL-3.0-only ; derniers commits Street
Hoops `7811827`, `c8405eb`, `ccbf7d3`, `1abda0f` et `3a7f860`). Le 68000 et le Z80 sont traduits statiquement en
C++ à partir des ROMs de l'utilisateur ; le jeu démarre directement, en 16:9 réel sur tout le terrain, avec HUD
repositionné, overlays centrés, profil graphique **Dev preference** par défaut, shaders CRT optionnels et
interface française/anglaise. La Résolution interne ×2/×3/×4 et les préréglages HD ont été retirés en v0.2.3 ;
la v0.2.4 stabilise le grand score et le bandeau `3 POINT` pendant les super shoots à 3 points enflammés.

## Livrables

| Livrable | État |
|---|---|
| `release/StreetHoopsRecomp-linux-x64/` | dossier portable Linux (exécutable, libs, shaders, licences, `LANCER.sh`, `LIRE-MOI.txt`, `DOCS/`) |
| `release/StreetHoopsRecomp-linux-x64.zip` | archive portable **sans ROM ni BIOS** |
| `upstream/neogecomp/` | sources complètes, branche `street-hoops-recomp` |
| `README.md`, `TEST_REPORT.md`, `CHANGELOG.md`, `THIRD_PARTY.md`, `PROJECT_STATUS.md` | documentation |
| `release/StreetHoopsRecomp-windows-x64/` | dossier portable Windows (exe, DLL, shaders, licences, docs, `LANCER.bat`) |
| `release/StreetHoopsRecomp-windows-x64.zip` | archive portable Windows **sans ROM ni BIOS** |

## Correctif v0.2.4 (super shoot 3 points enflammé : score stable en 16:9)

1. **Cause** : quand le VBlank du jeu déborde (images 13188, 13191 et 13196 de l'événement de référence) ou que
   l'upload/relocalisation des sprites arrive après la ligne 15, les colonnes fixes (grand score, `3 POINT`)
   restent affichées alors que `ClearWide` a remis `sceneOffset` à 0 ; elles perdaient leur décalage `-shift` et
   sautaient de 43 px (ou se décalaient sur les premières lignes) jusqu'à la relocalisation suivante. En 4:3,
   aucun `sceneOffset` n'est utilisé : le défaut est propre au 16:9.
2. **Correctif** (`games/strhoop/src/game.cpp`) : les offsets de la dernière relocalisation réussie sont mémorisés
   (`RememberOffsets`) et restaurés dans `WideScenery` tant que la relocalisation de la trame n'a pas tourné, sur
   une suite consécutive de trames larges ; dès qu'elle tourne, elle réécrit les offsets courants. L'état est
   invalidé hors match, après chargement ou changement de mode. Aucun changement de RAM, VRAM, cycles ou logique.
3. **Validation** : images 13192 et 13197 recentrées (grand score exactement à +43 px du 4:3), lignes 13191/13203
   corrigées ; autres événements 3 points 22210..22295 et 14595..14680 recentrés ; 4:3 identique octet pour octet ;
   RAM identique (0 octet sur 21 images) ; run complet 23 120 images auto 1 `full_gauge=1` : hash d'état identique
   ligne pour ligne v0.2.3/v0.2.4 et logs identiques (76 107 instructions interprétées, 0 watchdog, 426 late
   frames, Z80 631 461 / 1 561 908 328) ; headless Windows (Wine 11.23) identique au Linux (23 120 hashs
   d'état identiques sur le run complet, images clés identiques au pixel) ; GUI Linux Vulkan + menu FR vérifiée ; `BUILD-WINDOWS.sh` corrigé
   pour les chemins avec espaces.

## Changements v0.2.3 (profils simplifiés + build Windows x64)

1. **Résolution interne ×2/×3/×4 supprimée** : ce suréchantillonnage ne convient pas à Street Hoop (art d'origine
   sans détail supplémentaire) ; rendu natif ×1 uniquement (406×224 en 16:9, 320×224 en 4:3), code d'upscale
   et réglage retirés.
2. **Préréglages `16:9 HD` et `4:3 HD` supprimés**. La configuration 16:9 actuelle (pixels nets, sans shader,
   pixels entiers, VSync) devient le profil **`Dev preference`**, **sélectionné par défaut au premier lancement**.
   Liste : `Dev preference` (défaut), `4:3 Original Style`, `Personnalisé`.
3. **Migration automatique** des `settings.ini` antérieurs : `16:9-original`/`16:9-hd` → `dev-preference` ;
   `4:3-original`/`4:3-hd` → `4:3-original` ; `custom` conservé ; clés `render_scale`/`render_scale_id` effacées ;
   valeurs d'affichage du profil écrites dans le fichier pour que `Personnalisé` conserve les autres réglages.
4. **Build Windows x64** : archive portable `StreetHoopsRecomp-windows-x64.zip` produite par cross-compilation
   llvm-mingw 20261104 (UCRT), SDL3 3.4.16, zlib 1.3.1, librashader 0.12.1 (Rust `x86_64-pc-windows-gnullvm`).
   Validation Wine 11.23 : headless Windows identique au pixel près et RAM identique octet pour octet au binaire
   Linux (image 3000, auto 1, `full_gauge=1`, 16:9) ; GUI Vulkan lance, charge un état, menu français avec
   `Dev preference` par défaut. Non testé sur Windows natif ; shaders OpenGL non testables sous Wine.

## Correctifs v0.2.2 (retour utilisateur : flashes blancs et glitches mineurs)

1. **Flash blanc sur les côtés lors des réceptions de passes** : la caméra RAM (`0x101A38`) peut avancer d'une
   image (jusqu'à 8 px) par rapport au décor réellement affiché (chaîne VRAM de 21 colonnes). `WideScenery` lit
   maintenant la caméra et le Y dans la chaîne de fond VRAM (sprite de départ non-sticky 27 rangées, `SCB4` X,
   `SCB3` Y) ; les colonnes ajoutées, leur Y et `sceneShift` suivent l'image affichée. Plus aucune barre blanche
   aux images 1357/1447 ni sur les 23 120 images du run `full_gauge` (hors poteaux de panier du décor).
2. **Flash blanc des super dunks / super tirs couvrant tout le 16:9** : pendant le flash, le jeu met la hauteur de
   la chaîne de décor à 0 (`SCB3 & 63`) en gardant le slot de départ marqué. Le port ajoutait encore les colonnes
   panoramiques des marges, d'où un flash limité aux trois quarts de l'écran. La hauteur de la chaîne affichée
   est maintenant testée (27 = décor, 0 = flash) : en flash, aucune colonne large n'est ajoutée et le fond blanc
   du jeu remplit les marges comme le centre (55 rafales de 4 images vérifiées, zones gauche/centre/droite
   uniformément blanches hors joueurs et HUD).
3. **Dissolve d'entrée de terrain sur toute la largeur** : le masque fix plein écran (`788..78F`, bordure
   `47F`/`7FF`) est détecté et étendu aux marges 16:9 et aux colonnes de bordure internes ; plus de scène révélée
   en avance dans les marges ni de flash blanc d'une image (1125). Vérifié images 1124..1141.
4. **Marges blanches d'une image aux changements de mode** (images 7202, 13067, 14402, 19727) : `WideScenery`
   utilise `WideOn` (la vue large allouée pour l'image) au lieu de revérifier le mode après le CPU ; l'image de
   transition reste large et cohérente, l'image suivante revient en 4:3 centré.
5. **Timing 68000 exact en 16:9** : compensation des 16 cycles du second test de visibilité pour une colonne
   d'origine à X `-8..-1`, et budget de ligne temporairement élargi puis restauré pour que la colonne
   supplémentaire atteigne le hook de retour sans s'arrêter avant. Résultat : RAM de jeu identique au 4:3 à
   0 octet sur 22 points de contrôle (23 120 images auto 1 avec `full_gauge=1`) et logs d'exécution identiques
   (instructions interprétées, `late frames`, cycles Z80).

## Correctifs v0.2.1 (retour sur captures : HUD et glitches)

1. **HUD haut non déplacé** : la détection par « runs » de tuiles échouait (colonnes vides dans les noms, 2 runs
   quand le score central est masqué par le grand score) ; les noms restaient donc au centre-gauche/droite.
   Remplacé par les blocs fixes réels de la fix layer : nom gauche x16..127 → x8..119, score x136..183 centré,
   nom droit x192..303 → x286..397. Vérifié avec FRANCE/ITALY et FRANCE/GERMANY, avec et sans grand score.
2. **Jauges SUPER SHOT et flammes** : l'ancien rectangle 96×24 ne couvrait que le cœur de la jauge ; les tuiles
   de flammes animées (lignes 176..215, colonnes 8..119 et 200..311) restaient à leur place d'origine et
   clignotaient autour de l'écran. Les blocs complets 112×40 sont maintenant déplacés aux coins (x8 et x286),
   timer centré (x179), ligne LEVEL/CREDIT centrée (x119).
3. **Rayures vert/blanc sous le grand score et « 3 POINT »** : l'upload des sprites dynamiques du jeu ne
   réécrit que les rangées de tuiles réelles ; le reste du bloc de 64 mots garde les tuiles de la frame
   précédente. Comme le port déplace les slots (colonnes supplémentaires), ces tuiles résiduelles venaient d'un
   autre sprite et étaient lues par le zoom vertical (lignes 79..103). Le port complète désormais chaque bloc
   avec les tuiles vides `00FF 1000` au-delà de `SCB3 & 63` rangées, pour les colonnes d'origine comme pour les
   extra. Vérifié sur l'animation complète du score 03-00 + 3 POINT (images 22955..23050) : plus aucune rayure.
4. **Relocalisation sprites** : le hook ne s'exécute plus qu'en mode 16:9 actif ; en quittant le mode large il
   efface les emplacements extra de la dernière frame. RAM de jeu toujours identique au 4:3 (0 octet, vérifié
   jusqu'à 23 120 images dont 23 030 et 23 100).

## Correctifs v0.2.0 (demande utilisateur)

1. **16:9 cassé hors du centre** : corrigé. Le décor est le panorama 64 colonnes (1024 px) du buffer `10C060`
   (sprites VRAM 1..63), chaîne de 21 colonnes à partir de `floor((cam-E00)/16)` ; la caméra réelle va de E15/E20
   à 1090/10B0. La vue 16:9 (406 px) est cadrée dans la scène `[32, 976)` (`wideCam = clamp(cam, 75, 613)`), les
   colonnes manquantes du panorama sont ajoutées depuis les tuiles VRAM, et le plan de jeu suit `shift = cam - wideCam`.
   Vérifié sur les 5 terrains et aux caméras extrêmes (E15, 10B0) ; RAM de jeu identique au 4:3 sur 20 000 images.
2. **Glitchs du grand score après panier** : corrigés. Les objets en coordonnées écran du jeu (bit 3 des drapeaux,
   `d3 == 0` dans 0x2B1C) sont repérés et neutralisés du décalage caméra (`sceneOffset[slot] = -sceneShift`) ;
   le grand score `00 - 02`, `FIRST HALF`, `END OF FIRST HALF` restent centrés et fixes dans la vue 16:9.
3. **HD factice (xBRZ/ScaleFX)** : corrigé. Ajout d'**Affichage → Résolution interne** : ×1 Original, HD ×2
   (448 lignes), HD ×3 (672 lignes), HD ×4 (896 lignes). Framebuffer dédié aux dimensions ×N (16:9 : 812×448,
   1218×672, 1624×896 ; 4:3 : 640×448, 960×672, 1280×896), chaque pixel en bloc net ×N sans lissage, avant
   affichage et shader. Les préréglages 16:9 HD / 4:3 HD utilisent **×4 + CRT Guest Advanced HD** (rendu fin et
   propre à 896 lignes) ; Shader Désactivé = pixel-art HD net ; xBRZ/ScaleFX restent disponibles mais plus utilisés
   par les préréglages.

## Fonctionnalités opérationnelles

- **Recompilation native** : 41 116 instructions 68000 natives (programme) + 9 145 (BIOS), Z80 ~100 % traduit ;
  BIOS MVS réel ; YM2610 via ymfm ; 0 reset watchdog sur 23 120 images.
- **16:9 véritable** : panorama 1024 px d'origine, caméra large bornée, sprites des marges insérés sans modifier la
  RAM/timing du jeu (RAM identique au 4:3 vérifiée sur 23 120 images avec `full_gauge=1`, logs identiques), HUD
  déplacé par blocs fixes, overlays écran-fixes centrés, 5 terrains validés, flashs super shots couvrant tout
  l'écran, dissolve plein écran.
- **Préréglages** : **Dev preference** (défaut, 16:9 pixels nets sans shader), **4:3 Original Style**, **Personnalisé**.
  Résolution native ×1 uniquement ; plus de Résolution interne ×2/×3/×4 ni de préréglages HD.
- **Shaders** : librashader 0.12.1 compilé (Linux et Windows), presets RetroArch disponibles dans le menu
  (CRT Lottes, EasyMode, Guest Advanced, Guest Advanced HD, Royale, xBRZ, ScaleFX…) ; rendu principal Vulkan,
  shaders OpenGL.
- **Interface** : français/anglais, détection langue système, menu en jeu et onglet Affichage vérifiés en français
  (profils Dev preference / 4:3 Original Style / Personnalisé et descriptions traduites), message de lancement 4 s
  + « Recompiled by LoVeMaKeRz ».
- **Entrées** : SDL3 GameController, Steam Controller détecté sous Linux sans modification système ; clavier,
  jusqu'à 2 joueurs, remappage.
- **Portable** : démarrage direct sans launcher, `roms/`, `settings.ini`, `saves/` à côté de l'exécutable ;
  Linux : RUNPATH `$ORIGIN/lib`, SDL3/libmd/zlib fournis ; Windows : `SDL3.dll`, `librashader.dll`, `libc++.dll`,
  `libunwind.dll` fournis.

## Problèmes / limites restants

- Build Windows x64 produit et validé sous Wine 11.23, mais **pas testé sur un Windows natif** ; les shaders
  OpenGL (librashader) n'ont pas pu être testés sous Wine (pas de format de pixel GL).
- Rendu natif ×1 uniquement : la Résolution interne ×2/×3/×4 et les préréglages HD ont été retirés en v0.2.3.
- CRT Guest Advanced HD reste sélectionnable comme shader (sans résolution interne augmentée) ; alternatives :
  CRT Lottes, CRT EasyMode, ou Shader Désactivé (réglage de Dev preference).
- Recompilation non 100 % exempte d'interprétation résiduelle (BIOS/démarrage, points d'entrée non découverts).
- Non testés physiquement : manettes Xbox/DualShock/DualSense, 2 joueurs simultanés, audio haut-parleurs,
  captures 1440p/4K, lancement sur Windows natif, shaders OpenGL sous Windows/Wine.
- `recomp-common` a été modifié localement (langue `fr` dans `i18n.h`) : les scripts de synchronisation amont
  pourraient signaler un écart, ce qui est attendu.

## Commandes utiles

```sh
# Lancer depuis le paquet portable (ROMs dans release/StreetHoopsRecomp-linux-x64/roms/)
cd release/StreetHoopsRecomp-linux-x64 && ./LANCER.sh
# Tests headless 16:9
U="$(echo upstream/neo*)"; cd "$U"
./build/strhoop/neogecomp-headless --roms '/mnt/Tools/OpenCode_Projects/Recomp/Neogeo Street Hoops/StreetHoops_roms' \
  --frames 5000 --auto 1 --features --feature widescreen=1 --shot 4500:/tmp/shot.png
# Reconstruire après modification des hooks 68000
GAME=strhoop tools/translate68k.sh '/mnt/Tools/OpenCode_Projects/Recomp/Neogeo Street Hoops/StreetHoops_roms' 0
ninja -C build/strhoop strhoop neogecomp-headless
```

Prochaine action recommandée : lancer `StreetHoopsRecomp.exe` sur une machine Windows 11 x64 physique pour valider
Vulkan/OpenGL et les manettes, puis vérifier le ressenti manette et le rendu CRT sur un écran 1440p/4K.
