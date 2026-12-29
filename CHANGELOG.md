# Journal des modifications

## v0.2.4 — 2026-12-29 — Grand score des super shoots à 3 points : plus de saut ni de clignotement en 16:9

### Symptôme
- Pendant un super shoot à 3 points avec panier enflammé (grand score + bandeau `3 POINT`), le grand score
  affiché en 16:9 sautait latéralement de 43 px pendant une ou plusieurs images et semblait clignoter/buguer.
  Visible surtout dans cette séquence, où les flammes, le grand score et `3 POINT` surchargent le VBlank du jeu.

### Cause
- Le jeu construit et téléverse ses colonnes de sprites pendant la trame. Quand le VBlank déborde (images
  13188, 13191 et 13196 sur l'événement de référence) ou que l'upload/relocalisation arrive après la ligne 15,
  `WideRelocateSprites` ne s'exécute pas (ou pas encore). Or `ClearWide` remettait `sceneOffset` à 0 à chaque
  trame : les colonnes fixes déjà présentes en VRAM (grand score, `3 POINT`) perdaient leur décalage `-shift`,
  d'où un saut de 43 px (ou un décalage sur les premières lignes) tant que la relocalisation n'avait pas tourné.
- En 4:3 aucun `sceneOffset` n'est appliqué : le défaut est propre au 16:9.

### Correctif
- `games/strhoop/src/game.cpp` : mémorise les `sceneOffset` de la dernière relocalisation réussie
  (`RememberOffsets`) et les restaure dans `WideScenery` quand la relocalisation n'a pas encore tourné (ou pas
  du tout) sur la trame, tant que les colonnes affichées sont celles de la trame précédente (suite consécutive
  de trames larges). Dès que la relocalisation tourne, elle réécrit les offsets courants ; hors match, après un
  chargement ou un changement de mode, l'état est invalidé.
- Aucun changement de RAM, de VRAM, de cycles 68000/Z80 ni de logique de jeu ; le 4:3 reste identique.

### Validation
- Événement de référence (images 13170..13210) : images 13192 et 13197 recentrées (grand score mesuré à
  x=169..231 et x=135..269 en 16:9, soit exactement +43 px par rapport au 4:3 x=126..188 et x=92..226 ; plus de
  saut) ; images 13191 et 13203 corrigées aussi (premières lignes avant relocalisation tardive) ; 4:3 identique
  octet pour octet ; RAM identique (0 octet sur 21 images).
- Autres événements 3 points (22210..22295, 14595..14680) : overlays recentrés sur les images où
  l'upload/relocalisation est tardif ou sauté.
- Run complet 23 120 images auto 1 `full_gauge=1` en 16:9 : hash d'état (RAM, CPU, VRAM, palette, Z80) identique
  ligne pour ligne à la v0.2.3 (23 120/23 120) ; logs identiques (76 107 instructions interprétées, 0 reset
  watchdog, 426 late frames, Z80 631 461 cycles interprétés / 1 561 908 328 traduits).
- Windows x64 : headless sous Wine 11.23 identique au Linux v0.2.4 (23 120 hashs d'état identiques sur le run
  complet, 38,6 s ; images 13185..13205 dont 13191/13192/13197/13203 identiques au pixel) ; GUI Linux vérifiée
  (Vulkan, menu FR) et GUI Windows sous Wine aussi.
- `BUILD-WINDOWS.sh` : arguments CMake des dépendances locales correctement cités, pour fonctionner aussi
  lorsque le chemin du projet contient des espaces.

## v0.2.3 — 2026-12-24 — Profils simplifiés (Dev preference par défaut) et build Windows x64

### Préréglages graphiques simplifiés
- **Suppression de la « Résolution interne » ×2/×3/×4** : ce suréchantillonnage ne convient pas à Street Hoop
  (tuiles et sprites d'origine 16×16/8×8, aucun détail supplémentaire). Le rendu reste à la résolution native
  ×1 (406×224 en 16:9, 320×224 en 4:3) ; le code d'upscale interne et le réglage associé sont retirés.
- **Suppression des préréglages `16:9 HD` et `4:3 HD`**.
- La configuration 16:9 actuelle (terrain large, pixels nets, shader Désactivé, pixels entiers, VSync) devient le
  profil **`Dev preference`**, **choisi par défaut au premier lancement**. La liste des préréglages devient :
  `Dev preference` (défaut), `4:3 Original Style`, `Personnalisé`.
- **Migration automatique** des anciens `settings.ini` : `16:9-original` et `16:9-hd` → `dev-preference` ;
  `4:3-original` et `4:3-hd` → `4:3-original` ; `custom` conservé ; les clés `render_scale` / `render_scale_id`
  sont effacées. Les valeurs d'affichage du profil sont enregistrées pour qu'un passage ultérieur en
  `Personnalisé` conserve les autres réglages.
- Traductions françaises mises à jour (`Dev preference` conservé tel quel, descriptions, suppression des textes
  de résolution interne et des presets HD).

### Build Windows x64
- Première **archive portable Windows x64** : `release/StreetHoopsRecomp-windows-x64.zip`
  (`StreetHoopsRecomp.exe`, `SDL3.dll`, `librashader.dll`, `libc++.dll`, `libunwind.dll`, `shaders/`, `LICENSES/`,
  `DOCS/`, `LIRE-MOI.txt`, `roms/LISEZ-MOI.txt`), **sans ROM ni BIOS**.
- Compilée par cross-compilation reproductible : llvm-mingw 20261104 (UCRT), SDL3 3.4.16, zlib 1.3.1,
  librashader 0.12.1 (cible Rust `x86_64-pc-windows-gnullvm`), traductions 68000/Z80 locales de `work/strhoop`.
  Script `BUILD-WINDOWS.sh` fourni dans les sources.
- Validation sous **Wine 11.23** : le binaire headless Windows produit la même image 406×224 **au pixel près** et
  la même RAM **octet pour octet** que le binaire Linux à l'image 3000 (auto 1, `full_gauge=1`, 16:9) ; l'exe GUI
  démarre en Vulkan, charge un état, affiche le menu français avec `Dev preference` par défaut. Les shaders
  OpenGL (librashader) ne peuvent pas être testés sous Wine (pas de format de pixel GL disponible) et le binaire
  n'a pas été lancé sur un Windows natif.

## v0.2.2 — 2026-12-24 — Flashes blancs (passes, super shots), transitions et timing 16:9 exact

### Flash blanc sur les côtés lors des réceptions de passes
- **Cause** : la caméra de travail RAM (`0x101A38`) peut avancer d'une image (jusqu'à 8 px lors d'une passe rapide
  ou d'une secousse d'écran) par rapport au décor réellement construit en VRAM (chaîne de 21 colonnes). Les
  colonnes panoramiques ajoutées dans les marges et le décalage du plan de jeu utilisaient l'ancienne caméra,
  d'où une bande blanche verticale dans la marge.
- **Correctif** : `WideScenery` lit la caméra et le Y **affichés** directement dans la chaîne de fond VRAM (sprite
  de départ non-sticky de 27 rangées, `SCB4` X, `SCB3` Y), et cale les colonnes ajoutées, leur Y et `sceneShift`
  sur cette image. Vérifié aux images de réception de passe 1357 et 1447 et sur 23 120 images auto 1
  (`full_gauge=1`) : plus aucune barre blanche hors poteaux de panier du décor.

### Flash blanc des super dunks / super tirs : couvre désormais tout le 16:9
- **Cause** : pendant le flash, le jeu met à 0 la hauteur de la chaîne de décor (`SCB3 & 63`) tout en gardant le
  slot de départ marqué et ses bits Y. Le port croyait encore le décor présent et ajoutait les colonnes
  panoramiques dans les marges : le flash ne couvrait que les trois quarts de l'écran.
- **Correctif** : la chaîne affichée est analysée (hauteur 27 = décor normal ; hauteur 0 = flash). En flash,
  aucune colonne large n'est ajoutée ; les marges montrent le fond blanc du jeu comme le centre. Sur les 55
  rafales de flash du run `full_gauge` (23 120 images), les zones gauche, centre et droite sont blanches de
  façon homogène (moyennes élevées dans les trois zones ; les seules zones non blanches sont les joueurs et le
  HUD).

### Transition d'entrée de terrain (dissolve fix) sur toute la largeur
- Le jeu masque son écran 320×224 avec un masque plein écran de la fix layer (tuiles animées `788..78F`, bordure
  `47F`/`7FF`). En 16:9, les marges et les 8 px de bord montraient la scène en avance, et une image (1125)
  affichait même le fond blanc du jeu sur les côtés.
- **Correctif** : quand la fix layer est ce masque plein écran (aucune tuile HUD, plus de 500 tuiles de masque),
  le masque est étendu à toute la largeur 16:9 avec les tuiles intérieures (sans bordure interne). Toute l'image
  fond en même temps ; la fix layer normale revient dès l'image 1141. Vérifié images 1124..1141.

### Transition de mi-temps / fin de manche : plus de marge blanche d'une image
- Aux images 7202, 13067, 14402 et 19727, le jeu change de mode pendant l'image : la vue large était allouée
  avant l'exécution CPU mais `WideScenery` revérifiait le mode après, laissant les marges vides (fond blanc)
  pendant une image.
- **Correctif** : `WideScenery` utilise `WideOn` (la vue large allouée pour l'image) au lieu de relire le mode
  courant. L'image de transition reste large et cohérente ; l'image suivante repasse en 4:3 centré pour les
  écrans hors match.

### Préservation exacte du timing 68000 en 16:9 (RAM identique même avec les super shots)
- Les colonnes supplémentaires exécutent le code du constructeur de sprites du jeu avec `d0` forcé à 0. Deux
  écarts de cycles ont été corrigés : une colonne d'origine à X `-8..-1` prenait le second test visible
  (`cmpi #$FFF8` + `bcc`, 34 cycles) au lieu du premier (`cmpi #$138` + `bcs`, 18 cycles) → +16 cycles rendus au
  hook `2CFE` ; et le code traduit pouvait s'arrêter sur le budget de ligne avant le hook de retour → budget
  temporairement élargi puis restauré au retour.
- **Résultat** : sur 23 120 images auto 1 avec `full_gauge=1` (super shots et dunks déclenchés), RAM de jeu
  identique au 4:3 **à 0 octet** sur 22 points de contrôle, et logs d'exécution identiques entre 4:3 et 16:9
  (mêmes instructions interprétées, mêmes `late frames`, mêmes cycles Z80).

## v0.2.1 — 2026-12-24 — Correctifs HUD 16:9 et tuiles résiduelles (retour utilisateur)

### HUD haut aux coins
- La détection dynamique des noms d'équipes (runs de colonnes encrées) ne trouvait jamais exactement 3 runs
  (colonnes vides dans les noms, et 2 runs seulement quand le grand score masque le score central) : les noms
  restaient donc au centre-gauche/droite. Remplacée par les blocs fixes de la fix layer : nom gauche
  (colonnes 2..15) → x8..119, score (17..22) centré, nom droit (24..37) → x286..397. Vérifié avec
  FRANCE/ITALY et FRANCE/GERMANY, en jeu normal et pendant les grands scores.

### Jauges SUPER SHOT et flammes
- Les blocs complets des jauges (112×40, lignes 24..28 de la fix layer) sont déplacés aux coins : les tuiles
  de flammes animées et le fond des jauges, auparavant laissés à leur position d'origine (rect 96×24 trop
  petit), suivent maintenant la jauge. Plus de fragments orange/jaunes autour des jauges.

### Tuiles résiduelles des sprites dynamiques
- L'upload des sprites du jeu ne réécrit que les rangées de tuiles réelles ; le reste du bloc de 64 mots garde
  les tuiles de la frame précédente. Le décalage des slots par les colonnes supplémentaires faisait réapparaître
  les tuiles d'un autre sprite sous le grand score et le bandeau `3 POINT` (rayures vert/blanc). Le port complète
  désormais chaque bloc avec les tuiles vides `00FF 1000` au-delà de `SCB3 & 63` rangées (colonnes d'origine et
  extra).
- La relocalisation des sprites ne s'exécute plus qu'en 16:9 actif et nettoie les slots extra en sortie de mode
  large. RAM de jeu toujours identique au 4:3 (0 octet hors présentation/pile, vérifié jusqu'à 23 120 images).

## v0.2.0 — 2026-12-24 — Correctifs 16:9, grand score et vraie résolution interne HD

### 16:9 : scène et caméra corrigées sur tout le terrain
- **Cause** : la première version croyait à une carte fixe de 40 colonnes dans les sprites 24..63 et bornait la
  caméra à [0, 320]. En réalité le décor est un panorama de **64 colonnes (1024 px)** recopié dans les sprites
  VRAM 1..63, dont le jeu affiche une chaîne de 21 colonnes à partir de `floor((cameraX - E00) / 16)`. La caméra
  réelle va de E15/E20 à 1090/10B0 ; hors du centre, la scène et les sprites se décalaient ou disparaissaient.
- La vue 16:9 de 406 px est maintenant cadrée dans la scène `[32, 976)` (`wideCam = clamp(cam, 75, 613)`), les
  colonnes manquantes du panorama sont ajoutées depuis les mêmes tuiles VRAM, et le plan de jeu (chaîne de décor
  + sprites) suit le décalage réel `cam - wideCam`. Les dépassements de caméra (E15, 10B0) restent alignés.
- HUD conservé : noms aux coins, score centré, jauges aux coins, chrono et LEVEL/CREDIT centrés.

### Grand score après panier : plus de glissement
- **Cause** : les objets que le jeu place en coordonnées écran (bit 3 des drapeaux d'objet, qui annule la caméra
  dans 0x2B1C) étaient traités comme des sprites du monde : ils glissaient avec le décalage de caméra et
  n'étaient plus centrés sur la vue 16:9.
- Ces colonnes sont maintenant repérées (`d3 == 0` dans le constructeur de sprites), laissées à leur place
  d'écran et recentrées dans le buffer de scène ; le grand score `00 - 02`, `FIRST HALF`, `END OF FIRST HALF`,
  etc. restent centrés et immobiles pendant toute leur animation, y compris aux bords du terrain.
- RAM de jeu toujours identique au 4:3 (0 octet d'écart hors buffers de présentation et pile, vérifié jusqu'à
  20 000 images auto 1, dont les images aux caméras extrêmes 16500 et 18750).

### HD : vraie résolution interne ×2/×3/×4, fin du lissage xBRZ
- **Cause** : le préréglage `16:9 HD` utilisait le shader xBRZ sur une source 406×224 ; aspect « ScaleFX »
  lissé, pas une résolution HD.
- Ajout du réglage **Affichage → Résolution interne** : Original ×1, **HD ×2 (448 lignes)**, **HD ×3 (672
  lignes)**, **HD ×4 (896 lignes)**. L'image est portée dans un framebuffer dédié aux dimensions ×N
  (16:9 : 812×448, 1218×672, 1624×896 ; 4:3 : 640×448, 960×672, 1280×896), chaque pixel en bloc net ×2/×3/×4,
  sans filtre de lissage, avant affichage et avant shader. `--shot` et les shaders voient cette grille fine.
- Les préréglages **16:9 HD** et **4:3 HD** utilisent désormais **×4 + CRT Guest Advanced HD**. Avec la source
  896 lignes, CRT Guest Advanced HD rend un masque phosphore et des lignes fines et propres (fini le quadrillage
  dur sur 224 lignes). Shader → Désactivé donne un rendu pixel-art HD net ; xBRZ/ScaleFX restent sélectionnables
  mais ne sont plus utilisés par les préréglages.
- `Affichage → Résolution interne` et la description des préréglages sont traduits en français ; choisir une
  résolution interne manuelle passe le préréglage en Custom.

### Tests
- 20 000 images 4:3 vs 16:9 : 0 différence de RAM de jeu (hors présentation/pile).
- 5 terrains vérifiés en 16:9 ; grand score et mi-temps vérifiés centrés ; caméras extrêmes vérifiées.
- HD ×1/×2/×3/×4 : tailles 406×224, 812×448, 1218×672, 1624×896 (et 4:3 ×4 en 1920×1080) ; préréglage HD
  1920×1080 avec CRT Guest Advanced HD via librashader ; menu français vérifié. Détail dans `TEST_REPORT.md`.

---

## v0.1.0 — 2026-12-24 — Street Hoops Recomp (première version Linux)

### Recompilation native
- Base : Neogecomp `781bbe871c3b808a44ea72e08991f0e8033c096b` (GPL-3.0-only).
- Traduction statique 68000 du programme `strhoop` et du BIOS MVS (`sp-s2.sp1`) vers C++, et traduction statique
  Z80 des pilotes M1/SM1. Couverture mesurée : ~100 % des cycles Z80, quasi-totalité du 68000 en jeu.
- Aucune ROM ni aucun BIOS dans les sources ou les archives ; régénération locale à partir des fichiers du joueur.

### 16:9, HD, shaders, interface
- Première version du 16:9 (scène 640 px, HUD déplacé, sprites des marges) ; limites corrigées en v0.2.0.
- Préréglages 16:9 Original Style, 16:9 HD (xBRZ), 4:3 Original Style, 4:3 HD (xBRZ), Custom.
- Shaders RetroArch ajoutés : CRT Guest Advanced, CRT Guest Advanced HD, CRT EasyMode ; librashader 0.12.1.
- Interface française/anglaise, message de lancement 4 s, « Recompiled by LoVeMaKeRz », démarrage direct portable.
- Paquet portable Linux x86-64 avec SDL3, libmd, zlib, shaders, librashader et licences.
- Non réalisé : build Windows x64 (pas de chaîne MinGW/SDK Windows dans l'environnement).
