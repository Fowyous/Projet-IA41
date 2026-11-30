# Logique du jeu Rasende Roboter

Règles, données des plateaux et déroulement d'une partie, en C++20, testés. La partie IA (solveurs) n'est pas ici.
Choix et architecture : [`../docs/logique/brainstorming.md`](../docs/logique/brainstorming.md) ; règles officielles : [`../docs/logique/recherche-regles-officielles.md`](../docs/logique/recherche-regles-officielles.md).

## Organisation

| Dossier | Contenu |
|---|---|
| `regles/` | Couche 1 : le cœur pur. Cases, cibles, plateau ; pions (`Etat`), coups, options de règle par édition ; déplacements (glissade, barrières diagonales de 2013, coups possibles, `destinationsPossibles`) ; jugement d'une solution (`verifier`, verdicts), avec le `RuleEngine` de l'équipe pour les règles de chaque coup. Ne dépend de rien. |
| `donnees/` | Couche 2 : les 16 faces de plateau (`faces/*.json`, sources dans `faces/SOURCES.md`), leur assemblage en plateau, le contrôle des invariants. |
| `outils/generer_faces.ps1` | Génère `donnees/src/faces_donnees.cpp` depuis les fichiers JSON (à relancer seulement si une face change). |
| `externe/doctest/` | doctest 2.5.3, un seul en-tête (licence MIT, `LICENSE.txt`). |
| `cmake/` | Avertissements stricts (`-Werror`, `/WX`) pour notre code. |

**Fidélité des données :** l'empreinte FNV-1a des faces générées est identique à celle de l'ancien moteur (`0xd9b2cc01fc016c5a` pour 1999, `0xc1d92d20968818c4` pour les 16 faces), et les 384 plateaux de 1999 et 6 144 de 2013 passent tous le contrôle (17 cibles dont 1 vortex, chaque symbole une fois, cibles en coin, diagonales hors des cibles).

Chaque couche est une bibliothèque CMake (`rr::regles`, puis `rr::donnees` et `rr::partie`), avec ses tests dans son dossier `tests/`.

## Compiler et tester

Windows, avec le MinGW de Qt :

```powershell
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;" + $env:PATH
cmake --preset mingw-debug
cmake --build --preset mingw-debug
ctest --preset mingw-debug
```

Linux (g++ 10 ou plus récent) :

```bash
cmake --preset linux-debug && cmake --build --preset linux-debug && ctest --preset linux-debug
```

Un avertissement du compilateur fait échouer la construction (`-DRR_AVERTISSEMENTS_BLOQUANTS=OFF` pour l'éviter le temps d'un essai).
