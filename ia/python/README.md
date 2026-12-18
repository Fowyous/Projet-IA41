# Solveurs Python

| Fichier | Rôle |
|---|---|
| `plateau.py` | Plateau commun : assemble les 4 faces depuis `logique/donnees/faces/`, lit la notation, applique les règles (glissade, diagonales, retour interdit en 1999, ricochet). |
| `bfs/` | BFS de peter-ceo. |
| `dfs/` | DFS itératif d'Elio24 ; `elagage.py` contient ses coupes propres au DFS. |
| `ida/` | IDA* de Fowyous (`IDARicochet.py`). |
| `astar/` | A* avec la carte des distances du jeu simplifié. |
| `test_solveurs.py` | Les quatre solveurs sur les mêmes positions. |

Protocole, lancement et tests : voir [`../README.md`](../README.md).
