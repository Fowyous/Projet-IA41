# Sources des faces de plateau (`donnees/faces/`)

Fichier produit par `outils/plateaux/ecrire_faces.py` : ne pas modifier à la main.

## Le jeu

*Rasende Roboter*, d'Alex Randolph, © 1999 Hans im Glück. Les murs et les cibles sont ceux du jeu publié. L'éditeur ne publie aucune donnée : les faces viennent de relevés de passionnés, repris ici sous forme de coordonnées dans notre propre format, pour un projet d'école non commercial, avec citation des sources.

Les faces C et D (et les barrières diagonales des faces D) viennent des éditions suivantes (deuxième édition de 2003, éditions de 2013 d'ABACUSSPIELE et de Z-Man Games, d'après DriftingDroids) ; le projet les nomme « édition 2013 ». Les faces A et B servent aux deux éditions.

## Relevés utilisés

| Source | Fichier, version | Licence | Rôle |
|---|---|---|---|
| DriftingDroids (smack42) | `Board.java`, commit `1a0864ca3b2e1206f9f22c7fe93c58a972c09984` | GPL-3.0 (seules les coordonnées sont reprises, pas le code) | base des faces (C17) |
| Ricochet (M. Fogleman) | `model.py`, commit `b571f46d35e04f1582acd0043661cd2fca7b260e` | aucune licence déclarée : seules les coordonnées sont lues, pour vérification | confirmation indépendante |
| ricochetrobots (K. Cox) | `quarter.rs`, commit `750b6153921637abfc8a0db578df60c917f2cdef` | Apache-2.0 | couleurs de marque ; murs identiques à DriftingDroids sur les 16 faces, donc pas une confirmation indépendante (C15) ; **seule source des barrières diagonales** (DriftingDroids les a omises : `board_sides_C_D.txt`) |

Recoupement détaillé : `outils/plateaux/rapport.md`.

## Faces et marques

La couleur de marque vient de Kevin Cox seul : **à vérifier sur la boîte**. Les faces C et D n'ont qu'une source pour leurs cibles (DriftingDroids) et pour leurs barrières (Kevin Cox). **Vérifiées sur images le 08/11/2026** (L4 de l'étape 8) : photo BoardGameGeek n° 44564 (faces D, disposition 1D 4D 3D 2D) et capture d'un logiciel n° 666446 (faces C, disposition 4C 1C 3C 2C) ; les 34 cibles (case, couleur, forme, coin de murs) et les 8 barrières (case, couleur, sens) concordent. Les images ne sont pas versionnées.

| Face | Marque |
|---|---|
| 1A | vert |
| 1B | vert |
| 1C | vert |
| 1D | vert |
| 2A | bleu |
| 2B | bleu |
| 2C | bleu |
| 2D | bleu |
| 3A | rouge |
| 3B | rouge |
| 3C | rouge |
| 3D | rouge |
| 4A | jaune |
| 4B | jaune |
| 4C | jaune |
| 4D | jaune |

## Arbitrages

| Face | Case | Retenue | Justification | Preuve |
|---|---|---|---|---|
| 4A | (7,5) | DriftingDroids | Fogleman omet le vortex (la règle de 1999 compte 17 cibles) : il ne s'agit pas d'une valeur contraire | position d'après DriftingDroids ; murs identiques chez Kevin Cox (non indépendant) ; preuve primaire à confirmer (E5) |
| 4B | (3,7) | DriftingDroids | Fogleman omet le vortex (la règle de 1999 compte 17 cibles) : il ne s'agit pas d'une valeur contraire | position d'après DriftingDroids ; murs identiques chez Kevin Cox (non indépendant) ; preuve primaire à confirmer (E5) |
