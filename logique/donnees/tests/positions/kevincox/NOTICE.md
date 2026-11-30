# Positions de test de Kevin Cox

Fichiers repris tels quels du dépôt *ricochetrobots* de Kevin Cox,
https://gitlab.com/kevincox/ricochetrobots, commit `750b6153921637abfc8a0db578df60c917f2cdef`
(téléchargés le 23/10/2026, T12, choix C32).

Licence : Apache License 2.0. L'en-tête de licence de l'auteur est dans `LICENSE`. Le texte complet
de la licence est disponible à l'adresse https://www.apache.org/licenses/LICENSE-2.0.

À l'étape 1, seuls les 12 fichiers **sans barrières diagonales** (« mirrors ») avaient été retenus.
Les 17 fichiers **avec barrières** ont été ajoutés le 09/11/2026 (T3 de l'étape 8, C169), repris du
même commit, sans modification : 15 dans `solutions/` (le nom sans le préfixe `kevincox_solution_` du
cache de `outils/plateaux/telecharger.py`) et `games/11-mirrors`, `games/20-mirrors`.

| Dossier | Fichiers | Origine dans le dépôt |
|---|---|---|
| `solutions/` | `10`, `8`, `multi-move`, `multi-robot`, `simple`, `wrong-color` | `tests/solutions/` : position et solution optimale attendue |
| `solutions/` (barrières) | `2019-04-10_11`, `2019-04-10_8`, `2019-04-10_8_2`, `2019-04-10_9`, `2019-04-20_12`, `2019-04-20_12_2`, `2019-04-24_7`, `2019-05-03_9`, `4-wild-mirror-rebound`, `dont-stop-on-other-color-mirror`, `dont-stop-on-same-color-mirror`, `lowercase`, `many-mirror`, `mirror`, `self-ricochet` | `tests/solutions/` : idem |
| `games/` | `14-polymorphicprism-83`, `17`, `17-rotated`, `24-dhansel`, `25-umexcuseme`, `michael-fogleman` | `games/` : positions de référence (seule `michael-fogleman` donne sa solution) |
| `games/` (barrières) | `11-mirrors`, `20-mirrors` | `games/` : positions de référence, sans solution |

Aucun fichier n'a été modifié. Le format est lu par `rr::donnees::lirePartieKevinCox` (T12).

## Correspondance avec nos faces (T14, 23/10/2026)

Chaque grille a été comparée à nos 384 dispositions de 1999 (`test_references.cpp`). Faces dans
l'ordre des places : haut gauche, haut droite, bas droite, bas gauche.

| Fichier | Notre disposition | Murs d'écart | Explication |
|---|---|---|---|
| `games/24-dhansel` | `1A 4B 3B 2B` | 0 | identique |
| `games/25-umexcuseme` | `4B 3B 2B 1A` | 0 | identique (même plateau, tourné) |
| `games/michael-fogleman` | `4A 3B 2B 1A` | 2 | coin en L du vortex de 4A, en (7,5) : les données de Fogleman n'ont pas le vortex |
| `solutions/8` | `3A 2B 4A 1A` | 2 | coins en L de cibles, en (5,2) E et (6,12) S |
| `solutions/simple`, `multi-move`, `multi-robot`, `wrong-color` | `3A 2B 4A 1A` | 3 | idem, plus (14,12) S |
| `solutions/10`, `games/14-…`, `games/17`, `games/17-rotated` | aucune | 40 ou plus | plateaux de 2013 (faces C ou D), étape 8 |

## Correspondance avec nos faces de 2013 (T3 de l'étape 8, 09/11/2026)

Comparaison avec nos 6 144 dispositions de 2013 (`test_references.cpp`), murs et barrières :

| Fichier | Notre disposition | Murs d'écart | Barrières |
|---|---|---|---|
| `games/11-mirrors`, `games/20-mirrors`, `solutions/4-wild-mirror-rebound` | `3D 1D 4D 2D` | 0 | identiques |
| `solutions/mirror`, `2019-04-10_8`, `2019-04-10_11` | `2D 3D 1D 4D` | 2 (coins de cibles) | identiques |
| `solutions/2019-04-24_7` | `1D 3C 4C 2D` | 0 | identiques |
| `solutions/2019-05-03_9` | `2C 4C 1D 3C` | 1 (coin de cible) | identiques |
| `solutions/10`, `games/17` | `1A 3C 4C 2C` | 1 (coin de cible) | sans barrière |
| `solutions/2019-04-10_8_2`, `2019-04-10_9` | `2C 3D 1B 4D` | 0 | **une différente** : la bleue de 3D notée en (4,14) au lieu de (14,4) |
| `solutions/2019-04-20_12`, `2019-04-20_12_2` | `2D 3D 4D 1D` | 0 | **une différente** : la rouge de 4D en (13,14) notée « / » au lieu de « \ » |

Les deux barrières qui diffèrent sont des erreurs de ces fichiers : la photo des faces D (vérification L4,
`donnees/SOURCES.md`) et les grilles `11-mirrors` et `20-mirrors` donnent les nôtres. Les solutions de
ces fichiers restent valides sur leur propre grille, sur laquelle elles sont rejouées. Les autres
fichiers à barrières (`many-mirror`, `lowercase`, `self-ricochet`, `dont-stop-…`) sont des grilles
inventées pour les tests ; `games/14-polymorphicprism-83` et `games/17-rotated` ne correspondent à
aucune de nos dispositions (40 murs d'écart ou plus).

Les murs qui manquent dans les grilles de test sont des coins de cibles : ils figurent dans nos
3 sources (`outils/plateaux/rapport.md`) et dans les grilles `24-dhansel` et `25-umexcuseme`, qui
sont identiques aux nôtres. Nos données ne sont donc pas corrigées.

Conséquence : la solution de `solutions/8` (8 coups) s'appuie sur l'absence du mur E de (5,2) ; elle
est valide sur la grille de Kevin Cox (T13), mais pas sur notre plateau, où le robot bleu est arrêté
par ce mur au 6e coup (vérifié par `test_references.cpp`). Les autres solutions (Fogleman, 22 coups ; BGG, 24 coups sur `24-dhansel`)
sont valides sur nos plateaux, avec nos cibles.
