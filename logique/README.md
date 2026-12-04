# Logique du jeu Rasende Roboter

Le modèle du jeu, les données des plateaux et le déroulement d'une partie, en C++20, testés. La partie IA (solveurs) n'est pas ici : ce qu'elle trouve et ce qui lui reste est dans [`../docs/logique/reste-pour-ia.md`](../docs/logique/reste-pour-ia.md).
Choix et architecture : [`../docs/logique/brainstorming.md`](../docs/logique/brainstorming.md) ; règles officielles : [`../docs/logique/recherche-regles-officielles.md`](../docs/logique/recherche-regles-officielles.md).

## Organisation

Le modèle du jeu est celui d'Elio et Fowyous (`model/`) : mêmes classes, mêmes noms, corrigé et complété. Chaque
changement est justifié dans [`../docs/logique/journal-des-modifications.md`](../docs/logique/journal-des-modifications.md).

| Dossier | Contenu |
|---|---|
| `model/` | Le modèle (`rr::model`) : `Plateaux`, `Case`, `Pion`, `Cible`, `Couleur`, `Forme`, `Directions`, `Diagonale` ; `Jeux`, `Tour`, `Joueur`, `PointsJoueurs`, `Entree` ; `Coup` et `Mouvement` ; `ExecuteurCoup` et ses applicateurs (`executeurCoups/`) ; `RuleEngine` et une `Rule` par refus possible (`rules/`) ; `Regles` et `ReglagesChrono` par édition, `Horloge` (avec pause), `Alea` (aléa portable) ; `verifierSolution` (jugement d'une solution hors partie). |
| `tests/` | Tests du modèle (doctest) : défauts corrigés, copies, plateau et barrières, réflexion, démonstration, fin et pause, vérification, types. `banc.h` monte une partie avec une horloge manuelle. |
| `donnees/` | Les 16 faces de plateau (`faces/*.json`, sources dans `faces/SOURCES.md`), leur assemblage en `Plateaux`, le contrôle des invariants ; notation (référence) d'une position et pose sur les faces ; validation d'une position (Atelier) ; tirage reproductible. Dépend du modèle. |
| `donnees/tests/positions/` | Positions publiées pour la conformité : Kevin Cox (Apache-2.0, `kevincox/NOTICE.md`), solution à 24 coups de BoardGameGeek. Lues par un support de test (`tests/conformite/`), hors de la bibliothèque. |
| `outils/generer_faces.ps1` | Génère `donnees/src/faces_donnees.cpp` depuis les fichiers JSON (à relancer seulement si une face change). |
| `externe/doctest/` | doctest 2.5.3, un seul en-tête (licence MIT, `LICENSE.txt`). |
| `cmake/` | Avertissements stricts (`-Werror`, `/WX`) pour notre code. |

Une partie se joue ainsi : `Jeux` (joueurs, plateau, règles, horloge), puis chaque action du joueur est un `Coup`
(annonce ou mouvements) passé à `ExecuteurCoup::executer`, qui le fait juger par les règles puis l'applique s'il est
valide. Le temps avance par `Jeux::avancerEtatTour` (fin du sablier, délai de démonstration…).

**Conformité :** les 7 solutions de Kevin Cox et Fogleman, ses 15 solutions à barrières et la solution à 24 coups de BoardGameGeek sont rejouées case par case par `Plateaux::deplacer` et jugées VALIDE par `verifierSolution` au nombre de coups publié ; les 8 grilles publiées de 1999 et 14 de 2013 sont retrouvées parmi nos dispositions, écarts expliqués. **Portabilité :** compilé sans avertissement et testé avec MinGW 13.1, MSVC 19.51 (`/W4 /WX /permissive-`) et g++ 15.2 sous Linux ; une graine donne la même position avec les trois (test de référence).

**Fidélité des données :** l'empreinte FNV-1a des faces générées est identique à celle de l'ancien moteur (`0xd9b2cc01fc016c5a` pour 1999, `0xc1d92d20968818c4` pour les 16 faces), et les 384 plateaux de 1999 et 6 144 de 2013 passent tous le contrôle (17 cibles dont 1 vortex, chaque symbole une fois, cibles en coin, diagonales hors des cibles).

Deux bibliothèques CMake : `rr::model`, puis `rr::donnees`. Le frontend s'en sert par son adaptateur
(`frontend/src/adaptateurs/logique_reelle/`).

## Compiler et tester

Windows, avec le MinGW de Qt :

```powershell
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;" + $env:PATH
cmake --preset mingw-debug
cmake --build --preset mingw-debug
ctest --preset mingw-debug
```

Windows, avec MSVC (Visual Studio 2022 ou plus récent), depuis une invite « x64 Native Tools » :

```bat
cmake -S . -B build/msvc-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=cl
cmake --build build/msvc-debug
ctest --test-dir build/msvc-debug
```

Linux (g++ 10 ou plus récent) :

```bash
cmake --preset linux-debug && cmake --build --preset linux-debug && ctest --preset linux-debug
```

Un avertissement du compilateur fait échouer la construction (`-DRR_AVERTISSEMENTS_BLOQUANTS=OFF` pour l'éviter le temps d'un essai).
