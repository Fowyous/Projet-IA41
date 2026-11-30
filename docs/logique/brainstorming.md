# Finaliser la logique du jeu : brainstorming et décisions à valider

30/11/2026. Travail local (branche `logique/finalisation`, sans push) : le dépôt du groupe n'est touché qu'à la fin. La partie IA (solveurs) est hors champ.

**But :** une logique complète et testée, branchée sur le frontend Qt, pour qu'il ne reste que l'IA à écrire.

## 1. Ce qu'on a sur la table

| Source | Ce qu'elle apporte | Limites |
|---|---|---|
| **Dépôt du groupe** (`src/model`, ~1 000 lignes) | Glissement correct (`Plateaux::deplacer`), `destinationsPossibles`, découpage `RuleEngine` + applicateurs, noms connus de l'équipe | 8 défauts confirmés à l'exécution, aucun test, pas de plateau, 3 formes, pas de noir, une solution = un seul robot, pas de phases |
| **Ancien projet** `E:\projet\rasende-roboter` (32 500 lignes) | Moteur complet et prouvé : `rr::regles` (693 + 827 lignes de tests), `rr::partie` (2 216 + 2 595), `rr::donnees` (1 184 + 1 357 : 16 faces sourcées, assemblage, notation), conformité aux positions publiques de Kevin Cox et BGG, 176 choix de conception écrits (C1-C176), édition 2013 | C++23 (`std::expected`), MSVC ARM64, vcpkg, doctest, nlohmann-json ; beaucoup de choses hors champ (manettes, journal, défis, IA) |
| **Frontend Qt** (`PortJeu`, doublures, tests de contrat `tst_port_*`) | Le contrat exact dont les écrans ont besoin, et des tests prêts à rejouer sur la vraie logique | Écrit contre une doublure |
| **Recherches** (`recherche-rasende-roboter.md` de l'ancien projet, et la contre-vérification web en cours) | Règles officielles 1999 et 2013, avec sources | — |

**Constat clé :** les types du frontend (couleurs rouge, vert, bleu, jaune, noir ; formes cercle, triangle, carré, hexagone, vortex ; murs codés N=1 E=2 S=4 O=8) sont **ceux de l'ancien moteur**. Le dépôt du groupe, lui, en diffère (CROIX, TRIANGLE, LUNE ; pas de noir ; murs en 4 booléens).

## 2. Les questions et les options

### B1. Stratégie de code (la décision principale)

| Option | Pour | Contre |
|---|---|---|
| **A. Corriger leur code en place** | L'équipe reconnaît tout son code | Il faut presque tout réécrire de toute façon (coups multi-robots, phases, formes, données) ; aucun test pour s'appuyer ; le résultat resterait le plus fragile |
| **B. Importer l'ancien moteur tel quel** (`rr::regles`, `rr::donnees`, `rr::partie`) | Le plus rapide et le plus sûr : déjà testé et conforme | Le code de l'équipe disparaît ; C++23 et deux dépendances ; beaucoup de code hors champ (journal, absents, manettes) à retirer |
| **C. Reconstruire dans leur dépôt, avec leurs noms** (`Plateaux`, `Pion`, `Cible`, `Jeux`, `Tour`, `Coup`, `RuleEngine`), en reprenant les règles tranchées, les algorithmes, les données et **les tests** de l'ancien projet, test d'abord | L'équipe retrouve son architecture ; seul le nécessaire ; tests portés dès le début ; C++20 sans dépendance obligatoire | Plus long que B ; à chaque portage, risque de réintroduire un bug déjà corrigé (atténué par les tests portés) |

**Recommandation : C.** C'est le seul choix qui laisse à l'équipe un code qu'elle reconnaît, tout en profitant de ce qui est déjà prouvé.

**Décidé le 30/11/2026 : le juste milieu.** On reconstruit l'architecture. On reprend ce qui est bon dans l'ancien moteur, et ce qui est bon dans le code de l'équipe. Objectif : un travail professionnel, scientifique et de qualité (chaque règle sourcée, chaque comportement testé, conformité aux positions publiques).

**Décidé aussi le 30/11/2026 :** B2 vraies faces sourcées ; B3 édition 2013 après 1999 ; B6 C++20 + doctest.

### B2. Données des plateaux

- **Vraies faces** (16 faces de l'ancien projet, relevées par la communauté, coordonnées dans notre format, sources citées dans `SOURCES.md`, projet d'école non commercial)
- **Plateaux maison** (décision 38 actuelle du frontend, prise pour la doublure)

**Recommandation : vraies faces**, avec `SOURCES.md`. Ce sont elles qui rendent les positions publiques (tests de conformité) et le vrai jeu possibles. La décision 38 du frontend portait sur la doublure.

### B3. Édition 2013 (5 robots, noir, barrières diagonales)

**Recommandation : dès maintenant.** Règles, données et cas de test existent dans l'ancien projet, et le frontend dessine déjà 2013. Ordre : 1999 de bout en bout, puis 2013.

### B4. Règles du déroulement (livrets ; contre-vérification web : `recherche-regles-officielles.md`)

La contre-vérification confirme le tableau ci-dessous, sauf un point : **« exactement » ou « au plus »**. Le livret officiel de 2013 (Rio Grande Games) dit qu'en annonçant 9, on affirme réussir « in exactly 9 moves » (vérifié le 30/11/2026) ; les règles de 1999 et 2004 disent « égal ou inférieur ». L'ancien projet appliquait « au plus » partout.

| Cas | Proposition |
|---|---|
| Réflexion | Libre jusqu'à la première annonce ; sablier de 60 s ensuite (préréglage Classique) |
| Annonces | Plusieurs par joueur, jamais à la hausse pour soi ; toutes gardées |
| Égalité d'annonces | Option : 1999 « le moins de jetons, puis l'ordre des annonces » ; 2013 « ordre des annonces » |
| Démonstration | Plus petite annonce d'abord ; au plus le nombre annoncé ; n'importe quels robots ; le robot de la cible (n'importe lequel pour le vortex) doit **s'arrêter** dessus |
| Ricochet obligatoire | Oui : le robot actif tourne au moins une fois |
| Rebond (repartir d'où l'on vient) | Option : interdit en 1999, autorisé en 2013 (ambiguïté de la traduction de 1999) |
| Échec | Robots remis en place, annonceur suivant ; personne : la cible retourne dans la pioche |
| Après une réussite | Les robots restent où ils sont ; le gagnant prend le jeton |
| Fin | 8 / 6 / 5 jetons pour 2 / 3 / 4 joueurs, 17 au-delà ; égalité finale = victoire partagée |
| Situation bloquée | Sablier automatique après 5 min sans annonce |

### B5. Temps

- **Cœur pur** : chaque action est datée (millisecondes depuis le début de la partie), et les échéances sont calculées. Pas d'horloge lue dans la logique, donc des tests déterministes et une pause exacte (comme l'ancien `appliquer(etat, instant, action)`).
- **Adaptateur** : une horloge système pour le jeu, simulée pour les tests (le `PortJeu` du frontend a déjà `maintenantMs` et `actualiser`).

**Recommandation : cœur pur + horloge remplaçable.**

### B6. Outils

| Point | Options | Recommandation |
|---|---|---|
| Norme C++ | 17 (dépôt du groupe), 20 (frontend), 23 (ancien) | **C++20** : compris par g++ 10+ (Linux de l'équipe), MinGW 13 (Qt) et MSVC ; erreurs en `std::optional` et codes, sans `std::expected` |
| Tests | doctest, GoogleTest, Catch2, QtTest | **doctest** (un seul en-tête, déjà utilisé par l'ancien projet), lancé par `ctest` |
| Données des faces | JSON + nlohmann-json, ou tables C++ générées | **Tables C++ générées depuis les JSON** de l'ancien projet : aucune dépendance |
| Compilation | — | Bibliothèque `logique` séparée de la vue SFML ; avertissements stricts |

### B7. Messages de refus

**Recommandation : des codes** (enum + nom stable), traduits par le frontend (décision 40), plus une case en cause quand il y en a une.

### B8. Périmètre de « logique finie »

**Dedans :** plateau et faces, déplacements (1999, 2013), vérification d'une solution, tirage d'une position, déroulement complet d'une partie (annonces, sablier, démonstration, échec, pause, fin), notation et référence d'une position (Atelier), validation d'une position modifiée, adaptateur `PortJeu` dans le frontend, tests de contrat rejoués sur la vraie logique.

**Dehors :** solveurs et IA (adversaires, arbitre, indices, banque de défis), manettes, journal de partie, profils.

**Frontière avec l'IA :** la logique expose de quoi l'IA a besoin (position, `simuler`, coups possibles, vérification d'une solution, notation) **sans rien écrire de l'IA**.

### B9. Format de la référence d'une position

- **Notation de l'ancien projet** (`1999 | 1A 2B 3A 4B | R:4,1 V:12,3 B:0,15 J:9,9 | cible:B-triangle`) : lisible, contient le plateau
- **Format compact du frontend** (`99-12A53CDD-RK53`) : court, mais sans les faces

**Recommandation : notation de l'ancien projet**, éventuellement en version compacte. La référence doit contenir le plateau, sinon elle ne désigne pas une position.

## 3. Décisions (30/11/2026)

| # | Décision |
|---|---|
| B1 | Juste milieu : architecture reconstruite ; on reprend ce qui est bon dans l'ancien moteur et dans le code de l'équipe |
| B2 | Vraies faces sourcées (16 faces, `SOURCES.md`) |
| B3 | Édition 2013 incluse, après 1999 |
| B4 | Règles des livrets ; **« au plus » en 1999, « exactement » en 2013** et **égalité : moins de jetons puis ordre en 1999, ordre des annonces en 2013**, toutes deux en options de règle |
| B5 | Cœur pur (actions datées en millisecondes) et horloge remplaçable *(par défaut, aucune source ne diverge)* |
| B6 | C++20 + doctest, lancés par `ctest` ; faces en tables C++ |
| B7 | Refus par codes, traduits par le frontend *(par défaut)* |
| B8 | Périmètre de la section B8 : il ne restera que les solveurs et le comportement de l'IA |
| B9 | Référence = notation avec faces de l'ancien projet |
| B10 | (1/12) Une déviation par une barrière diagonale compte comme le ricochet obligatoire : le pion change bien de direction à 90° ; les livrets sont muets (`recherche-regles-officielles.md`, contradictions et silences) |
| B11 | (1/12) 2013, « exactement N » : un pion qui arrive sur la cible avant le N-ième coup n'a pas encore gagné ; le joueur continue et doit y finir pile au N-ième coup (lecture littérale du livret) |
| B12 | (1/12) Égalité de jetons en fin de partie : victoire partagée dans les deux éditions (livret 2013 ; 1999 muet) |

## 4. Architecture cible

Quatre couches, chacune une bibliothèque CMake qui ne dépend que des précédentes. Les noms de l'équipe sont gardés quand le concept est le même.

```
 frontend Qt ──► adaptateur PortJeu (dans le dépôt du frontend)
                        │
   ┌────────────────────▼─────────────────────┐
   │ 3. partie   EtatPartie (déroulement pur), Manche, Joueur,
   │             Annonce, actions datées, refus par codes, horloge
   ├──────────────────────────────────────────┤
   │ 2. donnees  faces 1999/2013 (tables), assemblage des quarts,
   │             notation (référence), tirage et validation d'une position
   ├──────────────────────────────────────────┤
   │ 1. regles   Case, Directions, Couleur, Forme, Cible, Pion,
   │             Plateau (+ constructeur), Etat, Coup, trajet/glissade,
   │             destinationsPossibles, RuleEngine + règles → verdict
   └──────────────────────────────────────────┘
        ▲ l'IA (hors champ) n'utilise que les couches 1 et 2
```

| Concept | Code de l'équipe | Ancien moteur | Retenu |
|---|---|---|---|
| Coordonnée | `Case` (case avec murs et pion) | `Case` (coordonnée sur 1 octet) | `Case` = coordonnée ; les murs vivent dans le plateau |
| Plateau | `Plateaux` (murs en booléens, murs posés des deux côtés) | `Plateau` immuable + `ConstructeurPlateau` (4 bits par case) | `Plateau` + constructeur ; l'idée « un appel pose les deux côtés » de l'équipe est gardée |
| Robot | `Pion` | `Couleur` dans un `Etat` | `Pion` (nom de l'équipe) pour l'API ; positions groupées dans un `Etat` compact pour l'IA |
| Déplacement | `deplacer`, `destinationsPossibles` | `trajet`, `glissade`, `coupsPossibles` | `trajet` (segments, diagonales) ; `destinationsPossibles` garde son nom, corrigé (le pion ne se bloque plus sur lui-même) |
| Jugement d'une solution | `RuleEngine` + `Rule` | `verifier` → `Verdict` | `RuleEngine` de l'équipe, dont chaque règle rend un code du verdict de l'ancien moteur |
| Partie | `Jeux`, `Tour`, `Coup`, `ExecuteurCoup` + applicateurs | `nouvelle`, `appliquer(etat, instant, action)` | `EtatPartie` (valeur pure, sans horloge) et `Manche` : **écart aux noms de l'équipe**, consigné en T8 (30/11). `Jeux` et `Tour` gardaient l'horloge et des pointeurs vers les joueurs ; le déroulement pur (B5) en fait d'autres objets, et « manche » est le mot des livrets et du frontend. `appliquer` choisit l'applicateur de l'action (le découpage de l'équipe), comme `ExecuteurCoup` |
| Scores | `PointsJoueurs` | jetons par joueur | jetons dans `Joueur` |

**Preuves de qualité attendues :** tests unitaires de chaque comportement ; conformité aux 8 solutions publiées (Kevin Cox, BGG) et aux 15 positions à barrières ; tests de contrat du frontend rejoués sur la vraie logique ; compilation sans avertissement avec g++ (Linux), MinGW et MSVC.

## 5. Ordre de réalisation (après validation)

1. T0 : bibliothèque, CMake, doctest, `ctest`
2. T1 : plateau, faces, assemblage (1999)
3. T2 : déplacements et coups possibles
4. T3 : vérification d'une solution
5. T4 : notation, tirage et validation d'une position
6. T5 : déroulement d'une partie
7. T6 : édition 2013
8. T7 : adaptateur `PortJeu`, tests de contrat du frontend, partie complète à l'écran
9. T8 : revue, documents, liste de ce qui reste pour l'IA

Chaque tranche : tests d'abord, conformité aux positions publiques dès T3.
