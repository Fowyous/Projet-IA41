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
| `Forme.h` | `CROIX`, `TRIANGLE`, `LUNE` | Ajout de `CERCLE`, `CARRE`, `HEXAGONE`, `VORTEX` ; les trois d'origine restent | Les 16 faces du jeu portent cercle, triangle, carré et hexagone, plus le vortex. Aucune face livrée n'utilise `CROIX` ni `LUNE` (gardées, choix validé par le groupe le 09/12) |
| `Directions.h` | L'énumération seule | Ajout de `opposee()`, `estVerticale()`, `TOUTES_LES_DIRECTIONS` | Utilisées par le rebond et le ricochet |
| `Diagonale.h` (nouveau) | — | `Pente` (`MONTANTE`, `DESCENDANTE`) et `Diagonale{pente, couleur}` | Les barrières diagonales de l'édition 2013 |
| `Cible.h` | Couleur, forme, `but` | Ajout de `Cible::vortex()`, `estVortex()`, `accepte(couleur)`, `memeSymbole()`, `operator==` | Le vortex (`MULTICOLORE`) accepte tous les pions, comme le prévoyait déjà `Pion::doitAllerCible` |
| `Pion.h` | — | `operator==` | Comparer des pions dans les tests et le plateau |
| `Case.h` | Murs, pion, cible | Ajout de la barrière diagonale (`getDiagonale()`), de `getMurs()` (4 bits : NORD=1, EST=2, SUD=4, OUEST=8) et de `operator==` | Le format en bits est celui des faces et du frontend |
| `Plateaux.h/.cpp` | Bord fermé ; `deplacer` ignorait tout obstacle autre que murs et pions | Bloc central fermé dès la construction ; `trajet()` (segments du déplacement) ; barrières diagonales dans la glissade ; `retirerPion`, `retirerCible`, `ajouterDiagonale`, `getCibles`, `getPions`, `estDansPlateau`, `estBlocCentral`, `operator==` ; `placerPion` refuse le bloc central et les cases à barrière | Livret 2013 : une barrière d'une autre couleur dévie le robot d'un quart de tour, celle de sa couleur se traverse, et aucun robot ne s'arrête sur une barrière. Les 4 cases centrales ne reçoivent jamais de robot. `deplacer` garde son contrat : `false` et rien ne bouge si le coup est nul |
| `Coup.h/.cpp` | Un seul pion par coup de route | Ajout de `Mouvement{pion, direction}` et du constructeur `Coup(joueur, mouvements)` ; les deux constructeurs d'origine restent et remplissent aussi les mouvements | Une solution peut déplacer plusieurs robots (livrets 1999 et 2013) |
| `Joueur.h/.cpp` | Nom refusé seulement s'il est vide | Refusé aussi s'il n'a que des espaces ; ajout de `getNom()` et `setEtat()` | `setEtat` sert à marquer le joueur qui démontre (`choixRoute`), ce que `RegleMouvementsMax` vérifie déjà |

## 5. Déroulement d'une partie, règles et jugement d'une solution

Tests : `tests/test_reflexion.cpp`, `tests/test_demonstration.cpp`, `tests/test_fin_pause.cpp` (déroulement complet,
portés des tests de la logique précédente, sur `Jeux` et `ExecuteurCoup`) et `tests/test_verification.cpp`.
`tests/banc.h` monte une partie avec une horloge manuelle : chaque test fixe l'instant, sans attente réelle.

| Fichier | Avant | Après | Raison |
|---|---|---|---|
| `Regles.h` (nouveau) | Règles écrites en dur, édition 1999 seulement | `Edition` et `Regles::pourEdition()` (nombre de robots, rebond, « au plus » ou « exactement » N mouvements, départage) ; `ReglagesChrono` (sablier, délai de démonstration, sablier automatique, plafond de réflexion, tour suivant automatique) | Les livrets 1999 et 2013 diffèrent sur ces points ; les durées varient selon le mode de jeu du frontend |
| `Horloge.h/.cpp` (nouveau) | `std::chrono::system_clock` lu directement dans `Tour` | Horloge remplaçable, avec pause | Le temps de la partie s'arrête pendant la pause ; les tests fixent l'instant au lieu d'attendre 60 s |
| `Alea.h/.cpp` (nouveau) | — | Générateur à graine (`mt19937_64`), tirage uniforme écrit à la main | Même graine, même partie, sur tous les compilateurs (la distribution de la bibliothèque standard varie d'un compilateur à l'autre) |
| `Tour.h/.cpp` | Annonces triées par nombre seulement ; sablier lancé à la création du tour | Une annonce remplace la précédente du même joueur ; départage par l'instant d'annonce, ou par les jetons en 1999 ; le sablier part à la première annonce ; démonstrateur courant, mouvements joués, gagnant, numéro du tour | Livrets : le sablier est retourné par le premier qui annonce ; en 1999, à égalité, passe d'abord celui qui a le moins de jetons |
| `Jeux.h/.cpp` | `prochainTour()` lançait le sablier ; `enregistrerVictoire()` enchaînait le tour suivant ; cible tirée avec `rand()` parmi toutes | `commencerTour()` ; phases réflexion → démonstration → résultat → tour suivant (`tourSuivant()` ou délai) ; `prochaineEcheance()` et `traiterEcheance()` pour les fins de sablier et de délai ; `jouerMouvement()` (ricochet, rebond, cible atteinte) ; échec et passage au démonstrateur suivant ; pause, reprise (même tour ou nouvelle cible), fin de partie, `classement()` et `getGagnants()` (égalité = même rang) ; cible tirée par `Alea` parmi celles **pas encore gagnées** | Le déroulement complet des livrets ; une cible manquée revient dans la pioche, une cible gagnée non. `getGagnant()` d'origine est gardée |
| `rules/Rule.h` | `validate()` seule | Ajout de `CodeRegle code()` | Le frontend affiche la raison d'un refus sans comparer des chaînes |
| `rules/RegleAnnonceUnique.cpp` | Un joueur ne pouvait annoncer qu'une fois | Il peut réannoncer, seulement **plus bas** que son annonce précédente | Livrets : on peut améliorer son annonce tant que le sablier coule. À confirmer avec l'équipe (changement de sens) |
| `rules/PassePasParMur.cpp` | Vérifiait un seul pion | Simule tous les mouvements du coup sur une copie du plateau | Un coup de route peut contenir plusieurs mouvements |
| `rules/` (nouvelles) | — | `RegleFinDePartie`, `RegleEnPause`, `RegleJoueurInscrit`, `RegleBonnePhase`, `RegleAnnonceDansLesLimites` (1 à 99), `RegleJoueurQuiDemontre`, `RegleCouleurDuPion`, `RegleRebond` (1999) | Une règle par refus possible, dans l'architecture d'origine (`RuleEngine`) ; l'ordre d'installation est dans `ExecuteurCoup::installer()` |
| `executeurCoups/ApplicateurChoixChemin.cpp` | Déclarait la victoire sans vérifier la cible | Joue chaque mouvement par `Jeux::jouerMouvement()`, qui juge la réussite | Un chemin qui n'atteint pas la cible ne doit pas gagner |
| `executeurCoups/ApplicateurChoixNbMouves.cpp` | Ajoutait l'annonce seule | Retient l'instant de l'appui et les jetons du joueur ; la première annonce lance le sablier | Départage et sablier (voir `Tour`) |
| `Verification.h/.cpp` (nouveau) | — | `verifierSolution()` : juge une solution entière hors partie, avec la raison et le mouvement fautif | Pour l'Atelier, les positions publiées et les solveurs ; mêmes règles que `jouerMouvement()` |

## 6. Données du jeu sur le modèle (`logique/donnees/`)

`donnees` n'existait pas dans le code d'origine : elle contient les **16 vraies faces** du plateau (fichiers JSON
sourcés, `donnees/faces/SOURCES.md`), leur assemblage, la notation d'une position, le tirage, la validation et la
reconnaissance d'un plateau. Elle s'appuie désormais sur les classes du modèle au lieu d'une seconde modélisation :

| Avant (bibliothèque `regles`) | Maintenant (modèle) | Raison |
|---|---|---|
| `Plateau`, `ConstructeurPlateau` | `Plateaux` (bord et bloc central fermés à la construction) | Un seul plateau dans le projet : celui d'Elio et Fowyous |
| `Cible` avec sa case | `CiblePlacee{x, y, cible}` | La classe `Cible` du modèle ne porte pas sa case |
| `Etat` (cases des pions) | `std::vector<Coordonnees>` dans l'ordre de `COULEURS_PIONS` ; `plateauDeDepart()` pose les pions | Une position modifiée à la main peut être invalide (pion dans le bloc central) : elle doit pouvoir exister avant d'être validée, ce que `Plateaux::placerPion` refuse |
| `Alea` de `donnees` | `Alea` du modèle | Même générateur, une seule copie |
| `verifier()` | `verifierSolution()` (section 5) | Même jugement, sur le modèle |

Changements de comportement, tous testés :

- `validerPosition` refuse un pion hors du plateau (`PION_HORS_PLATEAU`) : une coordonnée n'est plus forcément valide ;
- deux cibles sur une case ne se représentent pas dans `Plateaux` (une cible par case) : `CIBLES_SUPERPOSEES` est
  retiré ; c'est à qui construit le plateau depuis une liste (le frontend) de le refuser ;
- `reconnaitre` assemble les dispositions à la volée au lieu de garder les 6 144 plateaux en mémoire ;
- tirage : avec la même graine, mêmes faces et mêmes pions qu'avant ; la cible tirée peut différer, car
  `Plateaux::getCibles()` range les cibles ligne par ligne (référence mise à jour dans `test_tirage.cpp`).

Tests : `donnees/tests/` (52 cas), dont la **conformité aux 23 solutions publiées** (Kevin Cox, Michael Fogleman,
BoardGameGeek) rejouées case par case avec `Plateaux::deplacer` et jugées par `verifierSolution`, et l'empreinte des
faces identique à l'ancien moteur. `outils/generer_faces.ps1` produit maintenant des `CiblePlacee`.

Les anciennes bibliothèques `regles` et `partie` ne sont plus construites : tout ce qu'elles faisaient est dans le
modèle (sections 4 et 5). Elles sont retirées avec la réécriture de l'adaptateur du frontend.

## 7. Le frontend joue sur le modèle

L'adaptateur `frontend/src/adaptateurs/logique_reelle/` (le port `PortJeu` du frontend) est réécrit sur `Jeux`,
`ExecuteurCoup` et `donnees`. Les écrans et le port ne changent pas : les 13 suites de tests du frontend passent,
dont les tests de contrat qui jouent les mêmes parties sur la doublure puis sur la vraie logique.

- **En partie**, chaque annonce et chaque mouvement devient un `Coup` exécuté par `ExecuteurCoup` : ce sont les
  règles du modèle qui acceptent ou refusent (le code de la règle violée devient la raison affichée). Le temps du
  frontend devient celui de la partie par l'`Horloge` du modèle (pauses retirées).
- **Hors partie** (Atelier, essais), un mouvement se joue sur un `Plateaux`, et la cible est atteinte quand
  `verifierSolution` juge valides les mouvements joués depuis le départ.
- Le modèle déclare ses classes hors de tout espace de noms (`Couleur`, `Case`, `Cible`…), comme le frontend dans
  `rr` : l'adaptateur les cache dans son `.cpp` (`Impl`), et `donnees` les écrit `::Couleur`, `::Plateaux`…, pour que
  les deux vocabulaires ne se confondent jamais.
- Deux cibles sur une même case (Atelier) sont refusées par l'adaptateur, qui voit la liste du frontend (voir
  section 6).
- Un appui de buzzer daté après l'horloge fait avancer le temps de la partie jusqu'à lui, comme le faisait
  l'adaptateur précédent : sinon l'annonce serait ramenée à « maintenant » et perdrait sa priorité au départage.

**Retirées :** les bibliothèques `logique/regles` et `logique/partie`, qui doublaient le modèle. Leurs tests ont été
portés sur le modèle (`logique/tests/`, dont `test_types.cpp` pour les cases, cibles, directions, règles par édition
et la mise en place d'une partie). Elles restent consultables dans l'historique git.
