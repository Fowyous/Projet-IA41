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
- Un plateau modifié dans l'Atelier (cibles, murs ou barrières déplacés) n'a pas de notation. Le jeu envoie alors
  `board` à la place de `position`, avec le plateau entier :
  `{"edition":1999, "walls":[256 masques], "diagonals":[{"x":3,"y":5,"robot":"V","sens":"/"}], "robots":[[x,y],...], "target":{"x":9,"y":4,"robot":"R"}}`.
  Une case est `y*16 + x` (ligne 0 en haut). Le masque d'une case a un bit par mur (N = 1, E = 2, S = 4, O = 8).
  Les robots sont dans l'ordre R V B J (N). `"robot": null` désigne le vortex. Il est lu par `lire_plateau` (`plateau.py`,
  `plateau.pl`), et `lire_demande` choisit entre notation et plateau : c'est la seule ligne changée dans chaque solveur.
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

## Ce qui a été fait sur les solveurs de l'équipe

Le principe : **garder les algorithmes de chacun**, n'écrire les règles du jeu qu'une fois par langage, et compléter
ce qui manquait pour que chaque solveur respecte toutes les règles et parle au jeu.

### BFS de peter-ceo : algorithme gardé tel quel

- Repris de la branche `developpement`, avec ses commits.
- Son module de règles est devenu le **plateau commun** de tous les solveurs : `python/plateau.py` et
  `prolog/plateau.pl`. Il assemble les 4 faces depuis `logique/donnees/faces/`, lit la notation et applique les
  règles (glissade, diagonales, retour interdit en 1999, ricochet, vortex).
- Rangé dans `python/bfs/` et `prolog/bfs/`, qui importent le plateau commun.
- Petites corrections du protocole :
  - un message `solve` sans `position` renvoie une erreur au lieu d'arrêter le solveur (Python et Prolog) ;
  - le BFS Prolog efface les demandes d'arrêt une fois traitées.

### DFS itératif d'Elio24 : algorithme gardé tel quel

- Repris de la branche `ajout-dfs`, avec son commit.
- Son DFS avait sa propre copie des règles (`plateau_dfs.py` et `plateau_dfs.pl`). Il utilise maintenant le
  plateau commun, comme le BFS.
- Ses coupes propres au DFS sont gardées sans changement dans `python/dfs/elagage.py` et `prolog/dfs/elagage.pl` :
  - les rayons de chaque case ;
  - les zones d'où la cible reste atteignable en 1, 2 ou 3 coups ;
  - le choix du robot quand il reste peu de coups.
- Fins de ligne passées en LF, comme le demande `.gitattributes`.
- Vérifié : mêmes solutions et même nombre d'états qu'avant le changement de plateau.

### IDA* de Fowyous : code gardé et complété

L'algorithme d'origine (`IDARicochet.py`, `IDARicochet.pl`) était juste, mais il jouait une version simplifiée du
jeu. Il pouvait rendre des solutions invalides, par exemple 2 coups sans ricochet là où il en faut 5. Ses fonctions
et ses noms sont gardés. Voici ce qui a été **ajouté**, dans les deux langages :

| Manque | Ajout |
|---|---|
| Ricochet obligatoire | L'état garde, pour chaque robot gagnant, les axes parcourus (vertical, horizontal). Le but demande les deux : `estBut`. |
| Diagonales de 2013 | `glisser` dévie le robot sur une diagonale d'une autre couleur et traverse celles de sa couleur. Un coup qui s'arrête sur une diagonale ou qui tourne en rond est refusé. |
| Heuristique fausse en 2013 | `calcHeuristicTotal` suit aussi les diagonales, avec une carte par couleur de robot. Sur la cible sans ricochet, h vaut 2 : le robot doit repartir puis revenir. |
| Retour immédiat en 1999 | `prochainMouves` refuse que le même robot reparte aussitôt d'où il vient. |
| Cible vortex | Plusieurs robots gagnants : h est le minimum sur ces robots. |
| Robot bloqué par lui-même | `estBloque` ne compte plus la case de départ du robot qui glisse. |
| Direction des coups déviés | Chaque noeud garde le coup qui y mène : `cheminVersDirections` rend la direction de départ. |
| Entrée et protocole | `noeudDepuisPosition` construit la racine depuis le plateau commun. Le protocole JSON est le même que pour les autres solveurs, avec profondeur maximale, limite de temps et arrêt. |

### A* : ajouté en Python et en Prolog

- Dans `python/astar/` et `prolog/astar/`, sur le plateau commun.
- L'heuristique est la carte des distances du **jeu simplifié** :
  - le robot gagnant, seul, peut s'arrêter sur n'importe quelle case de sa glissade ;
  - les valeurs sont calculées par un BFS à l'envers depuis la cible, en suivant les diagonales.
- La file est triée par f, puis g décroissant, puis ordre d'arrivée. Le but est testé à la sortie de la file.

### Vérification

- `python/test_solveurs.py` et `prolog/test_solveurs.pl` passent les quatre solveurs de chaque langage sur les
  mêmes positions de 1999 et 2013 (ricochet, diagonales, vortex). `python/bfs/test_bfs.py` rejoue la solution
  publiée en 24 coups.
- Comparaison sur 200 positions tirées au hasard, dont 187 ont une solution en 9 coups au plus :
  - **aucune solution fausse ni trop longue**, chacune rejouée avec les règles du plateau commun ;
  - avec une limite de 30 s par position, seuls des dépassements de temps : IDA* 27 fois sur 187 en Python et
    20 fois sur 56 en Prolog, DFS 2 et 3 fois, BFS Prolog 6 fois, A* jamais.
- L'IDA* est le plus lent, car il ne mémorise pas les états déjà vus. C'est sa façon de chercher, gardée telle
  quelle.
- Pas encore testé : le lancement depuis l'application Qt, qui n'appelle pas encore les solveurs.

## De quoi partir

- **Les plateaux** : les 16 faces sont décrites en JSON dans [`logique/donnees/faces/`](../logique/donnees/faces/), lisibles
  depuis Python comme depuis Prolog.
- **Une position** s'écrit en une ligne (notation de la logique), par exemple
  `1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:J-triangle`.
- **Des solutions publiées pour vérifier un solveur** : [`logique/donnees/tests/positions/`](../logique/donnees/tests/positions/).
- **Ce qui est prêt et ce qui reste** : [`docs/logique/reste-pour-ia.md`](../docs/logique/reste-pour-ia.md).

Les contributions passent par la branche `developpement` et une pull request (voir [`CONTRIBUTING.md`](../CONTRIBUTING.md)).
