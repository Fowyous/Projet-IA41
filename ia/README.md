# IA : les solveurs

Ce dossier accueille les deux solveurs du projet, écrits par l'équipe IA :

| Dossier | Langage |
|---|---|
| [`python/`](python/) | Python 3 |
| [`prolog/`](prolog/) | Prolog (SWI-Prolog) |

## Ce que fait un solveur

Il reçoit une position (plateau, robots, cible) et cherche la plus courte suite de coups qui amène le bon robot sur
la cible, en respectant les règles du jeu : glissade jusqu'au premier obstacle, ricochet obligatoire, barrières
diagonales en 2013. Les règles de référence sont celles de la logique : [`docs/logique/recherche-regles-officielles.md`](../docs/logique/recherche-regles-officielles.md)
et [`docs/logique/brainstorming.md`](../docs/logique/brainstorming.md) (décisions B1 à B12).

## Comment il parle au jeu

Chaque solveur est un **programme séparé**, que l'application lance. Ils échangent des messages JSON, **une ligne par
message**, par l'entrée et la sortie standard (décision 7, [`docs/frontend/decisions-frontend.md`](../docs/frontend/decisions-frontend.md)).
Exemple d'échange, dont le format exact sera fixé avec l'équipe interface :

```
jeu → solveur     {"type":"solve", "board":{...}, "robots":{...}, "target":{...}}
solveur → jeu     {"type":"progress", "depth":4, "explored":15230}
solveur → jeu     {"type":"solution", "moves":[["red","up"],["blue","left"]]}
jeu → solveur     {"type":"stop"}
```

Un solveur se teste donc seul, dans un terminal, sans l'application.

## De quoi partir

- **Les plateaux** : les 16 faces sont décrites en JSON dans [`logique/donnees/faces/`](../logique/donnees/faces/), lisibles
  depuis Python comme depuis Prolog.
- **Une position** s'écrit en une ligne (notation de la logique), par exemple
  `1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:J-triangle`.
- **Des solutions publiées pour vérifier un solveur** : [`logique/donnees/tests/positions/`](../logique/donnees/tests/positions/).
- **Ce qui est prêt et ce qui reste** : [`docs/logique/reste-pour-ia.md`](../docs/logique/reste-pour-ia.md).

Les contributions passent par la branche `developpement` et une pull request (voir [`CONTRIBUTING.md`](../CONTRIBUTING.md)).
