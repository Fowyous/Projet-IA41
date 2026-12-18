# Solveurs Prolog

| Fichier | Rôle |
|---|---|
| `plateau.pl` | Plateau commun : assemble les 4 faces depuis `logique/donnees/faces/`, lit la notation, applique les règles (glissade, diagonales, retour interdit en 1999, ricochet). |
| `bfs/` | BFS de peter-ceo. |
| `dfs/` | DFS itératif d'Elio24 ; `elagage.pl` contient ses coupes propres au DFS. |
| `ida/` | IDA* de Fowyous (`IDARicochet.pl`). |
| `astar/` | A* avec la carte des distances du jeu simplifié. |
| `test_solveurs.pl` | Les quatre solveurs sur les mêmes positions. |

Protocole, lancement et tests : voir [`../README.md`](../README.md).
