# Logique du jeu Rasende Roboter

Règles, données des plateaux et déroulement d'une partie, en C++20, testés. La partie IA (solveurs) n'est pas ici.
Choix et architecture : [`../docs/logique/brainstorming.md`](../docs/logique/brainstorming.md) ; règles officielles : [`../docs/logique/recherche-regles-officielles.md`](../docs/logique/recherche-regles-officielles.md).

## Organisation

| Dossier | Contenu |
|---|---|
| `regles/` | Couche 1 : le cœur pur (directions, plateau, déplacements, jugement d'une solution). Ne dépend de rien. |
| `externe/doctest/` | doctest 2.5.3, un seul en-tête (licence MIT, `LICENSE.txt`). |
| `cmake/` | Avertissements stricts (`-Werror`, `/WX`) pour notre code. |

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
