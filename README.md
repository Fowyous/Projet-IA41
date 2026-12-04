# Rasende Roboter

Le jeu de société **Rasende Roboter** (*Ricochet Robots*, Alex Randolph) en application de bureau, avec des
adversaires IA. Projet du module **AI41** (UTBM, 2026).

![Une démonstration en cours : le robot rouge a joué deux coups, le cartouche suit les annonces.](docs/frontend/captures/tranche-5/partie-demonstration-1280x800.png)

Quatre ou cinq robots glissent sur un plateau de 16 × 16 cases jusqu'au premier obstacle. À chaque manche, une cible
est tirée ; le premier joueur qui annonce une solution lance le sablier, et la plus petite annonce démontre la
sienne. Les règles des éditions **1999** et **2013** (barrières diagonales, cinquième robot) sont toutes deux jouables.

---

## Sommaire

- [État du projet](#état-du-projet)
- [Organisation du dépôt](#organisation-du-dépôt)
- [Prérequis](#prérequis)
- [Démarrage rapide (Windows)](#démarrage-rapide-windows)
- [Compiler avec CMake](#compiler-avec-cmake)
- [Lancer les tests](#lancer-les-tests)
- [Architecture](#architecture)
- [Contribuer](#contribuer)
- [Documentation](#documentation)
- [Licences et crédits](#licences-et-crédits)

---

## État du projet

| Partie | État |
|---|---|
| **Logique du jeu** (`logique/`) | Terminée : règles 1999 et 2013, 16 faces de plateau, tirage, notation des positions, déroulement complet d'une partie. Testée et conforme aux solutions publiées. |
| **Application** (`frontend/`) | Terminée hors IA : parties entre joueurs, préparation, pause, fin de partie, Atelier (édition libre du plateau), règles animées, paramètres, son, français et anglais. |
| **IA** (`ia/`) | À écrire : solveurs Python et Prolog. En attendant, l'application utilise un solveur de démonstration qui ne connaît que des positions de test. |

Ce qui reste en dépendance de l'IA (écran Défis, analyse détaillée d'une manche) est listé dans
[`docs/logique/reste-pour-ia.md`](docs/logique/reste-pour-ia.md).

## Organisation du dépôt

```
.
├── logique/            Bibliothèque C++20 du jeu, sans dépendance (règles, données, déroulement) + tests
│   ├── regles/         Plateau, robots, déplacements, jugement d'une solution
│   ├── donnees/        Les 16 faces (JSON), assemblage, notation, tirage, validation
│   └── partie/         Déroulement d'une partie : annonces, sablier, démonstrations, fin
├── frontend/           Application Qt 6 / QML (écrans, modèles de vue, adaptateurs, son) + tests
├── ia/                 Solveurs de l'équipe IA
│   ├── python/
│   └── prolog/
├── docs/
│   ├── logique/        Règles officielles sourcées, décisions de conception, passation pour l'IA
│   └── frontend/       Décisions de l'interface, notes de conception, captures
├── CMakeLists.txt      Construit tout le projet (logique + application)
└── CMakePresets.json   Préréglages : « windows » (jeu complet) et « logique » (logique seule)
```

## Prérequis

| Pour… | Il faut |
|---|---|
| **la logique seule** (tout système) | Un compilateur C++20 (g++ 10+, clang 13+, MSVC 2022, MinGW 13) et CMake 3.21+. Aucune bibliothèque à installer : doctest est fourni. |
| **le jeu complet** (Windows) | **Qt 6.8 ou plus récent** pour MinGW 64 bits (testé avec Qt 6.11.2), avec les modules Qt Quick, Qt Quick Controls, Qt Quick Shapes, Qt Multimedia et Qt Linguist, ainsi que le MinGW, CMake et Ninja fournis par l'installateur de Qt. |

> **Windows : choisir un chemin court** pour le clone (par exemple `C:\rasende-roboter`). Les fichiers générés par Qt
> allongent les chemins, et au-delà de 260 caractères la compilation échoue.

## Démarrage rapide (Windows)

```powershell
git clone https://github.com/Fowyous/Projet-IA41.git C:\rasende-roboter
cd C:\rasende-roboter\frontend
.\lancer.ps1            # trouve Qt dans C:\Qt, compile la logique et le jeu, puis lance le jeu
```

| Commande | Effet |
|---|---|
| `.\lancer.ps1` | Compile et lance le jeu |
| `.\lancer.ps1 -Tests` | Compile et lance les tests de l'application |
| `.\lancer.ps1 -Qt "D:\Qt\6.11.1\mingw_64" -Mingw "D:\Qt\Tools\mingw1310_64"` | Qt installé ailleurs que dans `C:\Qt` |

Si Windows refuse d'exécuter le script : `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned` (une seule fois).
L'application démarre dans la langue choisie dans ses Paramètres, sinon dans celle de Windows ; `--langue en` ou
`--langue fr` la force.

## Compiler avec CMake

**Le jeu complet, depuis la racine (Windows, Qt 6.11.2 dans `C:\Qt`)** :

```powershell
$env:PATH = "C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;" + $env:PATH
cmake --preset windows
cmake --build --preset windows
.\build\windows\frontend\rasende_roboter.exe
```

Pour une autre version de Qt, adapter les chemins de `CMakePresets.json`, ou passer
`-DCMAKE_PREFIX_PATH=<dossier de Qt>` à la configuration.

**La logique seule (Linux, macOS, WSL)** :

```bash
cmake --preset logique
cmake --build --preset logique
```

Chaque partie se construit aussi depuis son propre dossier : voir [`logique/README.md`](logique/README.md) (préréglages
MinGW et Linux, commande MSVC) et [`frontend/README.md`](frontend/README.md).

## Lancer les tests

```powershell
ctest --preset windows       # jeu complet : 3 suites de la logique + 13 de l'application
```

```bash
ctest --preset logique       # logique seule : règles, données, déroulement
```

- **Logique** (doctest) : déplacements et barrières, jugement d'une solution, faces et assemblage, notation, tirage,
  validation, déroulement d'une partie, et **conformité** à 23 solutions publiées (positions de Kevin Cox et Michael
  Fogleman, solution à 24 coups de BoardGameGeek).
- **Application** (Qt Test) : tests de contrat (les mêmes tests sur une doublure et sur la vraie logique), modèles de
  vue, traductions, et écrans QML pilotés au clavier et à la souris, hors écran, à 800 × 600 et 1280 × 800.
- **Intégration continue** : la logique est compilée et testée sous Linux à chaque envoi et à chaque pull request
  (`.github/workflows/ci.yml`).

Un avertissement du compilateur fait échouer la construction de la logique : elle compile sans avertissement avec
g++ (Linux), MinGW et MSVC.

## Architecture

**La logique** (`logique/`) est le modèle du jeu écrit par Elio et Fowyous, corrigé et complété (chaque changement
est justifié dans [`docs/logique/journal-des-modifications.md`](docs/logique/journal-des-modifications.md)). Le temps
passe par une `Horloge` remplaçable, ce qui rend les parties reproductibles et testables. Deux bibliothèques :

1. `rr::model` : `Plateaux` (glissades et déviations), `Jeux` et `Tour` (déroulement complet : réflexion, sablier,
   démonstration, résultat, fin, pause), `Coup` passé à `ExecuteurCoup`, qui le fait juger par le `RuleEngine` et ses
   règles avant de l'appliquer ; `verifierSolution` juge une solution entière.
2. `rr::donnees` : les 16 faces sourcées, l'assemblage des quarts, la notation d'une position, le tirage et la
   validation.

**L'application** (`frontend/`) suit une architecture *ports et adaptateurs* : les écrans QML n'affichent que ce que
leur donnent des modèles de vue C++, qui ne parlent qu'à deux interfaces, `PortJeu` (la logique) et `PortSolveur`
(l'IA). L'adaptateur `LogiqueReelle` branche la vraie logique ; des doublures servent aux tests.

**L'IA** (`ia/`) tourne dans des programmes séparés que l'application lance et avec lesquels elle échange des messages
JSON : Python et Prolog sont traités de la même façon, et un solveur se teste seul (voir [`ia/README.md`](ia/README.md)).

## Contribuer

- **`main`** : la version stable. On n'y pousse pas directement : tout y arrive par une **pull request relue et
  validée**.
- **`developpement`** : la branche de travail commune. Chacun y pousse ses ajouts (ou part d'une branche à son nom),
  puis ouvre une pull request vers `main`.

Le détail (branches, messages de commit, tests à faire passer, conventions de code) est dans
[`CONTRIBUTING.md`](CONTRIBUTING.md).

## Documentation

| Document | Contenu |
|---|---|
| [`docs/logique/recherche-regles-officielles.md`](docs/logique/recherche-regles-officielles.md) | Les règles des livrets 1999 et 2013, sourcées, avec les points ambigus |
| [`docs/logique/brainstorming.md`](docs/logique/brainstorming.md) | Les décisions de conception de la logique (B1 à B12) et son architecture |
| [`docs/logique/reste-pour-ia.md`](docs/logique/reste-pour-ia.md) | Ce que la logique offre à l'IA, et ce qui reste à faire |
| [`docs/frontend/decisions-frontend.md`](docs/frontend/decisions-frontend.md) | Les 45 décisions de l'interface, avec leurs raisons |
| [`docs/frontend/notes-conception.md`](docs/frontend/notes-conception.md) | Recherches et sources de l'interface |
| [`frontend/README.md`](frontend/README.md) | Les dessins, les écrans, les choix de l'interface en détail |
| [`logique/README.md`](logique/README.md) | La bibliothèque de logique en détail |

## Licences et crédits

| Élément | Auteur | Licence |
|---|---|---|
| doctest 2.5.3 (`logique/externe/doctest/`) | Viktor Kirilov | MIT |
| Positions de conformité (`logique/donnees/tests/positions/kevincox/`) | Kevin Cox | Apache-2.0 (voir `NOTICE.md`) |
| Bruitages (`frontend/ressources/sons/`) | Kenney (kenney.nl) | CC0 |
| Musique des menus « Dance Field » | centurionofwar (OpenGameArt) | CC0 |

*Rasende Roboter* est un jeu d'Alex Randolph, édité par Hans im Glück. Les plateaux de ce projet sont décrits d'après
le jeu pour un usage pédagogique ; le dessin, les robots et les écrans sont originaux.
