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

## 2. Copies, mémoire et coups refusés

Tests : `tests/test_surete.cpp`.

| Fichier | Avant | Après | Raison |
|---|---|---|---|
| `Coup.h/.cpp` (défaut 1) | Membre `Joueur& joueur` ; constructeur de copie et `operator=` déclarés mais jamais écrits | `std::reference_wrapper<Joueur>` ; copie et affectation par défaut | Copier un coup provoquait une erreur à l'édition de liens, et un membre référence rend toute réaffectation impossible. `getJoueur()` rend toujours un `Joueur&` |
| `Entree.h/.cpp` | `Joueur&` | `std::reference_wrapper<Joueur>`, plus `getNbTour()` | Même raison : une entrée doit pouvoir être copiée avec les points |
| `PointsJoueurs.h/.cpp` | `std::vector<Entree*>` libérées par le destructeur | `std::vector<Entree>` | `Jeux` copie ses points : les deux copies libéraient les mêmes entrées (double libération) |
| `rules/RuleEngine.h/.cpp` | `std::vector<Rule*>` libérées par le destructeur | `std::vector<std::unique_ptr<Rule>>`, copie interdite, déplacement permis ; `addRule(Rule*)` est gardée et prend possession comme avant | `ExecuteurCoup::operator=` faisait `ruleEngine = RuleEngine()` : la copie implicite des pointeurs, puis la destruction du temporaire, libérait les règles encore utilisées |
| `executeurCoups/ExecuteurCoup.h/.cpp` | Applicateurs en pointeurs nus ; `operator=` réinstallait deux règles sur trois ; un coup invalide était affiché puis **appliqué quand même** | `installer()` unique, utilisé par le constructeur et `operator=` ; `executer()` rend le `ResultatVerification` et n'applique que les coups valides | Une règle ne servait à rien si le coup refusé était joué quand même ; `RegleAnnonceUnique` disparaissait après une affectation |
| `executeurCoups/*.h` | Pas de garde d'inclusion ; `appliquer` privée | Gardes `#ifndef` ; `appliquer` publique | Inclure deux fois l'en-tête redéfinissait la classe |
| `ApplicateurChoixChemin.cpp` | `enregistrerVictoire()` puis `prochainTour()` | `enregistrerVictoire()` seul | `enregistrerVictoire` passe déjà au tour suivant : on sautait un tour |
| `rules/RegleMouvementsMax.cpp` | Comparait le chemin à `coup.getNbMouves()` | Compare au nombre annoncé dans le tour (`Tour::getNbMouvesAnnonce`) | Un coup de route ne porte pas de nombre annoncé : la valeur lue n'était jamais initialisée |
| `Jeux.h/.cpp` | `std::vector<Joueur*>` et `std::vector<Tour*>` libérés à la main ; la copie gardait des annonces et des points pointant vers les joueurs de l'original ; `operator=` jamais écrit | `std::vector<std::unique_ptr<Joueur>>`, `std::vector<Tour>` ; copie et affectation qui font désigner aux tours et aux points les joueurs de la copie ; `getJoueurs()` | Une copie dont les annonces désignent les joueurs d'une autre partie donne un gagnant faux, ou un accès à un joueur détruit |

## 3. Avertissements du compilateur

Le modèle et ses tests se compilent désormais avec les mêmes avertissements que le reste du projet, bloquants
(`-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Wold-style-cast`, `/W4` sous MSVC).
Changements faits pour cela, sans effet sur le comportement :

- paramètres renommés quand ils masquaient un membre : `Case(int colonne, int ligne)`, `Cible(Couleur c, Forme f,
  bool estLeBut)`, `Pion(Couleur c)`, `Entree(int tour, Joueur& gagnant)`, `Joueur(std::string n)`,
  `Tour(Cible b)`, et ceux de `Coup.cpp` ;
- indices de tableau convertis explicitement (`static_cast<std::size_t>`), par exemple dans `Case::aMur` et
  `Plateaux::getCase`.

## 4. Types du jeu et plateau complets

Tests : `tests/test_plateaux.cpp` (déplacements et barrières, portés de nos tests de la logique précédente).

| Fichier | Avant | Après | Raison |
|---|---|---|---|
| `Couleur.h` | 4 couleurs et `MULTICOLORE` | Ajout de `NOIR`, et de `COULEURS_PIONS` (ordre R, V, B, J, N) | L'édition 2013 a un 5e robot, noir. L'ordre sert à la notation d'une position et au frontend |
| `Forme.h` | `CROIX`, `TRIANGLE`, `LUNE` | Ajout de `CERCLE`, `CARRE`, `HEXAGONE`, `VORTEX` ; les trois d'origine restent | Les 16 faces du jeu portent cercle, triangle, carré et hexagone, plus le vortex. Aucune face livrée n'utilise `CROIX` ni `LUNE` (à confirmer avec l'équipe) |
| `Directions.h` | L'énumération seule | Ajout de `opposee()`, `estVerticale()`, `TOUTES_LES_DIRECTIONS` | Utilisées par le rebond et le ricochet |
| `Diagonale.h` (nouveau) | — | `Pente` (`MONTANTE`, `DESCENDANTE`) et `Diagonale{pente, couleur}` | Les barrières diagonales de l'édition 2013 |
| `Cible.h` | Couleur, forme, `but` | Ajout de `Cible::vortex()`, `estVortex()`, `accepte(couleur)`, `memeSymbole()`, `operator==` | Le vortex (`MULTICOLORE`) accepte tous les pions, comme le prévoyait déjà `Pion::doitAllerCible` |
| `Pion.h` | — | `operator==` | Comparer des pions dans les tests et le plateau |
| `Case.h` | Murs, pion, cible | Ajout de la barrière diagonale (`getDiagonale()`), de `getMurs()` (4 bits : NORD=1, EST=2, SUD=4, OUEST=8) et de `operator==` | Le format en bits est celui des faces et du frontend |
| `Plateaux.h/.cpp` | Bord fermé ; `deplacer` ignorait tout obstacle autre que murs et pions | Bloc central fermé dès la construction ; `trajet()` (segments du déplacement) ; barrières diagonales dans la glissade ; `retirerPion`, `retirerCible`, `ajouterDiagonale`, `getCibles`, `getPions`, `estDansPlateau`, `estBlocCentral`, `operator==` ; `placerPion` refuse le bloc central et les cases à barrière | Livret 2013 : une barrière d'une autre couleur dévie le robot d'un quart de tour, celle de sa couleur se traverse, et aucun robot ne s'arrête sur une barrière. Les 4 cases centrales ne reçoivent jamais de robot. `deplacer` garde son contrat : `false` et rien ne bouge si le coup est nul |
| `Coup.h/.cpp` | Un seul pion par coup de route | Ajout de `Mouvement{pion, direction}` et du constructeur `Coup(joueur, mouvements)` ; les deux constructeurs d'origine restent et remplissent aussi les mouvements | Une solution peut déplacer plusieurs robots (livrets 1999 et 2013) |
| `Joueur.h/.cpp` | Nom refusé seulement s'il est vide | Refusé aussi s'il n'a que des espaces ; ajout de `getNom()` et `setEtat()` | `setEtat` sert à marquer le joueur qui démontre (`choixRoute`), ce que `RegleMouvementsMax` vérifie déjà |
