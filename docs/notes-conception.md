# Notes de conception du frontend

Tout ce qu'on a appris en préparant le frontend : la règle du jeu, les deux projets existants, les recherches et leurs sources.
Les décisions elles-mêmes sont dans [`decisions-frontend.md`](decisions-frontend.md).

Dernière mise à jour : 23/11/2026.

## 1. La règle officielle (vérifiée)

Source : livret Rio Grande Games, *Ricochet Robots* (riograndegames.com, PDF).

- **Nombre de joueurs : « any number of players »**, donc pas de maximum officiel. (L'ancien projet avait retenu 2 à 8 joueurs pour l'édition 1999.)
- Les annonces se font **à voix haute** : « je le fais en 9 coups ».
- **La première annonce retourne le sablier.** Les autres joueurs ont alors environ 1 minute pour annoncer.
- Une annonce peut être égale, plus basse ou plus haute que celle des autres. Un joueur peut **baisser** sa propre annonce, jamais la monter.
- **Égalité** : les joueurs passent dans l'ordre où ils ont annoncé.
- **Échec de la démonstration** : les robots reviennent à leur place, et le joueur suivant tente sa chance (égalité dans l'ordre des annonces, sinon l'annonce immédiatement supérieure). Si personne ne réussit, la cible retourne dans la pile.
- **Fin de partie** : à 2 joueurs, 8 cibles gagnées ; à 3 joueurs, 6 ; à 4 joueurs, 5. À plus de 4, on joue jusqu'à épuisement des cibles. Les joueurs à égalité se partagent la victoire. On peut convenir d'un autre nombre.

## 2. Le matériel à représenter

D'après les recherches de l'ancien projet (`E:\projet\rasende-roboter\docs\recherche-rasende-roboter.md`) :

- **4 robots** : rouge, vert, bleu, jaune. L'édition 2013 ajoute un **5e robot**, noir ou argent selon le tirage.
- **17 cibles** : 16 symboles (4 formes × 4 couleurs) et 1 **vortex multicolore**, que n'importe quel robot peut atteindre. Les règles parlent seulement de « 4 symboles ». L'ancien projet a modélisé cercle, triangle, carré et hexagone ; le dessin exact varie selon les éditions.
- **Murs** sur les bords des cases, et **bloc central** de 2 × 2 cases où l'on pose la cible de la manche.
- **Barrières diagonales** : seulement dans l'édition 2013.
- Plateau de 16 × 16 cases.

## 3. L'ancien projet raylib (`E:\projet\rasende-roboter`)

Projet très avancé (version 0.8.0, environ 50 000 lignes). Il contient : règles des éditions 1999 et 2013, partie en console, interface raylib, téléphones-manettes, solveurs Python et Prolog, adversaire IA à 3 niveaux, mode Défi avec 500 défis.

**Ce qui confirme nos choix**
- Son protocole IA est déjà notre option A : JSON, une ligne par message, types `resoudre` et `arreter`, statuts `ok`, `pas_de_solution`, `temps_depasse`, `erreur`, codes d'erreur, numéro de version `v`. Règle : on ne fait évoluer le format qu'en ajoutant des champs optionnels.
- Les solveurs Python et Prolog font exactement la même recherche (IDA\*), vérifiée par le nombre de nœuds explorés. C'est ce qui rend une comparaison des deux langages valable.

**Idées utiles pour l'interface**
1. Principes : le plateau est le héros ; tout se lit à 2 ou 3 m ; montrer plutôt qu'écrire ; l'interface ne décide rien.
2. Phases d'une manche : réflexion, sablier, démonstration, résultat. Préréglages *Classique* (sablier de 60 s, le reste sans limite) et *Rapide*.
3. Mise en page : plateau carré à gauche, panneau à droite dans l'ordre de la manche.
4. Démonstration dessinée coup par coup, avec des numéros.
5. Un buzzer (une touche) par joueur sur le même clavier.
6. Accessibilité : contrastes vérifiés (3:1 pour le dessin, 4,5:1 pour le texte), palette Okabe et Ito pour les daltoniens, lettre de couleur sur les robots, taille du texte de 75 à 250 %, tout au clavier.
7. Trois thèmes et des captures reproductibles.
8. Niveaux de l'IA définis par les robots qu'elle peut bouger, la profondeur et un temps de réflexion simulé. Mesuré : elle annonce dans 59 %, 89 % et 100 % des cas (facile, moyen, difficile).
9. Indices en 5 paliers, payés en étoiles, et aucun indice en partie à plusieurs.
10. Identité « bleu de tirage » : le plateau dessiné comme un plan d'ingénieur, une seule encre, la couleur réservée aux robots, aux cibles et à l'état.

**Les pistes visuelles explorées** (`.impeccable/mocks/decision/payload.json`) : bleu de tirage (retenu), plan de métro, verrière d'atelier, tableau à volets de gare, haute densité, pile HyperCard, abécédaire brodé, pliage Miura. Le risque noté pour le bleu de tirage : un fond sombre perd du contraste au vidéoprojecteur en salle éclairée, d'où le thème clair *Calque* par défaut. Le système visuel complet est décrit dans `E:\projet\rasende-roboter\DESIGN.md` (palettes des thèmes Calque, Cyanotype et Diazo, vocabulaire d'état, typographie, mise en page, dessin du plateau). Captures : `.impeccable/review/`.

**Information utile pour le contrôle qualité du travail des autres** : les défis difficiles (14 coups et plus) prennent jusqu'à environ 10 minutes à résoudre. Il faut donc une banque de défis générée à l'avance, et non une génération à la volée. Seuils mesurés : 3–5, 6–8, 9–11, 12–13, 14 coups et plus.

**À ne pas reprendre** : le code de dessin raylib, ce qui est propre au Windows ARM64, les téléphones-manettes (hors périmètre).

## 4. Le prototype Qt de l'ami (`E:\projet\AI 41\rasende-roboter`)

Prototype Qt 6 / QML d'environ 1 460 lignes, avec des données factices. Il compile et se lance avec Qt 6.11.2 (MinGW). Lancé et parcouru le 23/11/2026.

**À reprendre**
1. Structure : `qt_add_qml_module` dans CMake, style « Basic », couleurs du thème appliquées aux contrôles standards.
2. Singletons `Theme` (toutes les couleurs, mode jour et nuit), `Textes` (aucun texte en dur, français et anglais), `Reglages`.
3. Réglages mémorisés d'un lancement à l'autre (`Settings` de QtCore).
4. Panneau « Recherche de l'IA » : profondeur, positions explorées, barre de progression, meilleure solution.
5. Glissement animé des robots.
6. Solution de fin de manche en pastilles (« Rouge ↑ »).
7. `Accessible.name` sur les boutons à icône.
8. Taille du plateau multiple de 16 pour des traits nets.
9. Accueil avec un plateau en décor.
10. Le mode nuit, très réussi, avec un accent jaune.

**À corriger (lu dans le code)**
1. La logique du jeu est en QML (glissement, murs, collisions, victoire).
2. Le sablier tourne dès le début et repart à 30 s à chaque annonce.
3. Un seul champ d'annonce pour tout le monde, sans joueur ni heure.
4. On peut bouger les robots pendant la réflexion.
5. Pas de numéro sur les robots du plateau, tailles de texte fixes, contour de focus rouge (couleur d'un robot).
6. Réglages de son sans effet.
7. Navigation par écrans masqués au lieu de `StackView`.
8. Murs décrits autrement que dans le protocole de l'ancien projet.

**À corriger (vu en l'utilisant)**
1. Écran de jeu déséquilibré : le plateau laisse une bande vide à droite, le panneau de gauche est serré.
2. En mode nuit, le bloc central et le × de la cible se voient mal.
3. La fin de manche affiche « Solution » au-dessus des coups joués, même en cas d'échec.
4. Écran Défis : trois boutons identiques sur un grand vide.
5. Paramètres : libellés des boutons radio plus petits que le reste du texte.
6. Bouton « Terminer la manche » collé au chrono, facile à cliquer par erreur.

**Manque** : préparation (joueurs, touches), fin de partie, règles, pause.

Non testé : le clavier, l'agrandissement de la fenêtre, l'affichage au vidéoprojecteur.

## 5. Recherches sur l'état de l'art

**Architecture Qt** (guide officiel des bonnes pratiques Qt Quick)
- Séparer l'interface (QML) de la logique (C++).
- Garder le C++ ignorant du QML, en l'exposant par des types déclarés, des singletons et des modèles.
- Préférer les contrôles Qt Quick fournis, personnalisés, plutôt que des contrôles faits maison.

**Rendre l'IA compréhensible**
- « Explainable search » (H. Baier, CWI) : mettre l'arbre de recherche au centre de l'explication : les futurs possibles, leur évaluation, les choix entre eux.
- D'où l'idée de la preuve d'optimalité : avec IDA\*, chaque profondeur terminée prouve qu'aucune solution plus courte n'existe.

**Versions numériques existantes**
- Un solveur en ligne présenté sur BoardGameGeek permet de placer les robots à la souris, de choisir la cible et de partager la position par un lien. D'où l'idée d'un éditeur de position et d'un code de position.

**Accessibilité**
- Game Accessibility Guidelines : les 4 plaintes les plus fréquentes sont les touches non configurables, la taille du texte, le daltonisme et les sous-titres.
- Xbox Accessibility Guideline 101 : le texte doit pouvoir être agrandi jusqu'à 200 % sans perte de contenu.

## 6. Dessiner les pièces

**Contrainte de taille** : dans le prototype de l'ami, une case fait environ 34 px et un robot environ 23 px. Les détails fins disparaissent à cette taille.

**Ce que recommandent les guides de dessin pour le jeu vidéo** (Unity, tutoriels de sprites)
- **Test de la silhouette** : une pièce doit se reconnaître remplie d'une seule couleur. Sinon, la couleur ne la sauvera pas.
- **Langage des formes** : les ronds paraissent amicaux, les carrés solides, les triangles dynamiques.
- **Cohérence** : même niveau de simplification, même épaisseur de trait et même direction de lumière partout. Une seule pièce trop détaillée « sort » de l'ensemble.
- Deux niveaux de détail : une illustration riche quand la pièce est grande, une version simplifiée quand elle est petite.

**Outils Qt (vérifiés sur le PC le 23/11/2026)** : Qt 6.11.2 contient le module **VectorImage** (arrivé dans Qt 6.8), qui affiche un SVG dans Qt Quick, le module **Shapes**, et l'outil **`svgtoqml`**, qui convertit un SVG en composant QML. Les dessins restent nets à toutes les tailles. En passant par `svgtoqml`, les couleurs deviennent des propriétés réglables.

**Sources de dessins**
- Les dessiner nous-mêmes (Inkscape) : original et sans souci de droits.
- Kenney, packs « Board Game Icons » et « Robot pack » : licence CC0 (domaine public), utilisables comme inspiration ou point de départ.
- À éviter : les illustrations du jeu officiel, protégées.

## 7. Comment d'autres jeux représentent des robots (recherche du 23/11/2026)

- **RoboRally** (jeu de plateau, 2 à 8 joueurs) : chaque robot est une figurine avec **son nom et sa silhouette propres** (Squash Bot, Hulk X90, Zoom Bot, Spin Bot, Trundle Bot, Twonky…). Les joueurs les peignent ensuite à leur couleur. Le caractère vient de la forme, pas de la couleur.
- **Into the Breach** (tactique sur grille, interview de ses auteurs sur son interface) : sur une petite grille, une courte animation qui montre ce qui se passe vaut mieux que du texte (« montrer cette petite animation est mille fois plus efficace »), et le plateau devient illisible dès qu'on le surcharge d'indicateurs.
- **Dessins de brevet de robots-jouets** : un genre d'illustration bien établi (par exemple la planche de brevet du robot-jouet « Mr. Machine », reproduite en affiches). Des robots dessinés au trait, avec des repères numérotés, comme un brevet d'invention. C'est proche du plan d'ingénieur.
- **Le dessin technique se fait en vues séparées** (dessus, face, profil). Sur le plateau, on regarde d'en haut : c'est la **vue de dessus**. Dans une « fiche technique », on peut montrer les trois vues.

## 8. Pour aller plus loin que l'ancien plateau (recherche du 23/11/2026)

- **Poly Bridge** (jeu de construction de ponts) : on dessine d'abord son pont **comme un plan** (« blueprint »), puis on lance la simulation. C'est la même idée « planifier, puis exécuter » que notre style.
- **Animations et accessibilité** :
  - WCAG 2.2, critère 2.3.3 (niveau AAA) : proposer une version réduite de tout mouvement qui n'est pas essentiel au sens.
  - Apple (critères « Reduced Motion ») : désactiver ou remplacer les effets de rotation, de tourbillon (« vortex ») et les mouvements à plusieurs vitesses quand l'utilisateur demande moins de mouvement. Ne pas tout supprimer : une animation utile à la compréhension doit rester.
  - Webflow et Smashing Magazine : distinguer les animations **décoratives** (on les coupe) des animations **fonctionnelles** (on les remplace par un fondu ou un placement direct). Les petits mouvements et les fondus sont en général sans danger.
  - Game Accessibility Guidelines : proposer de couper les mouvements d'arrière-plan.
- **Into the Breach** (rappel de la section 7) : montrer l'effet d'une action par une courte animation plutôt que par du texte.

## 9. Analyse d'une partie et tests d'utilisabilité (recherche du 23/11/2026)

**Ce que font les échecs (Lichess)**
- Après une analyse par ordinateur, Lichess affiche une **courbe d'évaluation** de la partie et classe chaque coup : imprécision, erreur, gaffe.
- Le classement se fait par seuils sur la perte de chances de gain estimée : moins de 5 % = coup normal, 5 à 10 % = imprécision, 10 à 15 % = erreur, 15 % et plus = gaffe. Ce sont des **estimations** du moteur, discutées et recalibrées par la communauté (blog de « tolius » sur Lichess).
- Différence avec notre jeu : le solveur donne des distances **exactes** (le nombre minimal de coups restants). Une analyse coup par coup y est donc exacte, sans seuil ni estimation.

**Tester une interface avec peu de personnes**
- J. Nielsen (Nielsen Norman Group, 2000, d'après Nielsen et Landauer, INTERCHI 1993) : environ **5 personnes** suffisent à trouver environ 85 % des problèmes d'utilisabilité, **à condition** qu'un problème touche environ 31 % des utilisateurs. Il recommande plusieurs petits tests successifs plutôt qu'un gros.
- Les critiques (Woolrych et Cockton 2001 ; Spool et Schroeder 2001 ; J. Sauro, MeasuringU) : ce chiffre ne vaut que pour **découvrir** des problèmes fréquents. Il ne sert ni à comparer deux interfaces ni à mesurer des temps. Pour des problèmes plus rares, il faut plus de personnes.
- Conséquence pour nous : des **tests courts, répétés** (trois à cinq personnes à chaque fois), en corrigeant entre deux tests.

## 10. Les défis : ce que font les plateformes de problèmes (recherche du 23/11/2026)

- **Lichess, problèmes d'échecs** : chaque problème a un **classement** (de type Glicko, comme les joueurs), calculé à partir des réussites et échecs des joueurs. Plus le joueur monte, plus les problèmes proposés sont durs. Sources : forums Lichess (preuve faible, ce sont des discussions d'utilisateurs, pas une documentation officielle).
- Des joueurs y remarquent que deux problèmes de même longueur peuvent avoir des difficultés très différentes. **La longueur de la solution ne mesure qu'en partie la difficulté.**
- Pour nous, sans des milliers de joueurs, un classement de type Glicko n'est pas réaliste. On garde la longueur optimale comme mesure, en sachant qu'elle est imparfaite.

## 11. Son et musique (recherche du 23/11/2026)

**Ce que fait un jeu de réflexion reconnu : Mini Metro**
- La musique et les sons ont été conçus par Disasterpeace (Rich Vreeland), inspirés de la **musique minimaliste** (Philip Glass, Steve Reich).
- Le système est **procédural** : les sons naissent des événements du jeu. Il y a très peu de différence entre bruitages et musique.
- **Minimalisme** : la plupart des sons sont de légères variations d'une onde sinusoïdale.
- Les sons sont répartis dans le temps pour **éviter la surcharge sonore**. Quand le jeu est en pause, la musique devient la plus ambiante.

**Ce que dit la recherche sur la musique pendant une tâche de réflexion**
- *Journal of Cognition* (2023), « Should We Turn off the Music? Music with Lyrics Interferes with Cognitive Tasks » : la mémoire verbale et la mémoire visuelle sont nettement moins bonnes avec une **musique chantée** qu'en silence. La musique **instrumentale** (lo-fi) n'a eu qu'un effet faible et non probant.
- C'est l'**effet de la parole non pertinente** (« irrelevant speech effect », Colle et Welsh 1976 ; Salamé et Baddeley 1982) : la parole en arrière-plan gêne la mémoire de travail, et même des sons non verbaux peuvent la gêner (Jones et Macken 1993).
- Conséquence pour nous : **pas de musique chantée**, et une musique discrète pendant la réflexion.

**Sources de sons et de musiques libres**
- **Kenney, packs audio** : licence **CC0**, crédit non obligatoire. Bruitages d'interface, de clics et d'impacts cohérents entre eux.
- **Incompetech (Kevin MacLeod)** : morceaux sous **CC BY 4.0**, crédit **obligatoire** (format donné par le site : titre, « Kevin MacLeod (incompetech.com) », licence et lien).
- **Freesound** : licences **différentes selon chaque son** (CC0, CC BY, CC BY-NC…). Il faut garder pour chaque son l'adresse, l'auteur et la licence exacte.

**Outils Qt (vérifiés sur le PC le 23/11/2026)** : le module **QtMultimedia** (lecture de sons et de musiques) et les outils de traduction **lupdate**, **lrelease** et **Qt Linguist** sont installés avec Qt 6.11.2.

## 12. L'écran cible (recherche du 23/11/2026)

- **Steam Hardware & Software Survey, octobre 2026** : **1920 × 1080** est la définition d'écran principal la plus répandue chez les joueurs. Les suivantes : 2560 × 1440, 1920 × 1200, 2560 × 1600.
- **Vidéoprojecteurs d'enseignement** :
  - Epson et les guides d'achat éducation présentent le **WXGA 1280 × 800 (16:10)** comme une définition très courante en salle de classe ; le **XGA 1024 × 768 (4:3)** reste fréquent, car c'est longtemps la définition native des ordinateurs.
  - ViewSonic cite même le **SVGA 800 × 600** parmi les définitions populaires des vidéoprojecteurs d'enseignement, pour son prix.
  - Conséquence : il faut prévoir le pire cas (800 × 600) et **vérifier le vidéoprojecteur de la salle**.
- **Microsoft, points de rupture des applications Windows** (en pixels effectifs, c'est-à-dire après la mise à l'échelle de Windows) : petit jusqu'à 640, moyen de 641 à 1007, **grand à partir de 1008**. Fenêtres typiques en « grand » : 1024 × 640, 1366 × 768, 1920 × 1080. Microsoft recommande de concevoir en pixels effectifs.
  - Exemple : un écran 1920 × 1080 à 150 % offre 1280 × 720 pixels effectifs ; un 1366 × 768 à 125 % n'en offre que 1093 × 614.
- **Qt 6** est « Per-Monitor DPI Aware V2 » par défaut sous Windows : chaque écran garde sa propre mise à l'échelle, et une fenêtre déplacée vers le vidéoprojecteur s'adapte. La variable `QT_SCALE_FACTOR` permet de simuler une mise à l'échelle pour tester.
- **Lisibilité à distance, norme AVIXA DISCAS** (norme professionnelle de l'audiovisuel) : la taille d'image se calcule à partir du spectateur le plus éloigné et de la hauteur du plus petit élément à lire. L'outil Draper qui l'applique recommande un élément d'au moins **2 à 2,5 % de la hauteur de l'image**.

## 13. Vérification des six derniers groupes de choix (23/11/2026)

- **Traduction** : la documentation Qt (« Internationalization with Qt », « Localizing Applications ») décrit la chaîne officielle : `qsTr` dans le code, `lupdate` pour extraire les textes, Qt Linguist pour traduire, `lrelease` pour produire les fichiers chargés par le programme, et la commande CMake `qt_add_translations`. Elle gère les règles de pluriel de chaque langue.
- **Son et accessibilité** : les Game Accessibility Guidelines classent en niveau « basique » pour l'audition : « s'assurer qu'aucune information essentielle n'est transmise par le son seul » et « proposer des volumes ou des coupures séparés pour les effets, les voix et la musique ». Les Xbox Accessibility Guidelines (XAG 104) reprennent la première règle.
- **Couleur** : WCAG, critère 1.4.1 « Utilisation de la couleur » (niveau A) : la couleur ne doit pas être le seul moyen visuel de transmettre une information.
- **Animation** : parmi les 12 principes d'animation de Disney (F. Thomas et O. Johnston, *The Illusion of Life*, 1981), « follow through and overlapping action » : toutes les parties d'un objet ne s'arrêtent pas en même temps. L'Interaction Design Foundation en montre l'application aux interfaces.

## 14. Architecture du frontend (recherche du 23/11/2026)

**Documentation Qt, « Overview - QML and C++ Integration »**
- Pour donner des données ou des fonctions C++ au QML, il faut une classe dérivée de `QObject`. On l'expose surtout de deux façons : **type QML instanciable** ou **singleton**.
- Les **propriétés de contexte** (« context properties ») **sont à éviter**. Les plugins séparés écrits à la main ne sont **pas recommandés**.
- **Manipuler les objets QML depuis le C++ n'est pas recommandé**, sauf pour les tests et les prototypes : on perd la séparation entre l'interface et la logique.
- Rappel du guide des bonnes pratiques (section 5) : garder le C++ ignorant du QML, et lui « pousser » ses données par des propriétés requises ou des singletons.

**Outils Qt pour la qualité**
- **Qt Quick Test** : cadre de tests unitaires pour le QML (cas de test écrits dans un type `TestCase`, `import QtTest`).
- **qmllint** : avec `qt_add_qml_module`, chaque module reçoit une cible `<nom>_qmllint`, plus `all_qmllint` pour tout le projet. Elle **ne s'exécute pas toute seule** à chaque compilation : il faut la lancer (ou l'ajouter à l'intégration continue). Elle vérifie aussi nos types C++ grâce aux fichiers `.qmltypes` générés (Invisto, « QML modules in Qt 6 »).

**Architecture « ports et adaptateurs » (A. Cockburn, article original de 2005)**
- L'application communique avec l'extérieur par des **ports** (une conversation qui a un but). Pour chaque technologie extérieure, un **adaptateur** traduit vers le port.
- Plusieurs adaptateurs peuvent se brancher sur le même port, en particulier un **harnais de test** côté utilisateur et une **doublure en mémoire** côté données. Le bénéfice final : pouvoir faire tourner l'application **complètement isolée**, avec des adaptateurs de test.
- Cockburn conseille un **petit nombre de ports** (deux à quatre dans les cas rencontrés).

**Doublures de test (M. Fowler, d'après G. Meszaros, *xUnit Test Patterns*)**
- « Test double » est le terme général pour tout objet qui en remplace un vrai pendant les tests. Parmi les sortes : le *dummy*, le *stub*, le *spy*, le *mock* et le **fake**.
- Un **fake** a une **implémentation qui fonctionne**, mais avec un raccourci qui le rend impropre à la production (l'exemple classique est une base de données en mémoire). C'est exactement notre « fausse logique ».

## 15. Priorités et ordre de construction (recherche du 23/11/2026)

**MoSCoW (méthode DSDM, Agile Business Consortium)**
- Quatre catégories : **Must have** (indispensable), **Should have** (important), **Could have** (souhaitable), **Won't have this time** (pas cette fois).
- Règle d'équilibre : **les « Must » ne doivent pas dépasser environ 60 % de l'effort**, avec une réserve de « Could » d'environ 20 %. Au-delà de 60 %, le projet devient risqué, sauf si l'équipe, la technologie et l'environnement sont bien maîtrisés.
- La priorisation porte sur l'**effort**, pas sur le nombre de fonctions : il faut estimer l'effort de chaque catégorie et le comparer à la capacité de l'équipe.

**Le squelette qui marche (« walking skeleton », A. Cockburn)**
- « Une toute petite implémentation du système qui réalise une petite fonction de bout en bout. » Elle n'a pas besoin d'être complète, mais elle relie déjà les grandes parties entre elles.
- On construit ensuite par **tranches verticales** : chaque tranche ajoute une fonction complète, de l'écran jusqu'aux adaptateurs.

## Sources

- Règle officielle : riograndegames.com/wp-content/uploads/2013/02/RicochetRobots.pdf
- Bonnes pratiques Qt Quick : doc.qt.io/qt-6/qtquick-bestpractices.html
- Module Vector Image : doc.qt.io/qt-6/qtquick-vectorimage-qmlmodule.html ; billet « Vector Graphics in Qt 6.8 » : qt.io/blog/vector-graphics-in-qt-6.8
- Game Accessibility Guidelines : gameaccessibilityguidelines.com
- Xbox Accessibility Guideline 101 : learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/101
- H. Baier, « Explainable Search » : ir.cwi.nl/pub/30849/30849.pdf
- Solveur en ligne : boardgamegeek.com/thread/2197436
- Guide des styles graphiques de Unity : unity.com/blog/game-art-styles-guide
- Kenney Board Game Icons (CC0) : kenney.nl/assets/board-game-icons
- RoboRally : en.wikipedia.org/wiki/RoboRally ; figurines : boardgamegeek.com/image/458263/roborally
- Interface d'Into the Breach : rockpapershotgun.com/into-the-breach-interface-design
- Poly Bridge : en.wikipedia.org/wiki/Poly_Bridge_(video_game) ; hardcoregamer.com/reviews/review-poly-bridge/215737/
- WCAG 2.2, critère 2.3.3 : w3.org/WAI/WCAG22/Understanding/animation-from-interactions.html
- Apple, critères « Reduced Motion » : developer.apple.com/help/app-store-connect/manage-app-accessibility/reduced-motion-evaluation-criteria/
- Smashing Magazine, « Designing With Reduced Motion » : smashingmagazine.com/2020/09/design-reduced-motion-sensitivities/
- Lichess, classement des coups : lichess.org/@/tolius/blog/blunder-mistake-or-inaccuracy-how-does-lichess-decide/lGMJZrYw
- Nielsen, « Why You Only Need to Test with 5 Users » : nngroup.com/articles/why-you-only-need-to-test-with-5-users/
- Woolrych et Cockton, « Why and when five test users aren't enough » (2001) : researchgate.net/publication/200553185
- Sauro, « Why you only need to test with five users (explained) » : measuringu.com/five-users/
- Musique de Mini Metro : designingsound.org/2016/02/18/the-programmed-music-of-mini-metro-interview-with-rich-vreeland-disasterpeace/ ; disasterpeace.com/blog/mini-metro.postmortem ; en.wikipedia.org/wiki/Mini_Metro_(video_game)
- Musique et tâches cognitives : journalofcognition.org/articles/10.5334/joc.273 (aussi pmc.ncbi.nlm.nih.gov/articles/PMC10162369/)
- Incompetech, licences : incompetech.com/music/royalty-free/faq.html
- Guide des sources audio libres : app.cinevva.com/guides/free-sound-effects-music ; Kenney audio : kenney.nl/assets/category:Audio ; Freesound, FAQ des licences : freesound.org/help/faq/
- Steam Hardware & Software Survey : store.steampowered.com/hwsurvey
- Vidéoprojecteurs d'enseignement : epson.com/projector-guide-how-to-buy-a-projector-resolution ; viewsonic.com/library/education/purchasing-education-projector-look-for/ ; projectorreviews.com (guide 2021 des vidéoprojecteurs pour l'enseignement)
- Microsoft, points de rupture : learn.microsoft.com/en-us/windows/apps/design/layout/screen-sizes-and-breakpoints-for-responsive-design
- Qt, High DPI : doc.qt.io/qt-6/highdpi.html
- AVIXA DISCAS : avixa.org/resources/display-image-size-calculators/analytical-and-basic-decision-making-calculations ; Draper Projection Planner : draperinc.com/projectionscreens/projectionplanneriframe.aspx
- Qt, internationalisation : doc.qt.io/qt-6/internationalization.html ; doc.qt.io/qt-6.10/localization.html
- Game Accessibility Guidelines, audition : gameaccessibilityguidelines.com/ensure-no-essential-information-is-conveyed-by-sounds-alone/ ; gameaccessibilityguidelines.com/provide-separate-volume-controls-or-mutes-for-effects-speech-and-background-music/
- WCAG 2.2, critère 1.4.1 : w3.org/WAI/WCAG22/Understanding/use-of-color.html
- Principes d'animation appliqués aux interfaces : ixdf.org/literature/article/ui-animation-how-to-apply-disney-s-12-principles-of-animation-to-ui-design
- Qt, intégration QML et C++ : doc.qt.io/qt-6/qtqml-cppintegration-overview.html
- Qt Quick Test : doc.qt.io/qt-6/qtquicktest-index.html ; modules QML et qmllint : invisto.be/en/insights/introduction-to-qml-modules-in-qt6
- A. Cockburn, « Hexagonal architecture » (2005) : alistair.cockburn.us/hexagonal-architecture
- M. Fowler, « Test Double » : martinfowler.com/bliki/TestDouble.html ; « Mocks Aren't Stubs » : martinfowler.com/articles/mocksArentStubs.html
- MoSCoW, DSDM : agilebusiness.org/resource/what-is-moscow-prioritization/
- Walking skeleton : techleadhandbook.org/ways-of-working/walking-skeleton/ ; henricodolfing.ch/start-your-project-with-a-walking-skeleton/
- Brevets de robots-jouets : recherche « vintage toy robot patent drawing » (exemple : planche de brevet de « Mr. Machine », Ideal Toy Company)
