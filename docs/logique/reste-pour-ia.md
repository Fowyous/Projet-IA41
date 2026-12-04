# Ce qui reste pour l'IA

État au 30/11, à la fin de la finalisation de la logique (tranches T0 à T8). La logique et sa jonction avec le
frontend sont terminées ; ce document dit à l'équipe IA ce qu'elle trouve, et ce qui reste à faire.

## Ce qui est prêt

- **Le modèle** (`logique/model`, C++20, sans dépendance) : plateau (`Plateaux`), pions, glissade et déviation par
  les barrières de 2013 (`Plateaux::trajet`), arrivées possibles d'un pion (`destinationsPossibles`), jugement d'une
  solution (`verifierSolution` → `Verdict` : VALIDE, COUP_NUL, REBOND_INTERDIT, PION_INCONNU, CIBLE_NON_ATTEINTE,
  SANS_RICOCHET, COUPS_EN_TROP). Options par édition dans `Regles` (ricochet obligatoire, rebond, « exactement N »
  en 2013).
- **Les données** (`logique/donnees`) : les 16 faces sourcées (`faces/*.json`, lisibles depuis Prolog ou Python),
  l'assemblage d'un plateau, la **notation** d'une position (exemple :
  `1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:R-hexagone`), le tirage reproductible et la validation.
- **Le déroulement d'une partie** (`Jeux`, `Tour`, `ExecuteurCoup` du modèle) : annonces, sablier, démonstrations,
  résultat, pause, fin.
- **Les références de conformité** : 23 solutions publiées (Kevin Cox et Fogleman, BoardGameGeek) jugées VALIDE au
  nombre de coups publié (`donnees/tests/positions/`). Elles servent aussi de jeu d'essai pour un solveur.
- **Le frontend** joue sur cette logique (1999 et 2013). Son solveur est encore une doublure qui ne connaît que des
  positions de test : sur un vrai plateau, il répond « pas de solution ».

## Ce qui reste (équipe IA)

1. **Les solveurs** (Prolog et Python), programmes séparés qui dialoguent en JSON sur l'entrée et la sortie
   standard avec le frontend (décision 7 du frontend, format à fixer avec nous) : `solve`, `progress`,
   `solution`, `stop`, `version`. Un solveur se teste seul dans un terminal.
2. **La position d'entrée** : la notation ci-dessus plus les faces JSON suffisent à reconstruire le plateau. Une
   solution proposée peut être jugée par `verifierSolution` (le frontend le fera à la jonction).
3. **Les progrès par profondeur** (escalier de recherche, preuve d'optimalité), la **table des distances**
   (carte des distances), la **distance exacte** depuis une position intermédiaire (analyse d'une manche) : voir
   « Les besoins du frontend envers l'IA » dans `docs/frontend/decisions-frontend.md`.
4. **Les niveaux de l'IA adversaire** (facile, moyen, difficile) et le moment où elle annonce. Le frontend a un
   relais provisoire (`ModeleIA`) : il sera revu avec vous.
5. **La banque de défis** (positions, longueur et solution optimales) pour l'écran Défis : à produire avec un
   solveur optimal.

## Côté frontend, à la jonction avec l'IA

- Remplacer le faux solveur par le client des solveurs (`QProcess`, JSON) derrière le port `PortSolveur`.
- Le port Jeu ne transmet pas encore la raison d'un coup refusé en partie (par exemple `REBOND_INTERDIT` en
  1999) : le coup est simplement ignoré. À ajouter si l'écran doit l'expliquer.

## Points tranchés à confirmer par le groupe

- **Tirage en 1999** : les pions peuvent être posés sur une case cible (le livret de 1999 dit « cases libres »).
  En 2013, ils évitent les cibles (« sans symbole de cible »). Voir la règle 1b de
  `recherche-regles-officielles.md`.
- **Annonce répétée** : redire le même nombre est refusé (`ANNONCE_PAS_PLUS_BASSE`). Le message affiché, « on ne
  peut que baisser son annonce », reste juste. La doublure du frontend l'acceptait sans effet.
- **Fin de manche** : après le résultat, la partie attend « Manche suivante » (le temps d'analyser, décision 20 du
  frontend). Une fin de réflexion sans annonce passe par un résultat « personne n'a réussi ». L'enchaînement
  automatique reste possible par l'option `ReglagesChrono::mancheSuivante`.
- **Noms de la couche partie** : `EtatPartie` et `Manche` au lieu de `Jeux` et `Tour` (raison dans
  `brainstorming.md`, section 4).

## Où écrire le code de l'IA

Dans `ia/python/` et `ia/prolog/` (un dossier par solveur, voir `ia/README.md`). Les contributions passent par la
branche `developpement` et une pull request vers `main` (voir `CONTRIBUTING.md`).
