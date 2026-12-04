# Journal des modifications du modèle

Le modèle du jeu a été écrit par Elio et Fowyous dans `src/model` (dernier état : commit `4c45315`).
Il est repris dans `logique/model/` : **mêmes classes, mêmes noms, même architecture** (`Plateaux`,
`Case`, `Pion`, `Cible`, `Coup`, `Tour`, `Jeux`, `RuleEngine` et ses `Rule`, `ExecuteurCoup` et ses
applicateurs). Rien n'a été supprimé : le code est corrigé là où il était faux et complété là où il manquait.

Ce journal donne, pour chaque changement, ce qu'il y avait, ce qu'il y a maintenant, la raison, et le test qui
le prouve (`logique/tests/`). `git log --follow logique/model/<fichier>` montre l'historique complet de chaque
fichier, auteurs d'origine compris.

**Retiré :** la vue SFML (`src/view/`, `src/main.cpp`, la police) : l'application est désormais le frontend Qt
(`frontend/`).

## 1. Les défauts relevés à l'exécution

Chaque défaut a d'abord été reproduit par un test qui échouait sur le code d'origine (`tests/test_defauts.cpp`).

| # | Fichier | Avant | Après | Raison |
|---|---|---|---|---|
| 2 | `Tour.cpp` | `pasMouvesPropose()` rendait `!joueurs.empty()` | `joueurs.empty()` | La méthode était inversée par rapport à sa documentation (« vrai si aucun joueur n'a proposé ») |
| 3 | `Tour.cpp` | `getTempsEcoule()` passait en `choixRoute` si `ecoule <= 0`, donc dès le début | Passage quand `ecoule >= Tour::DUREE_SABLIER` (60 s) | Le sablier doit d'abord s'écouler (livrets 1999 et 2013) |
| 4 | `Tour.cpp` | `ajoutJoueur` insérait avec `lower_bound` | `upper_bound` | À égalité, `lower_bound` plaçait le dernier arrivé devant ; les règles donnent la priorité au premier qui a annoncé |
| 5 | `PointsJoueurs.cpp` | `int pointsTotal;` | `int pointsTotal = 0;` | Variable lue sans être initialisée : comportement indéfini, le score pouvait être faux. Le test passait parfois par hasard sur l'ancien code |
| 6 | `Plateaux.h/.cpp` | `destinationsPossibles(x, y)` seule | Ajout de `destinationsPossibles(pion, x, y)` ; la version d'origine reste | Simulé ailleurs, un pion se bloquait contre sa propre case réelle. La nouvelle version le retire de sa case le temps de la simulation |
| 7 | `Jeux.h/.cpp` | Aucun moyen d'ajouter un joueur : `prochainTour()` levait toujours une exception | `Jeux::ajouterJoueur(nom)`, qui refuse un nom déjà pris | Le commentaire de `Joueur.h` prévoyait déjà ce contrôle « à la classe Jeux pour ajoutJoueur » |
