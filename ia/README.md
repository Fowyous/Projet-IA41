# IA : les solveurs

Ce dossier accueille les solveurs du projet. Chaque algorithme existe en Python 3 et en Prolog (SWI-Prolog) :

| Algorithme | Python | Prolog | Auteur |
|---|---|---|---|
| BFS (largeur) | [`python/bfs/`](python/bfs/) | [`prolog/bfs/`](prolog/bfs/) | peter-ceo |
| DFS itératif | [`python/dfs/`](python/dfs/) | [`prolog/dfs/`](prolog/dfs/) | Elio24 |
| IDA* | [`python/ida/`](python/ida/) | [`prolog/ida/`](prolog/ida/) | Fowyous |
| A* | [`python/astar/`](python/astar/) | [`prolog/astar/`](prolog/astar/) | Pierre Damien Nadjak |

Les règles du jeu et la lecture d'une position sont écrites **une seule fois par langage**, dans
[`python/plateau.py`](python/plateau.py) et [`prolog/plateau.pl`](prolog/plateau.pl). Tous les solveurs les partagent.
Les quatre trouvent une solution **la plus courte** ; ils diffèrent par le nombre d'états qu'ils examinent.

## Ce que fait un solveur

Il reçoit une position (plateau, robots, cible) et cherche la plus courte suite de coups qui amène le bon robot sur
la cible, en respectant les règles du jeu : glissade jusqu'au premier obstacle, ricochet obligatoire, barrières
diagonales en 2013. Les règles de référence sont celles de la logique : [`docs/logique/recherche-regles-officielles.md`](../docs/logique/recherche-regles-officielles.md)
et [`docs/logique/brainstorming.md`](../docs/logique/brainstorming.md) (décisions B1 à B12).

## Comment il parle au jeu

Chaque solveur est un **programme séparé**, que l'application lance. Ils échangent des messages JSON, **une ligne par
message**, par l'entrée et la sortie standard (décision 7, [`docs/frontend/decisions-frontend.md`](../docs/frontend/decisions-frontend.md)).
Les huit solveurs parlent le même protocole :

```
jeu → solveur     {"type":"version"}
solveur → jeu     {"type":"version", "name":"A*", "language":"Python", "protocol":1}
jeu → solveur     {"type":"solve", "position":"1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:R-hexagone",
                   "maxDepth":30, "timeLimit":60}
solveur → jeu     {"type":"progress", "depth":4, "explored":15230}
solveur → jeu     {"type":"solution", "moves":[["R","O"],["R","S"]], "optimal":true, "explored":68, "depth":8, "timeMs":12}
jeu → solveur     {"type":"stop"}
solveur → jeu     {"type":"no_solution", "reason":"arret", "explored":..., "depth":..., "timeMs":...}
solveur → jeu     {"type":"error", "message":"cible absente de ce plateau : R-cercle"}
```

- `position` est la notation de la logique ; `maxDepth` (30 par défaut) et `timeLimit` en secondes (60) sont facultatifs.
- Un coup est `[robot, direction]` : robot `R`, `V`, `B`, `J` ou `N`, direction `N`, `E`, `S` ou `O`.
- `reason` vaut `aucune`, `profondeur`, `temps` ou `arret`.
- Pour `progress`, `depth` est la profondeur terminée (BFS, DFS), la limite de f (IDA*) ou le plus grand f atteint (A*).

Lancement, depuis ce dossier `ia/` :

```
python python/astar/astar.py                     # protocole JSON
python python/astar/astar.py "1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:R-hexagone"
swipl -q -g main -t halt prolog/astar/astar.pl   # protocole JSON
swipl -q -g main -t halt prolog/astar/astar.pl -- "1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:R-hexagone"
```

Remplacer `astar/astar` par `bfs/bfs`, `dfs/dfs` ou `ida/IDARicochet` pour les autres solveurs.

## Tests

```
cd python && python -m unittest test_solveurs -v         # les 4 solveurs Python
cd python/bfs && python -m unittest test_bfs -v          # dont la solution publiée en 24 coups
cd prolog && swipl -g run_tests -t halt test_solveurs.pl  # les 4 solveurs Prolog
```

Les tests vérifient, sur des positions de 1999 et de 2013 (ricochet, diagonales, vortex), que chaque solution a la
longueur la plus courte et qu'elle se rejoue avec les règles du plateau commun.

## De quoi partir

- **Les plateaux** : les 16 faces sont décrites en JSON dans [`logique/donnees/faces/`](../logique/donnees/faces/), lisibles
  depuis Python comme depuis Prolog.
- **Une position** s'écrit en une ligne (notation de la logique), par exemple
  `1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:J-triangle`.
- **Des solutions publiées pour vérifier un solveur** : [`logique/donnees/tests/positions/`](../logique/donnees/tests/positions/).
- **Ce qui est prêt et ce qui reste** : [`docs/logique/reste-pour-ia.md`](../docs/logique/reste-pour-ia.md).

Les contributions passent par la branche `developpement` et une pull request (voir [`CONTRIBUTING.md`](../CONTRIBUTING.md)).
