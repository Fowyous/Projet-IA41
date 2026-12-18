# Rasende Roboter — le frontend

Interface du jeu **Rasende Roboter** (Ricochet Robots) pour le module AI41 (UTBM) : écrans, dessins, interaction, son, et la jonction avec la logique et l'IA. Pour cloner, compiler et lancer le projet entier, voir le [README du dépôt](../README.md).

- La **logique du jeu** (C++, dossier [`logique/`](../logique/)) est reprise et finalisée (décision 42) ; l'application joue dessus, en 1999 comme en 2013.
- L'**IA** (dossier [`ia/`](../ia/) : BFS, DFS, IDA* et A*, en Python et en Prolog) est branchée : le jeu lance le solveur choisi dans les Paramètres et lui parle en JSON (décision 7). Le **faux solveur** (doublure) ne sert plus qu'aux tests.
- Le dossier [`docs/frontend/`](../docs/frontend/) garde la trace de tout : [`decisions-frontend.md`](../docs/frontend/decisions-frontend.md) (les 45 décisions, avec leurs raisons), [`notes-conception.md`](../docs/frontend/notes-conception.md) (recherches et sources) et [`captures/`](../docs/frontend/captures/) (captures de chaque tranche).

---

## 1. Les dessins : ce qui est dessiné, ce qui ne l'est pas

### Le style général

**Style « plan d'ingénieur »** (décisions 11 et 16) : le plateau est dessiné comme un plan, avec une seule encre pour le trait, sans ombre ni dégradé.
- **Pourquoi :** il raconte l'IA (« on trace la trajectoire avant de la jouer », comme un algorithme qui planifie), il est original, et il reste lisible au vidéoprojecteur.
- **Palette « Calque »** (thème clair) :

  | Rôle | Couleur |
  |---|---|
  | Fond | `#DCE4EB` |
  | Papier | `#F4F8FB` |
  | Encre | `#12355B` |
  | Accent | `#F5C518` |

- **Palette « Cyanotype »** (thème sombre, décision 41, choisi dans les Paramètres) : le bleu de tirage, trait clair sur fond bleu nuit.

  | Rôle | Couleur |
  |---|---|
  | Fond | `#0A1E34` |
  | Papier | `#102B49` |
  | Encre | `#E3EEF8` |
  | Accent | `#F5C518` (inchangé) |

  Sur l'aplat jaune, l'encre reste sombre (`#12355B`) dans les deux thèmes, et les couleurs des robots ne changent pas.

- **La couleur est réservée** aux robots, aux cibles et à l'état du jeu.
- **Polices :** lettrage technique Bahnschrift (la version Windows du DIN 1451) pour les repères et les titres.

### Comment c'est dessiné

**Tout est dessiné en QML**, avec Qt Quick (rectangles) et Qt Quick Shapes (courbes, polygones), aux couleurs du thème (décision 39).
- **Pourquoi pas des SVG ?** La documentation de Qt (`svgtoqml`, `VectorImage`) ne permet pas de recolorer un SVG à l'exécution. Un SVG aurait figé l'encre et empêché le thème sombre « Cyanotype ».
- **Ce que ça permet :** les dessins sont nets à toutes les tailles, ils suivent le thème, et ils se testent comme le reste de l'interface.

### Les robots (décisions 13, 14, 31, 39)

**Le concept :** des **engins d'exploration vus de dessus**, chacun avec sa propre silhouette.
- **Pourquoi :** ils restent lisibles vus de dessus et ils racontent l'IA (un robot qui planifie son chemin).
- **Pistes écartées :** robots-jouets rétro, illisibles vus de dessus ; mascottes rondes, trop génériques.

| Robot | Lettre | Silhouette (version plateau) |
|---|---|---|
| **Radar** | R (rouge) | Corps carré, 4 roues, antenne parabolique à l'arrière |
| **Vérin** | V (vert) | Corps allongé entre deux chenilles striées |
| **Boussole** | B (bleu) | Corps rond sur 3 roues en triangle |
| **Jauge** | J (jaune) | Corps compact, long mât de mesure gradué vers l'avant |
| **Nadir** | N (noir, édition 2013) | Corps plat, deux panneaux solaires quadrillés en ailes |

**La base commune :**
- même taille au sol, même trait d'encre, la lettre imprimée sur le corps ;
- la lettre est toujours droite et lisible, avec un contraste AA (WCAG) sur chaque couleur de corps ;
- un même **œil capteur**, en forme d'amande.

**Le sens :**
- **La silhouette ne tourne jamais.** Ainsi, chaque robot se reconnaît toujours sous le même angle.
- **Seul l'œil se déplace :** il se pose au bord du corps, du côté du dernier déplacement. Au début de chaque partie, il regarde vers le haut.

**Reconnaissance sans la couleur :** un robot se reconnaît par sa silhouette, sa lettre et son nom (WCAG 1.4.1).

**Validation :** la planche des silhouettes ([`planche-des-silhouettes.png`](../docs/frontend/captures/tranche-5/planche-des-silhouettes.png)) a été retouchée une fois, puis validée.

### Le plateau et les cibles (décisions 15, 16, 17, 31, 38)

- **Le plan :**
  - grille fine, repères A–P et 1–16 tout autour, double trait autour de la planche ;
  - murs en traits épais ;
  - **bloc central hachuré** comme une coupe.
- **Les cibles** sont des formes géométriques (cercle, triangle, carré, hexagone) dans les 4 couleurs, plus le **vortex**.
  - **Pourquoi des formes géométriques :** ce sont les signes naturels du dessin technique, et les plus lisibles à petite taille.
- **La cible de la manche :**
  - elle est pleine, sur l'aplat jaune ;
  - elle est reproduite en grand dans le bloc central.
- **Les 16 autres cibles :**
  - elles sont discrètes, dessinées **au trait** ;
  - elles sont soulignées d'un liseré d'encre, car le jaune seul n'avait pas assez de contraste (WCAG 1.4.11).
- **Le vortex :**
  - c'est une spirale à 4 branches, une par couleur, la seule pièce multicolore ;
  - il est fixe pour l'instant ;
  - à l'écran, il s'appelle seulement « VORTEX », sans couleur.
- **Les barrières diagonales (2013)** sont tracées en trait épais de la couleur du robot, doublé d'un liseré d'encre.
- **Les plateaux d'essai sont les nôtres :** les 17 cibles sont posées dans des coins de murs, sans reproduire la disposition du jeu du commerce. Les vrais plateaux viendront de l'équipe logique.

### Les autres dessins

**L'IA :**
- **Trajectoire en cotes numérotées :**
  - un trait par coup, de la couleur du robot, doublé d'encre ;
  - une flèche à l'arrivée et un numéro au milieu du premier segment ;
  - un tracé **coudé** pour un coup qui rebondit sur une diagonale.
- **« L'IA trace son plan » :** au résultat, les cotes de la solution apparaissent une à une, à raison d'une toutes les 300 ms.
- **Escalier de la recherche de l'IA :**
  - une marche par profondeur, avec une hauteur en échelle logarithmique du nombre de positions explorées ;
  - une coche sous chaque profondeur finie sans solution, et la marche de la solution en jaune.

**Les repères d'interaction :**
- **Cadre en pointillés** autour du robot choisi.
- **Curseur clavier** de l'Atelier : une case cerclée de jaune.
- **Étiquette de refus**, posée sous la case en cause.
- **Ligne d'un joueur :** sa touche est dessinée comme une touche de clavier ; une roue dentée la remplace pour une IA.
- **Boutons :**
  - le bouton principal est un aplat d'encre, les autres un contour d'encre ;
  - le focus clavier est un contour jaune.

### Ce qui n'est pas dessiné (ou pas encore)

- **Symboles de police :** ▸, ✕, ✓, ←, ⚙, ①, ■ et les flèches ↑ → ↓ ← sont des caractères de police, non des dessins.
- **La version détaillée des robots** (fiches techniques en trois vues, avec cotes) : seule la version plateau existe. Elle est classée « Important ».
- **Aucune animation riche :**
  - le robot glisse en ligne droite, sans suivre les coudes en 2013 ;
  - pas de trait de crayon, pas de rebond, pas d'inclinaison ;
  - l'œil ne pivote pas en douceur ;
  - le vortex ne tourne pas.
- **Dans les Paramètres, la taille du texte et le contraste élevé** : ils viendront avec leurs fonctions (aucun réglage ne reste sans effet).
- **Les cartes de l'analyse** (carte des distances, carte de l'exploration), le **schéma du clavier**, le **plan de démonstration vivant** de l'accueil.
- **Les illustrations** de l'écran Défis, pas encore construit (« L'équipe et les règles » rejoue ses règles sur de petits plans).
- **L'export du plan en image** et le **mode présentation** de l'Atelier.

---

## 2. Les choix du frontend, et pourquoi

### La manière de travailler

- **Concevoir avant de coder.** Chaque choix est discuté, confronté à des références professionnelles ou scientifiques, validé, puis noté avec sa raison dans [`decisions-frontend.md`](../docs/frontend/decisions-frontend.md).
- **Construire par tranches verticales**, après un « squelette qui marche » (Cockburn), selon les priorités MoSCoW (décision 33).
- **Tester d'abord (TDD) :** chaque correction commence par un test qui échoue.
- **Faire relire :** chaque tranche se termine par une revue de toute la branche par un relecteur neuf.

### La technique

- **C++20 avec Qt 6 et QML (Qt Quick)** (décisions 3 et 4). Le C++ est imposé par le cours. Qt donne le rendu le plus professionnel (animations, thèmes, mise à l'échelle), et des membres du groupe le connaissent.
- **Une architecture « ports et adaptateurs »** (Cockburn, décision 32) :
  1. **Écrans QML :** ce qu'on voit, sans aucune règle du jeu.
  2. **Modèles de vue C++ :** ce que les écrans affichent (partie, IA, préparation, Atelier).
  3. **Ports C++ purs :** l'interface interne. `PortJeu` sert pour la logique, `PortSolveur` pour l'IA.
  4. **Adaptateurs :** `LogiqueReelle` pour la vraie logique ; `ClientSolveurs` pour l'IA (un processus par recherche, `QProcess`) ; les doublures (fausse logique, faux solveur) pour les tests.
- **Pourquoi cette architecture :**
  - les autres équipes avancent librement, sans contrainte de format (décision 29) ;
  - le frontend se développe sans les attendre ;
  - à la jonction, seuls les adaptateurs changent ;
  - les **tests de contrat** rejouent les mêmes tests sur la doublure puis sur le vrai code.
- **Aucune règle du jeu dans le frontend, aucune IA écrite par nous** (décisions 35 et 42) :
  - les règles sont dans la bibliothèque de logique, que l'adaptateur appelle ;
  - le faux solveur relit des recherches enregistrées, il ne cherche jamais ;
  - `ClientSolveurs` ne fait que lancer le solveur et traduire ses messages : la position part en notation de référence, les coups reviennent en lettres. Seul choix de comportement de notre côté : l'IA adversaire n'annonce pas avant 20 s (facile), 10 s (moyen) ou 4 s (difficile), pause déduite, comme le faisait la doublure ;
  - la fausse logique ne connaît pas les règles de 2013 : elle ne sert plus qu'aux tests.

### Le jeu à l'écran

- **Tous les joueurs sur le même clavier** (décision 9) :
  - chacun a une touche buzzer, et l'heure de l'appui départage les égalités ;
  - l'annonce se fait au clavier ou au pavé de chiffres.
- **Les phases visibles :** RÉFLEXION ▸ SABLIER ▸ DÉMONSTRATION ▸ RÉSULTAT (décision 19).
- **L'IA est un participant, pas un oracle** (décisions 2 et 36) :
  - elle cherche pendant la manche et annonce comme un joueur ;
  - son **escalier reste caché jusqu'à son annonce**, sinon il donnerait aux humains le nombre optimal de coups ;
  - son tracé n'apparaît qu'au résultat ;
  - le sens des niveaux (facile, moyen, difficile) appartient aux autres équipes.
- **La pause voile le plateau** (décision 28) :
  - personne ne gagne de temps de réflexion ;
  - pendant la réflexion ou le sablier, on peut « rejouer avec une autre cible », qui est le choix par défaut contre l'IA.
- **L'Atelier** (décisions 24 et 37) :
  - tirer, coller une référence ou ouvrir une planche de la bibliothèque ;
  - modifier la position : glisser-déposer, clic puis clic, ou clavier (lettre du robot, flèches, Entrée ; touche C pour la cible) ;
  - faire résoudre par l'IA, avec l'escalier en direct ;
  - la bibliothèque garde la position complète, dans un fichier JSON.
- **Les Paramètres** (décisions 36 et 41) :
  - langue (français ou anglais), thème (Calque ou Cyanotype), animations (complètes ou réduites), son (volumes des effets et de la musique) et solveur (Prolog ou Python, puis BFS, DFS, IDA* ou A*) ;
  - chaque choix s'applique aussitôt, sans relancer, et il est retenu d'un lancement à l'autre ; « Rétablir les valeurs par défaut » remet tout à zéro ;
  - « Réduites » : les robots sautent au lieu de glisser, et les écrans changent sans glissement ;
  - aucun réglage sans effet : la taille du texte et le contraste élevé viendront avec leurs fonctions ; l'état du solveur est vérifié en lui demandant sa version : « Solveur prêt ✓ » ou « Solveur introuvable ».

### Accessibilité, écrans, langues

- **Accessibilité :**
  - tout se fait au clavier, avec un focus visible ;
  - la couleur n'est jamais le seul indice ;
  - les contrastes sont vérifiés.
- **Écran cible** (décision 30) :
  - référence 1920 × 1080, fenêtre minimale 800 × 600 (le vidéoprojecteur de salle) ;
  - des tests vérifient que rien ne sort de la fenêtre à 800 × 600 et à 1280 × 800.
- **Deux langues, français et anglais** (décisions 26, 31, 40) :
  - c'est le système de traduction de Qt, avec le français pour langue source ;
  - les textes de Qt lui-même (le menu Couper, Copier, Coller des champs) sont traduits aussi ;
  - les pluriels s'accordent, et les nombres suivent le format de la langue ;
  - les noms et lettres des robots restent les mêmes dans les deux langues.

### Les tests

Ils sont lancés par `ctest`, et tournent hors écran.

| Suite | Ce qu'elle vérifie |
|---|---|
| `tst_port_jeu`, `tst_port_partie` | Contrats du port Jeu, exécutés sur la doublure puis sur la vraie logique |
| `tst_port_atelier` | Contrat de l'Atelier sur la doublure |
| `tst_logique_reelle` | Adaptateur de la vraie logique : vrais plateaux, tirage, référence, refus, coudes de 2013 |
| `tst_port_solveur` | Contrat du port Solveur (faux solveur) |
| `tst_client_solveurs` | Client des solveurs : les 8 vrais solveurs (Python et SWI-Prolog dans le PATH) résolvent une position de 2013, rejouée par la vraie logique ; arrêt, pause, temps de réflexion, solveur absent |
| `tst_modele_partie`, `tst_modele_manche`, `tst_modele_ia`, `tst_modele_preparation`, `tst_modele_atelier`, `tst_modele_parametres` | Modèles de vue |
| `tst_traduction` | Langue au démarrage, fichiers de traduction complets et à jour, aucun texte QML hors du circuit |
| `tst_ecrans` | Écrans QML : touches et clics réels, mise en page à 800 × 600, échec sur tout avertissement QML |

**qmllint** contrôle aussi le QML, avec la cible `all_qmllint`.

---

## 3. Lancer le frontend

### Ce qu'il faut

- **Windows 10 ou 11.**
- **Qt 6.11.2 pour MinGW 64 bits**, installé dans `C:\Qt\6.11.2\mingw_64` (Qt 6.8 ou plus récent convient), avec les modules Qt Quick, Qt Quick Controls, Qt Quick Shapes et Qt Linguist.
- **Les outils fournis par l'installateur de Qt** : MinGW 13.1 (`C:\Qt\Tools\mingw1310_64`), CMake (`C:\Qt\Tools\CMake_64`, version 3.21 ou plus) et Ninja (`C:\Qt\Tools\Ninja`).
- **La logique** est trouvée toute seule dans `../logique` ; rien à installer en plus.
- **Pour l'IA : Python 3 (`python`) et SWI-Prolog (`swipl`) dans le PATH.** Les solveurs sont lancés depuis `../ia` (autre dossier : variable d'environnement `RR_DOSSIER_IA`). Sans eux, le jeu marche, mais l'IA ne trouve rien et les Paramètres affichent « Solveur introuvable ».

Si votre version de Qt ou votre dossier d'installation est différent (par exemple Qt 6.11.1), **utilisez `lancer.ps1`** (voir plus bas) : il retrouve Qt tout seul. Sinon, adaptez les chemins de [`CMakePresets.json`](CMakePresets.json).

**Un chemin court.** Extraire ou cloner le projet dans un dossier au chemin court (par exemple `C:\rasende-roboter`). Les fichiers intermédiaires générés par Qt allongent beaucoup les chemins, et au-delà de 260 caractères (limite de Windows), la compilation échoue avec « opening dependency file … No such file or directory ».

### Le plus simple : `lancer.ps1`

Ce script retrouve tout seul la version de Qt et le MinGW de Qt installés dans `C:\Qt`, puis configure, compile et lance le jeu. Depuis le dossier `frontend` :

```powershell
cd frontend
.\lancer.ps1                 # compile et lance
.\lancer.ps1 -Tests          # compile et lance les tests
.\lancer.ps1 -Qt "D:\Qt\6.11.1\mingw_64" -Mingw "D:\Qt\Tools\mingw1310_64"   # Qt installé ailleurs
```

Si Windows refuse d'exécuter le script : `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned` (une seule fois). Si vous changez de version de Qt ou de compilateur, supprimez d'abord le dossier `build`.

### Compiler et lancer (PowerShell)

```powershell
cd frontend
$env:PATH = "C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;C:\Qt\Tools\mingw1310_64\bin;C:\Qt\6.11.2\mingw_64\bin;" + $env:PATH
cmake --preset mingw-debug
cmake --build --preset mingw-debug
.\build\mingw-debug\rasende_roboter.exe
```

- **La langue :** l'application démarre dans la langue choisie dans les Paramètres, sinon dans celle d'affichage de Windows (français ou anglais, sinon français). Pour la forcer sans la retenir, ajouter `--langue en` ou `--langue fr`.
- **L'avertissement de CMake** sur le dossier de sortie du module QML (« OUTPUT_DIRECTORY ») est connu et sans conséquence : la compilation, les tests et qmllint fonctionnent.
- **Les DLL de Qt :** l'exécutable les trouve grâce au `PATH` réglé ci-dessus. Pour un dossier autonome, à copier sur une autre machine, lancer `windeployqt` sur l'exécutable.

### Tests, contrôle du QML, traductions

```powershell
ctest --preset mingw-debug
cmake --build --preset mingw-debug --target all_qmllint
cmake --build --preset mingw-debug --target update_translations
```

`update_translations` met à jour `frontend/traductions/*.ts` après un ajout de texte. Les `.qm` sont produits à chaque compilation et intégrés à l'exécutable.

### Ce qu'on peut faire aujourd'hui

- **Une partie complète entre joueurs**, en 1999 ou en 2013, sur les vrais plateaux tirés au hasard : préparation, buzzers, sablier, démonstration, résultat, pause, fin de partie.
- **L'Atelier :** tirer une position, la modifier (robots, murs, barrières, cibles ; refus expliqués), la référencer et la relire, la bibliothèque (qui garde aussi les plateaux modifiés).
- **L'équipe et les règles :** les règles 1999 et 2013 en petites animations, les fiches des 5 robots.
- **La musique des menus** (« Dance Field », CC0), qui se tait pendant la partie, et **les bruitages** de la partie (annonce, fin du sablier, coup, échec, réussite, fin), sons de Kenney (CC0, voir `frontend/ressources/sons/SOURCES.md`).
- **Les Paramètres :** langue, thème Calque ou Cyanotype, animations réduites, son (activé ou coupé, volume des effets et de la musique), choix du solveur et de son algorithme.
- **L'IA :** « Faire résoudre par l'IA » dans l'Atelier (solution tracée, escalier, preuve d'optimalité) et les parties contre l'IA, avec le vrai solveur.

**Ce qui attend encore l'IA :**
- l'écran Défis et la page « Comment pense l'IA » attendent l'IA (banque de défis, distances, algorithme).

### Où en est le travail

Le frontend a été construit par tranches (squelette, puis tranches 1 à 7, puis jonction avec la logique) ; l'historique git les garde. La tranche 7 (écran Paramètres, thème Cyanotype) est l'apport d'un camarade, repris puis revu.

**Avant de finir le frontend, il reste :**
- les tests sur le vrai matériel (vidéoprojecteur) ;
- l'analyse détaillée de fin de manche et l'écran Défis, qui ont besoin de l'IA.
