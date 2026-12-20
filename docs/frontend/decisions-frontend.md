# Frontend du jeu : décisions prises

État au 23/11/2026. Ce document résume ce qui a été décidé avant d'écrire du code.
Les recherches, les sources et les analyses des autres projets sont dans [`notes-conception.md`](notes-conception.md).

## Contexte

- Projet de la matière **AI41** : réaliser le jeu Rasende Roboter (Ricochet Robots).
- **Ce qui est noté, c'est l'IA** (la recherche de solutions). Le frontend est réalisé par l'équipe interface.
- Le frontend doit quand même être soigné (joli, professionnel, rigoureux) : c'est lui qui porte la démonstration.
- Règle de travail : **aucun code avant que les choix soient écrits et validés**.

## 1. Décidé

| # | Date | Décision | Raison |
|---|---|---|---|
| 1 | 20/11 | **Trois modes de jeu** : entre joueurs, joueurs contre l'IA, défis. Le mode défis peut arriver plus tard. | Choix de l'équipe. |
| 2 | 20/11 | **L'IA cherche pendant la partie**, en même temps que les joueurs. Elle ne donne pas une solution calculée à l'avance. | Choix de l'équipe : l'IA est un participant, pas un oracle. |
| 3 | 20/11 | Langage du frontend : **C++**. | Imposé par le cours. |
| 4 | 20/11 | Bibliothèque graphique : **Qt 6 avec QML (Qt Quick)**. | Le rendu le plus professionnel : animations, menus, thèmes. Des membres du groupe connaissent déjà Qt. |
| 5 | 20/11 | Deux solveurs : **Prolog** et **Python**. Le solveur se choisit dans les **paramètres**. | Choix de l'équipe. |
| 6 | 20/11 | **Pas d'écran de comparaison des solveurs** dans l'interface. | La comparaison est faite à part, pour le rapport et la présentation. |
| 7 | 20/11 | **Chaque solveur est un programme séparé.** L'interface le lance avec `QProcess` et échange avec lui des messages JSON, **une ligne par message**, par l'entrée et la sortie standard. *Précisé le 23/11 (décision 29) : le format exact sera adapté à ce que livre l'équipe IA. Réalisée par la décision 46 ; le format est décrit dans `ia/README.md`.* | Voir ci-dessous. |
| 8 | 23/11 | **Rôle de notre équipe** : réaliser le frontend, contrôler la qualité de ce que font les autres équipes (logique du jeu, IA), puis assembler le tout. La logique du jeu et l'IA (solveurs, génération des défis…) ne sont pas à nous. | Répartition du groupe. |
| 9 | 23/11 | **Multijoueur : tous les joueurs annoncent sur le même clavier.** | Choix de l'équipe. |
| 10 | 23/11 | **Les robots et les cibles sont dessinés** (des illustrations), pas de simples pions ronds. | Choix de l'équipe : c'est un plus pour l'identité du jeu. |
| 11 | 23/11 | **Style général : « plan d'ingénieur »** (repris de l'ancien projet) : le plateau dessiné comme un plan, une seule encre pour le trait, repères A–P et 1–16, cartouche d'architecte à droite, trajectoires en cotes numérotées. Thème clair *Calque* par défaut (vidéoprojecteur), thème sombre *Cyanotype*. | Il raconte l'IA (« on trace la trajectoire avant de la jouer », comme un algorithme qui planifie), il est original, et il est déjà pensé dans le détail. Option écartée : « boîte de jeu » (le prototype de l'ami), chaleureuse mais banale et sans lien avec l'IA. |
| 12 | 23/11 | **Les deux éditions sont réalisées** : 1999 (4 robots) et 2013 (5 robots et barrières diagonales). | Choix de l'équipe. |
| 13 | 23/11 | **Les robots sont des engins d'exploration** : petits robots roulants façon rovers ou robots de laboratoire (châssis, roues ou chenilles, antenne, « œil » capteur). Sur le plateau, ils sont dessinés **en vue de dessus**. L'œil capteur indique le sens du déplacement. Chaque robot a sa propre silhouette. | Lisibles vus de dessus, et ils racontent l'IA (un robot qui planifie son chemin). Pistes écartées : robots-jouets rétro (illisibles vus de dessus), mascottes rondes (génériques, hors du style plan d'ingénieur). |
| 14 | 23/11 | **L'équipe des 5 robots** : **Radar** (rouge, R : corps carré à 4 roues, grande antenne parabolique), **Vérin** (vert, V : corps allongé entre deux chenilles), **Boussole** (bleu, B : corps rond sur 3 roues en triangle), **Jauge** (jaune, J : corps compact, long mât de mesure vers l'avant), **Nadir** (noir, N, édition 2013 : corps plat, deux panneaux solaires en ailes). Base commune : même œil capteur, même trait, même taille au sol. Le nom commence par la lettre de la couleur, imprimée sur le robot. Aucune silhouette ne reprend la forme d'une cible, et les accessoires restent dans la case. | Chaque robot se reconnaît par sa silhouette, sa lettre et son nom, même sans la couleur. Nadir, peu visible sur fond sombre, a la silhouette la plus différente. |
| 15 | 23/11 | **Les symboles des cibles sont des formes géométriques** : cercle, triangle, carré, hexagone, dans chacune des 4 couleurs. | Signes naturels du dessin technique, les plus lisibles à petite taille, et la hiérarchie reste claire (les robots sont les personnages, les cibles des marques sur le plan). Piste écartée : symboles d'exploration (étoile, planète, cristal, engrenage), plus chargés et moins lisibles. |
| 16 | 23/11 | **Dessin du plateau repris de l'ancien projet, comme base à dépasser** : filets fins, repères A–P et 1–16, double trait autour de la planche ; murs en traits épais ; bloc central hachuré comme une coupe ; barrières diagonales en trait épais de la couleur du robot, doublé d'un liseré d'encre ; trajectoire en cotes numérotées (numéros dessinés en dernier) ; une seule encre, ni ombre ni dégradé, la couleur réservée aux robots, aux cibles et à l'état. Le robot sélectionné est signalé par un **cadre en pointillés autour de sa case** (au lieu d'un cercle, à cause des silhouettes variées). | Rendu éprouvé dans l'ancien projet. L'équipe veut aller plus loin en combinant l'ancien projet, le prototype de l'ami et ce qui se fait ailleurs. |
| 17 | 23/11 | **Dix améliorations du plateau** (détail ci-dessous). | Elles font raconter l'IA au plateau, le rendent vivant, et renforcent la reproductibilité et l'accessibilité. |
| 18 | 23/11 | **La liste des écrans et le parcours** (détail ci-dessous). « Entre joueurs » et « Contre l'IA » mènent au même écran de préparation, déjà réglé selon le bouton choisi, ce qui permet aussi de mélanger humains et IA. L'**Atelier** (éditeur de position) est ajouté. | Un seul écran de préparation à construire. L'Atelier est le moyen le plus sûr de montrer l'IA au jury sur une position choisie. |
| 19 | 23/11 | **L'écran de partie** (détail ci-dessous). | Les joueurs regardent le plateau : l'urgent (temps, annonces) doit s'y voir. L'information change selon la phase. L'IA doit être montrée, pas seulement chiffrée. |
| 20 | 23/11 | **La fin de manche et l'analyse** (détail ci-dessous) : un résultat court après chaque manche, une analyse détaillée à la demande, organisée selon les questions de chaque public, avec la courbe de distance et un classement exact des coups. | Une partie entre amis doit rester fluide, la soutenance a besoin d'une analyse riche. Partir des questions rend l'écran riche et clair. Le solveur donne des distances exactes : l'analyse est exacte, là où celle des échecs est estimée. |
| 21 | 23/11 | **Méthode de validation de l'interface** : des tests courts et répétés (3 à 5 personnes à chaque fois, en corrigeant entre deux), avec le test des 5 secondes et le test à voix haute. **À la fin de la conception**, toutes les décisions sont classées par priorité (indispensable, important, bonus). | Au-delà d'un certain point, tester améliore le design plus que réfléchir (Nielsen, nuancé par Woolrych et Cockton). Le frontend n'étant pas noté, l'essentiel doit être sûr d'être prêt pour la soutenance. |
| 22 | 23/11 | **L'écran de préparation** (détail ci-dessous), avec une **limite de 8 participants** (humains et IA). | Lancer une partie en moins de 30 secondes, et en un clic la fois suivante. La limite s'écarte volontairement de la règle officielle (aucune limite) : au-delà, le cartouche devient illisible à distance et le clavier trop encombré. |
| 23 | 23/11 | **Les écrans de défi** (détail ci-dessous), avec quatre améliorations : l'indice « cases d'approche », le mode entraînement, le niveau qui s'adapte, le défi du jour. | Le mode Défi doit faire progresser, pas seulement donner la réponse par morceaux. L'indice « cases d'approche » apprend à raisonner comme l'algorithme (recherche à rebours depuis la cible). |
| 24 | 23/11 | **L'Atelier** (détail ci-dessous), avec le **mode présentation** pour la soutenance et l'**export du plan en image**. | C'est l'écran qui compte le plus le jour de la soutenance : montrer l'IA en direct sur des positions préparées, et produire des figures reproductibles pour le rapport. |
| 25 | 23/11 | **Les cinq derniers écrans** : accueil, fin de partie, l'équipe et les règles, paramètres, pause (détail ci-dessous). | Chacun reçoit une idée qui sert le style ou la soutenance, et ses priorités. |
| 26 | 23/11 | **Deux langues : français et anglais.** | Choix de l'équipe. |
| 27 | 23/11 | **Du son et de la musique**, puisés dans des **collections existantes** (pas de composition). | Choix de l'équipe. Le genre est proposé à partir de la recherche (`notes-conception.md`, section 11). |
| 28 | 23/11 | **La règle de la pause** : toujours possible, plan voilé. Si elle est déclenchée pendant la réflexion ou le sablier, la reprise propose « Reprendre la même manche » ou « Rejouer avec une autre cible » (la cible retourne dans la pile). Avec un adversaire IA, « autre cible » est le choix par défaut ; entre humains, « reprendre ». Pendant la démonstration, l'analyse ou un défi, la pause est sans conséquence. | Voiler le plateau empêche de voir, pas de se souvenir. Entre humains, tous réfléchissent à égalité pendant la pause ; contre l'IA, figée, les humains prendraient un avantage. Supprimer la pause est impossible (besoins de la vie réelle). |
| 29 | 23/11 | **Aucune contrainte imposée aux autres équipes.** La logique est écrite en C++ et l'IA en Prolog ou Python, chacune à sa façon. Quand une équipe a fini, elle envoie son code, et notre équipe l'étudie puis fait la **jonction**. Le frontend ne dépend que de **sa propre interface interne** (ce que les écrans lisent, font et écoutent). Pendant le développement, une **fausse logique** la remplit ; à l'assemblage, une couche d'adaptation la relie au vrai code. | Les autres équipes avancent librement. Le frontend se développe sans les attendre. La jonction se fait une seule fois, par nous, qui contrôlons la qualité. |
| 30 | 23/11 | **L'écran cible**, choisi d'après les références (détail ci-dessous) : référence 1920 × 1080 ; dispositions selon les points de rupture de Microsoft en pixels effectifs ; fenêtre minimale 800 × 600 pixels effectifs ; préréglage « Projection » fondé sur la norme AVIXA DISCAS ; matrice de tests incluant le WXGA 1280 × 800 des salles de classe. | L'équipe a délégué ce choix en demandant de le confronter aux références (`notes-conception.md`, section 12). |
| 31 | 23/11 | **Six groupes de choix restants, validés après vérification aux références** (détail ci-dessous) : langues, son et musique, fabrication des pièces, vortex et cible de la manche, inclinaison du robot, structure de départ. | L'équipe les accepte s'ils suivent les pratiques professionnelles et scientifiques ; chacun a été confronté à des références (`notes-conception.md`, section 13). |
| 32 | 23/11 | **L'architecture du frontend en quatre couches** (détail ci-dessous) : écrans QML, modèles de vue C++, ports (interface interne), adaptateurs (fausse logique et faux solveur pendant le développement, jonction réelle ensuite), avec sa stratégie de tests, dont les **tests de contrat**. | Documentation Qt sur l'intégration QML et C++ ; architecture « ports et adaptateurs » (Cockburn, 2005) ; doublures de test « fake » (Fowler, Meszaros). Voir `notes-conception.md`, section 14. |
| 33 | 23/11 | **Les priorités (méthode MoSCoW) et l'ordre de construction** (squelette qui marche, puis tranches verticales), détail ci-dessous. L'équilibre « indispensables ≤ 60 % de l'effort » sera vérifié quand la capacité de l'équipe sera connue. | MoSCoW (DSDM, Agile Business Consortium) ; « walking skeleton » (Cockburn). Voir `notes-conception.md`, section 15. Critère : ce qui doit être sûr d'être prêt le jour de la soutenance. |
| 34 | 23/11 | **Le frontend est réalisé par l'équipe interface.** On ne s'occupe pas du travail des autres équipes pour l'instant (seulement à la jonction). | Organisation choisie par l'équipe. |
| 35 | 24/11 | **Nous n'écrivons aucune logique de jeu ni d'IA.** Le comportement de l'IA adversaire (ce que veulent dire les niveaux facile, moyen et difficile, son temps de réflexion, quand elle annonce) et sa recherche appartiennent aux autres équipes. Le frontend affiche ce que l'IA envoie et transmet le niveau choisi. Les doublures de développement (fausse logique, faux solveur) restent simples : des réponses et des progrès enregistrés à l'avance, jamais un vrai algorithme de recherche. **Remplacée pour la logique par la décision 42** : la logique du groupe est désormais finalisée par nous ; l'IA reste hors de notre travail. | Choix de l'équipe : notre travail est le frontend (décision 8). La recherche de l'IA est la partie notée du cours, écrite par l'équipe IA. |
| 36 | 24/11 | **L'escalier de recherche reste caché jusqu'à l'annonce de l'IA.** Pendant la réflexion, la ligne de l'IA dit « réfléchit… » avec une activité neutre (positions explorées), sans profondeur ; l'escalier complet apparaît dès que l'IA annonce. **L'écran Paramètres** (choix du solveur et son état) est construit à la jonction, avec les vrais solveurs (calendrier modifié par la décision 41 : l'écran existe avant la jonction, seul l'état du solveur l'attend). | La profondeur de l'escalier révèle le nombre optimal de coups : affichée avant l'annonce, elle aiderait les humains, quel que soit le moment où le solveur envoie ses progrès. Le 24/11, seul le faux solveur existait : il n'y avait rien à choisir ni à surveiller. L'état du solveur est réel depuis la décision 46. |
| 37 | 24/11 | **L'écran de l'Atelier** (complète la décision 24) : même cadre que la partie, plan à gauche et cartouche à droite en trois étapes numérotées : ① Position (tirer, coller une référence, bibliothèque), ② Modifier (robots, cible, raison d'un refus), ③ Résoudre (escalier en direct, tracé de l'IA, preuve). **Déplacer un robot** de trois façons : glisser-déposer ; clic sur le robot puis sur la case ; au clavier, sa lettre, les flèches case par case, puis Entrée. **La cible se choisit** d'un clic, ou au clavier avec la touche C (cible suivante du plateau ; validé le 24/11). **La bibliothèque** garde chaque planche sous son nom avec sa position complète, dans un fichier JSON du dossier de données de l'utilisateur ; les planches de la soutenance seront préparées après la jonction, sur les vrais plateaux. | Cohérence avec l'écran de partie (heuristique n° 4 de Nielsen) et disposition « panneau d'inspection » des outils de dessin. WCAG 2.2, critère 2.5.7 : tout glisser-déposer a une alternative à un seul clic ; décision 33 : tout au clavier. Garder la position plutôt que la référence évite de dépendre du format de l'équipe logique, encore inconnu. |
| 38 | 24/11 | **Plan complet et édition 2013 avant la jonction** : tout l'affichage est préparé (17 cibles, vortex, bloc central hachuré, barrières diagonales, 5e robot, tracé coudé d'un coup qui rebondit sur une diagonale), et le port Jeu reçoit de la logique les diagonales du plateau et les cases où un robot tourne. **Notre doublure ne dévie aucun robot** : l'édition 2013 se dessine (Atelier, captures) mais ne se joue qu'à la jonction ; la vignette 2013 de la préparation reste grisée d'ici là. **Réalisée par la décision 42** : 2013 se joue, la vignette est active. **Les plateaux de la doublure sont les nôtres** (17 cibles dans des coins de murs, quelques diagonales en 2013), sans reproduire ceux du jeu du commerce. | Décision 35 : aucune règle du jeu écrite de notre côté, la déviation est une règle. Les plateaux sont le choix de l'équipe logique (« l'interface affiche les plateaux fournis ») ; recopier la disposition du commerce reproduirait une œuvre protégée sans servir le projet. |
| 39 | 25/11 | **Fabrication des robots et sens de l'œil** (précise la décision 31) : chaque robot est un composant QML dessiné avec Qt Quick Shapes, en traits et aplats, avec les couleurs du thème (encre, papier, couleur du robot), et non un SVG. **La silhouette reste toujours dans le même sens** ; seul l'œil capteur se place sur le bord du robot, du côté de son dernier déplacement. La lettre reste droite. | La documentation de Qt (svgtoqml, VectorImage) ne permet pas de recolorer un SVG à l'exécution : un SVG figerait l'encre et empêcherait le thème sombre Cyanotype. Une silhouette toujours dans le même sens se reconnaît sous un seul angle (le « test de la silhouette » de la décision 31) et garde la lettre lisible. |
| 40 | 25/11 | **La traduction** (précise les décisions 26 et 31) : le circuit de Qt est mis en place avec le **français comme langue source** (fichier des pluriels français généré par Qt) et l'**anglais traduit en entier** dès maintenant. Les nombres suivent le format de la langue, les pluriels passent par `%n`. **Langue au démarrage**, tant que l'écran Paramètres n'existe pas : celle de Windows (français ou anglais, sinon français), avec l'option `--langue fr|en` pour la forcer. | Documentation de Qt (`qt_add_translations`, `I18N_SOURCE_LANGUAGE`, fichier des pluriels de la langue source). Traduire l'anglais tout de suite prouve le circuit de bout en bout et évite d'y revenir. Suivre la langue du système est la pratique habituelle ; le choix mémorisé viendra avec l'écran Paramètres. |
| 41 | 29/11 | **L'écran Paramètres** (réalise la décision 36 et en avance le calendrier : construit avant la jonction, il dit seulement que le solveur n'est pas branché) : langue (français ou anglais, appliquée aussitôt), thème (Calque ou Cyanotype), animations (complètes ou réduites) et solveur (Prolog ou Python), avec un bouton « Rétablir les valeurs par défaut ». Chaque choix est appliqué à l'instant et mémorisé automatiquement. Le son, la taille du texte et le contraste ne sont pas proposés tant que leurs fonctions n'existent pas : aucun réglage ne reste sans effet. L'état du solveur dit honnêtement qu'il n'est pas branché (jusqu'à la décision 46, qui ajoute le choix de l'algorithme et l'état réel). En thème Cyanotype, l'encre posée sur l'aplat jaune reste sombre pour rester lisible. | Demande du groupe. Évite les réglages sans effet signalés dans les notes de conception. |
| 42 | 30/11 | **La jonction avec la logique** (remplace la décision 35 pour la logique ; réalise la décision 38) : la logique du groupe (dépôt Projet-IA41) est reprise et finalisée par notre équipe, puis branchée par l'adaptateur `LogiqueReelle` du port Jeu. **Le frontend garde ses types** : le plateau est reconnu par ses murs (unicité vérifiée sur les 6 144 dispositions des faces), les refus de position arrivent en **codes** que le frontend traduit (décision 40), et une annonce est datée par l'instant de l'appui sur le buzzer. **Les mêmes tests de contrat** tournent sur la doublure puis sur la vraie logique ; ce qui ne vaut que pour la doublure (ordre fixe de sa pile, échéances qu'elle n'a pas) est marqué comme tel. La fausse logique reste pour les tests ; **l'IA reste une doublure** jusqu'à la jonction avec l'équipe IA (faite par la décision 46). Le chemin de la logique (`RR_LOGIQUE_DIR`) est provisoire jusqu'à la réorganisation des dépôts. | Demande de l'équipe : finaliser la logique pour qu'il ne reste que l'IA. Ports et adaptateurs (décision 32) : seul un adaptateur est ajouté, aucun écran ne change pour la logique. Décisions de la logique : `docs/logique/brainstorming.md` du dépôt de la logique (B1 à B12). |
| 43 | 01/12 | **L'Atelier modifie le plateau lui-même** (complète les décisions 24 et 37) : un choix d'outil, **Robots**, **Murs**, **Barrières** (2013) ou **Cibles**, à la souris et au clavier. Un clic près du bord d'une case pose ou enlève le mur des deux côtés ; le bord du plateau et le bloc central restent fixes. Une barrière passe de montante à descendante puis disparaît, dans la couleur choisie. Une cible se prend puis se pose, et la cible choisie suit son symbole. Toute modification est validée par la logique (cibles superposées, dans le bloc central ou sur une barrière refusées). **Un plateau modifié n'a plus de référence** : la bibliothèque le garde, cibles comprises. Le plateau du port porte désormais ses 17 cibles. **Le logo** de l'application (fenêtre et exécutable) : un robot qui ricoche jusqu'à la cible, aux couleurs du thème Calque. | Demande de l'équipe. Choix retenus : clic sur un bord plutôt que glisser un mur (précis, et possible au clavier, décision 33) ; murs, barrières et cibles modifiables ; bibliothèque seulement plutôt qu'une notation étendue. |
| 44 | 01/12 | **L'écran « L'équipe et les règles » et les bruitages** (réalisent les décisions 25 et 27, hors IA). L'écran a trois onglets : Règles 1999, Règles 2013 (changements mis en évidence, « Nouveau en 2013 ») et L'équipe (fiches des 5 robots). Les règles qui se voient sont rejouées en boucle sur de petits plans, dont chaque arrivée est écrite à la main d'après les règles de la logique. La page « Comment pense l'IA » viendra avec l'IA. **Bruitages seulement, sans musique** : six sons du pack *Interface Sounds* de Kenney (CC0), choisis pour l'annonce, la fin du sablier, le coup, l'échec, la réussite et la fin de partie (`frontend/ressources/sons/SOURCES.md`). Ils naissent des événements de la partie (classe `Bruitages`, un seul son par changement) et sont lus avec Qt Multimedia. Les Paramètres gagnent une carte Son : activé ou coupé, volume des effets. | Choix de l'équipe : finir tout ce qui ne dépend pas de l'IA ; télécharger Kenney ; pas de musique, qui gênerait la réflexion (`notes-conception.md`, section 11). |
| 45 | 01/12 | **Une musique accompagne les menus** (complète la décision 44, comme dans les jeux de sport) : « Dance Field » de centurionofwar (OpenGameArt, CC0), en boucle sur l'accueil, la préparation, les paramètres, les règles, l'Atelier et la fin de partie. Elle s'efface en fondu au lancement de la partie (0,7 s) et revient en fondu à la fin ou en quittant (1,2 s), là où elle s'était arrêtée ; pendant la partie, pause comprise, seuls les bruitages s'entendent. Les Paramètres ont un volume de la musique (50 % par défaut, sous les bruitages). La règle « quand jouer » est dans `MusiqueDesMenus` (testée), la lecture dans `Sons`. | Demande de l'équipe, morceau choisi à l'écoute parmi quatre boucles CC0. Pas de musique pendant la réflexion (`notes-conception.md`, section 11). |
| 46 | 20/12 | **La jonction avec l'IA** (réalise les décisions 7, 36 et 41) : l'adaptateur `ClientSolveurs` du port Solveur lance le solveur choisi (un processus `QProcess` par recherche) et lui parle en JSON, une ligne par message, selon le protocole de `ia/README.md`. Les Paramètres choisissent le langage (Prolog ou Python) et l'algorithme (BFS, DFS, IDA* ou A*, A* par défaut) et montrent l'état réel du solveur, obtenu par la demande `version`. Le jeu envoie la notation de la position ; quand l'Atelier a modifié le plateau (murs, barrières ou cibles), la notation n'existe plus et il envoie le plateau entier (`board`). Les progrès par profondeur donnent l'escalier et la preuve d'optimalité. L'IA adversaire attend un temps de réflexion selon le niveau (facile 20 s, moyen 10 s, difficile 4 s, pause non comptée) avant d'annoncer : ce délai est choisi par nous en attendant mieux de l'équipe IA. Le faux solveur reste pour les tests. Le dossier des solveurs se règle par `RR_DOSSIER_IA`. Pas encore fournis par les solveurs : la table des distances, le résumé de l'exploration et la liste des robots autorisés. | Ports et adaptateurs (décision 32) : seul un adaptateur est ajouté. Les mêmes tests (`tst_client_solveurs`) font tourner les huit solveurs et rejouent leurs solutions avec la vraie logique. |

### Décision 17 : les dix améliorations du plateau

**Le plateau raconte l'IA**
1. **« L'IA trace son plan »** : la solution trouvée se dessine coup par coup, comme à la règle, les cotes numérotées apparaissant au fil du tracé.
2. **La carte des distances** (en analyse, après la manche) : sur chaque case, le nombre minimal de coups pour atteindre la cible, c'est-à-dire l'heuristique d'IDA\*. *Dépend de l'équipe IA : le solveur doit envoyer cette table.*
3. **La carte de l'exploration** (en analyse, en option) : les cases où l'IA a beaucoup cherché sont hachurées plus densément. *Dépend de l'équipe IA, à garder en bonus.*

**Le plateau est plus vivant**

4. **Glissement réaliste** : vitesse constante (une longue glissade dure plus longtemps), l'œil capteur se tourne d'abord dans le sens du mouvement, un trait de crayon suit le robot puis s'efface ; à l'arrêt, un petit rebond et le mur heurté s'épaissit un instant.
5. **Aperçu du coup** (démonstration, défis, éditeur seulement, jamais pendant la réflexion) : au survol d'une flèche, la case d'arrivée s'affiche en pointillés.
6. **Repérer une case** : au survol, la case s'éclaire et ses repères (par exemple K12) s'allument dans la marge.

**Le cartouche**

7. **La référence du plan** : le cartouche affiche le code de position copiable comme un numéro de plan, avec l'édition et la manche.

**Lisibilité et accessibilité**

8. **Réglage « moins d'animations »** : les mouvements décoratifs sont coupés (trait de crayon, rotation du vortex), les mouvements utiles sont remplacés par un fondu (le glissement devient un saut avec un fondu).
9. **Le nom au survol** : au survol d'un robot, une étiquette affiche son nom et sa lettre (« Vérin · V »).
10. **Un lettrage technique** : Bahnschrift (version Windows de DIN 1451) pour les repères et les titres, une police de texte plus simple pour les phrases. *Présence des polices sur le PC non revérifiée.*

### Décision 18 : les écrans et le parcours

```
                         ┌────────────── ACCUEIL ──────────────┐
                         │                                     │
   Entre joueurs ─┐      │   Défis      Atelier     L'équipe    Paramètres   Quitter
   Contre l'IA  ──┴─► PRÉPARATION        │           & règles
                         │                ▼              │
                         ▼           ÉDITEUR DE         RÈGLES (1999 / 2013)
                      PARTIE ◄──┐    POSITION           FICHES DES ROBOTS
                         │      │        │
                         ▼      │        └──► « Faire résoudre par l'IA »
                    FIN DE MANCHE / ANALYSE
                         │
                 (dernière manche)
                         ▼
                    FIN DE PARTIE

   DÉFIS ─► choix de l'édition et du niveau ─► DÉFI EN COURS ─► FIN DU DÉFI
   PAUSE : par-dessus la partie ou le défi, à tout moment
```

1. **Accueil** : titre, plan de démonstration en décor ; boutons Entre joueurs, Contre l'IA, Défis, Atelier, L'équipe et les règles, Paramètres, Quitter.
2. **Préparation** : édition (1999 ou 2013), joueurs (prénom, touche buzzer), adversaires IA (niveau), préréglage du chrono (Classique ou Rapide), nombre de cibles pour gagner.
3. **Partie** : plateau à gauche, cartouche à droite (référence du plan, phase et chrono, cible, joueurs et annonces, consigne, panneau « l'IA réfléchit ») ; la démonstration se fait sur cet écran.
4. **Fin de manche et analyse** : sur le même plan ; tracé du joueur et tracé de l'IA, preuve d'optimalité, carte des distances et carte de l'exploration à afficher ou masquer.
5. **Fin de partie** : classement.
6. **Défis** : choix de l'édition et du niveau.
7. **Défi en cours, puis fin du défi** : plateau, coups joués, indices ; puis étoiles et comparaison avec l'optimum.
8. **Atelier (éditeur de position)** : placer les robots, choisir la cible, « Faire résoudre par l'IA ».
9. **L'équipe et les règles** : règles illustrées des deux éditions, fiches techniques des 5 robots.
10. **Paramètres**, et la **Pause** par-dessus la partie ou le défi.

### Décision 19 : l'écran de partie

```
┌──────────────────────────────────────────┬───────────────────────────────┐
│ ╔══════════════════════════════════════╗ │ RÉFLEXION ▸ SABLIER ▸ DÉMO ▸ … │ ← bande des phases
│ ║  A B C D …                           ║ │ PLAN N° 7F3K-2Q · 1999 · M. 3 │
│ ║ 1                                    ║ ├───────────────────────────────┤
│ ║ 2       LE PLATEAU                   ║ │ ■ CARRÉ VERT · pour Vérin     │
│ ║ …                                    ║ ├───────────────────────────────┤
│ ║          ◄ le double cadre se vide   ║ │ [S] Alice   ●●○       7  ①   │
│ ║            pendant le sablier ►      ║ │ [L] Bruno   ●○○       9  ②   │
│ ║                                      ║ │ [⚙] IA      ●○○  réfléchit…  │
│ ║16                                    ║ ├───────────────────────────────┤
│ ╚══════════════════════════════════════╝ │ ▁▂▄▇ profondeur 6  ✓✓✓✓✓      │ ← escalier IDA*
│   (lignes du cartouche alignées sur      ├───────────────────────────────┤
│    les rangées du plateau)               │ consigne · [ Pause · Échap ]  │
└──────────────────────────────────────────┴───────────────────────────────┘
```

**Disposition**
- Plateau à gauche, le plus grand possible ; cartouche à droite. Dans une fenêtre en hauteur, le cartouche passe sous le plateau.
- Cartouche, de haut en bas : bande des phases, référence du plan, cible (symbole, nom, robot concerné), joueurs, panneau de l'IA, consigne et boutons.
- **Ligne d'un joueur** : touche buzzer dessinée comme une touche de clavier, prénom, cibles gagnées (petits symboles), annonce en grand, rang d'annonce (①, ②…) qui départage les égalités. Un adversaire IA a sa ligne comme un joueur, avec son niveau, et affiche « réfléchit… » jusqu'à son annonce.

**Les phases**

| Phase | Ce qu'on voit | Ce qu'on peut faire |
|---|---|---|
| Réflexion | « RÉFLEXION » sans compte à rebours (Classique), la cible, le panneau de l'IA | Annoncer : touche buzzer (heure enregistrée), sa ligne s'allume, nombre puis Entrée ; ou clic sur sa ligne et pavé de chiffres. Les robots ne bougent pas. |
| Sablier | Le temps restant (cadre de la planche et cartouche), les annonces qui arrivent | Annoncer ou baisser son annonce, jamais la monter. L'IA peut annoncer. |
| Démonstration | La ligne de l'annonceur en jaune, « COUP 2 / 5 », le tracé en cotes, la nomenclature | Choisir un robot (clic ou R, V, B, J, N), le déplacer aux flèches, aperçu du coup au survol, bouton Abandonner. En cas d'échec, les robots reviennent et le joueur suivant tente sa chance. |
| Résultat | « MANCHE GAGNÉE · Alice · 5 coups » | Continuer vers la fin de manche et l'analyse. |

**Détails tranchés**
- Pas de conflit de touches : les lettres servent de buzzers pendant la réflexion et le sablier, et choisissent un robot pendant la démonstration.
- Le bouton Pause est en bas du cartouche, loin du chrono et des annonces.
- Le panneau de l'IA n'apparaît que s'il y a un adversaire IA ; sinon, la place va aux lignes des joueurs.

**Les sept améliorations**
1. **Le cadre de la planche devient le sablier** : le double trait se vide comme une jauge, et un repère s'allume dans la marge à chaque annonce. On voit l'urgent sans quitter les robots des yeux.
2. **Une grille commune** : la hauteur de chaque ligne du cartouche est un multiple de la hauteur d'une case, alignée sur les rangées du plateau.
3. **La bande des phases** : `RÉFLEXION ▸ SABLIER ▸ DÉMONSTRATION ▸ RÉSULTAT`, phase en cours mise en avant. Elle reproduit la machine à états de la logique (utile au contrôle qualité).
4. **La nomenclature des coups** : un tableau N°, robot, sens, case d'arrivée (« 1 · Vérin · ↑ · K3 »), en démonstration, en analyse et pour le rapport.
5. **L'escalier de recherche de l'IA** : une marche par profondeur explorée par IDA\*, de hauteur égale au nombre de positions explorées (échelle logarithmique), une coche par marche terminée sans solution.
6. **Un cartouche qui s'adapte à la phase** : réflexion = joueurs et escalier ; sablier = annonces en très grand triées par rang ; démonstration = compteur et nomenclature ; résultat = vainqueur puis analyse. Les cases gardent leur place, seules leurs hauteurs changent (transition douce, ou fondu avec « moins d'animations »).
7. **Test sur le vrai matériel** : au vidéoprojecteur, lu depuis le fond de la salle, sur les deux thèmes, avant de figer les tailles de texte.

### Décision 20 : la fin de manche et l'analyse

**Niveau 1 : le résultat, après chaque manche (quelques secondes)**
- Sur le plan, le tracé du gagnant reste affiché, puis l'IA trace son plan par-dessus, à la règle.
- Le verdict dans le cartouche : « Optimal ✓ », ou le résumé exact, par exemple « 6 coups : 5 optimaux, 1 sans progrès (coup 3) ».
- Le jeton de la cible vole jusqu'à la ligne du gagnant (un fondu avec « moins d'animations »).
- Deux boutons : **Manche suivante** (principal) et **Analyser**.

**Niveau 2 : l'analyse détaillée (sur demande), en trois volets**

| Volet | Question | Contenu |
|---|---|---|
| **Votre solution** | « Est-ce que je pouvais faire mieux ? Où est-ce que je me suis trompé ? » | La **courbe de distance** (coups restants après chaque coup, à côté de la ligne idéale), le **classement exact** de chaque coup (✓ optimal : la distance baisse de 1 ; = sans progrès ; ✗ éloigne), le **coup décisif** (le premier non optimal) mis en avant sur le plan et dans la nomenclature, les deux nomenclatures côte à côte. |
| **La recherche** | « Comment l'IA a-t-elle trouvé ? » | L'escalier IDA\* complet, « l'IA trace son plan », le calque « carte de l'exploration » (en bonus). |
| **La preuve** | « Pourquoi est-ce vraiment optimal ? » | « Aucune solution en moins de N coups, prouvé en X positions, Y s, solveur Z », le calque « carte des distances » (l'heuristique). |

- **Les calques**, comme en dessin assisté par ordinateur : tracé du joueur, tracé de l'IA, carte des distances, carte de l'exploration, à afficher ou masquer.
- **Le pas à pas** : `◀ coup 3 / 5 ▶` pour rejouer l'une ou l'autre solution, les robots bougeant sur le plan.
- **Deux actions** : copier la référence du plan, ouvrir la position dans l'Atelier.

**Les cas particuliers**

| Cas | Ce qu'on affiche |
|---|---|
| Personne n'a réussi | La solution de l'IA quand même ; la cible retourne dans la pile (règle officielle). |
| L'IA a gagné la manche | Son tracé comme celui d'un joueur, avec son escalier. |
| L'IA n'a pas fini à temps | « Pas de solution trouvée à temps · aucune solution de moins de N coups ». |
| Pas de solution du tout | « Cette position n'a pas de solution », preuve à l'appui. |

### Décision 22 : l'écran de préparation

```
┌─────────────────────────────────────────────────────────────────────────┐
│ PRÉPARATION DE LA PARTIE                                 PLAN N° —      │
├──────────────────────────────┬──────────────────────────────────────────┤
│ 1 · ÉDITION                  │ 2 · ÉQUIPAGE                             │
│ ┌──────────┐  ┌──────────┐   │  [S] Alice        ⌫                      │
│ │  1999    │  │  2013    │   │  [L] Bruno        ⌫                      │
│ │ 4 robots │  │ 5 robots │   │  [⚙] IA · moyen   ⌫                      │
│ │          │  │ + diago. │   │  + Ajouter un joueur   + Ajouter une IA  │
│ └──────────┘  └──────────┘   │                                          │
├──────────────────────────────┤  ┌─ CLAVIER ─────────────────────────┐   │
│ 3 · CHRONO                   │  │  A Z E R T Y U I O P              │   │
│ ◉ Classique  (sablier 60 s)  │  │   Q [S] D F G H J K [L] M         │   │
│ ○ Rapide                     │  │    W X C V B N                    │   │
├──────────────────────────────┤  └───────────────────────────────────┘   │
│ 4 · CIBLES POUR GAGNER       │  « Appuyez tous sur votre touche »  ✓ ✓  │
│ 8   (règle officielle à 2)   │                                          │
├──────────────────────────────┴──────────────────────────────────────────┤
│ [ Retour ]                                        [ LANCER LA PARTIE ]  │
└─────────────────────────────────────────────────────────────────────────┘
```

1. **Édition** : deux vignettes de planche (1999 : 4 robots ; 2013 : 5 robots et barrières diagonales).
2. **Équipage** : un prénom par ligne ; la touche se choisit **en appuyant dessus** ; boutons « ajouter un joueur » et « ajouter une IA » (facile, moyen, difficile). « Entre joueurs » arrive avec 2 joueurs, « Contre l'IA » avec 1 joueur et 1 IA. L'équipage de la dernière partie est mémorisé.
3. **Chrono** : Classique ou Rapide, durée affichée à côté.
4. **Cibles pour gagner** : calculé selon la règle officielle (2 joueurs : 8 ; 3 : 6 ; 4 : 5 ; plus de 4 : jusqu'à épuisement), modifiable.

- **Le schéma du clavier** : un clavier dessiné au trait (AZERTY tel quel) montre les touches de chacun.
- **Le test des buzzers** : « Appuyez tous sur votre touche », chaque ligne se coche quand sa touche répond (détecte les claviers qui ratent des touches simultanées).
- **Erreurs signalées sur place** : touche déjà prise, prénom vide, touche réservée (Entrée, Échap, flèches, chiffres) signalés sur la ligne avec la raison ; « Lancer la partie » reste grisé avec une ligne qui dit pourquoi.

### Décision 23 : les écrans de défi

**Le choix du défi**
- L'édition (1999 ou 2013), puis une **carte par niveau** : nom, fourchette de coups (par exemple « solutions de 6 à 8 coups »), progression du joueur (défis réussis, étoiles).
- Le nombre de niveaux dépend de la banque fournie par l'équipe logique ; l'interface affiche autant de cartes que de niveaux. **Recommandation : 5 niveaux** (seuils mesurés dans l'ancien projet : 3–5, 6–8, 9–11, 12–13, 14 coups et plus).
- **Le défi du jour** (bonus) : le même défi pour tout le monde, choisi d'après la date dans la banque.

**Le défi en cours** (même plan que la partie)

```
DÉFI · NIVEAU 3 · PLAN N° 2013-G4821
■ TRIANGLE BLEU · pour Boussole
OBJECTIF : 7 coups          COUPS JOUÉS : 4
─────────────────────────────────────────
NOMENCLATURE   1 Boussole ↑ C5 · 2 Radar → …
─────────────────────────────────────────
INDICES  ① ② ③ ④ ⑤          (coût affiché avant)
[ Annuler le coup ]  [ Revenir au départ ]
```

- L'objectif (longueur optimale) est affiché ; pas de chrono qui presse, le temps écoulé en petit.
- Annuler le coup, revenir au départ ; aperçu du coup au survol (décision 17).
- **Les indices en 5 paliers**, coût affiché avant de révéler : ① les **cases d'approche** à 1 coup de la cible, ② celles à 2 coups, ③ quels robots bougent, ④ le premier coup, ⑤ la solution complète tracée. Les paliers 1 et 2 viennent de la carte des distances, les paliers 3 à 5 de la solution optimale : l'interface ne calcule aucune règle.
- **Le mode entraînement** : chaque coup est aussitôt classé ✓ optimal, = sans progrès ou ✗ éloigne (classement de la décision 20). Pas d'étoiles dans ce mode.

**La fin du défi**
- **Étoiles** : ★★★ optimal sans indice ; ★★ optimal avec un indice des paliers 1 ou 2, ou un coup de plus que l'optimum sans indice ; ★ réussi autrement ; avec les paliers 4 ou 5, « résolu avec aide », sans étoile.
- Le volet « Votre solution » de l'analyse (courbe de distance, classement des coups, coup décisif).
- Boutons : **Défi suivant** (même niveau, principal), Réessayer, Changer de niveau.
- **Le niveau qui s'adapte** : après trois ★★★, on propose le niveau au-dessus ; après deux échecs ou « résolu avec aide » de suite, le niveau en dessous. Le joueur accepte ou refuse.

**Limite connue** : la longueur optimale ne mesure qu'en partie la difficulté (voir `notes-conception.md`, section 10). À citer dans le rapport.

### Décision 24 : l'Atelier

| Fonction | Priorité | Détail |
|---|---|---|
| D'où vient la position | Indispensable | Tirer au hasard (fourni par la logique) ; coller une référence du plan ; ouvrir depuis une analyse ; **bibliothèque de planches** enregistrées sous un nom (3 à 5 préparées avant la soutenance). |
| Modifier la position | Indispensable | Glisser-déposer les robots, cliquer sur une cible pour la choisir, choisir l'édition, tirer un autre plateau. Une position impossible est refusée par la logique, la raison s'affiche sur la case en cause. |
| « Faire résoudre par l'IA » | Indispensable | Escalier IDA\* en direct, « l'IA trace son plan », volets « La recherche » et « La preuve » avec les calques. |
| **Mode présentation** | Important | Plein écran, en étapes : ① la position ▸ ② la recherche ▸ ③ la preuve ▸ ④ la solution ▸ ⑤ l'heuristique. Espace ou flèche droite pour avancer (la télécommande du vidéoprojecteur envoie souvent ces touches, à vérifier avec le matériel). Texte agrandi, seul l'utile de l'étape affiché. |
| **Exporter le plan en image** | Important | Le plan tel qu'affiché (calques, tracé), en haute définition, fond clair ou sombre, avec sa référence du plan : figures du rapport reproductibles. |
| Réglages avancés de la résolution | Bonus | Limite de temps, profondeur maximale, robots autorisés : montrer la preuve partielle (« pas de solution trouvée à temps, mais aucune de moins de N coups ») et la construction des niveaux de l'IA. |

- Pas de comparaison Prolog / Python à l'écran (décision 6) : l'Atelier utilise le solveur choisi dans les paramètres.
- L'interface ne calcule aucune règle : validation des positions et tirage des plateaux viennent de la logique.

### Décision 25 : accueil, fin de partie, l'équipe et les règles, paramètres, pause

| Écran | Contenu | Priorité |
|---|---|---|
| **Accueil** | Titre RASENDE ROBOTER en lettrage technique et menu à gauche ; à droite, un plan de démonstration vivant (un robot rejoue une solution en boucle, plan fixe avec « moins d'animations »). | Important |
| | Menu rangé par fréquence d'usage ; pastille « défi du jour » sur le bouton Défis. | Indispensable |
| | Le cartouche sert de générique : « Dessiné par : équipe interface · Calculs : équipe IA · Règles : équipe logique · UTBM, AI41, 2026 ». | Bonus |
| **Fin de partie** | Classement en procès-verbal de résultats : rang, joueur, cibles gagnées (symboles). | Indispensable |
| | Statistiques exactes par joueur : précision (part des coups optimaux dans ses démonstrations réussies), écart moyen à l'optimum ; avec une IA, « l'IA a gagné 3 manches sur 8 ». | Important |
| | Boutons Rejouer (même équipage, principal), Accueil, Exporter le résumé en image. | Bonus pour l'export |
| **L'équipe et les règles** | Règles en courtes animations sur de petits plans, une par règle ; onglets 1999 et 2013, changements de 2013 mis en évidence. | Indispensable |
| | Fiches techniques des 5 robots : trois vues, cotes, nom, lettre, caractère. | Important |
| | Page « Comment pense l'IA » : IDA\* et l'heuristique expliquées avec une mini-démonstration. | Important |
| **Paramètres** | Jeu : solveur (Prolog ou Python) avec son état en direct (« Solveur Python prêt ✓ » ou « introuvable » avec la raison), aussi outil de contrôle pour l'assemblage. | Indispensable |
| | Affichage : thème (Calque ou Cyanotype), taille du texte jusqu'à 200 %, contraste élevé, « moins d'animations ». | Indispensable |
| | Changements appliqués aussitôt avec aperçu, mémorisés automatiquement ; bouton « Rétablir les valeurs par défaut ». | Important |
| | Langue (décision 26) ; son : volume de la musique, volume des effets, couper tout (décision 27). | Indispensable |
| **Pause** | Par-dessus le plan voilé (on ne voit plus les robots : personne ne gagne de temps de réflexion). | Indispensable |
| | Reprendre (principal, Échap), Revoir les règles, Affichage, Abandonner la manche, Quitter la partie (avec confirmation). Pendant la réflexion ou le sablier, la reprise suit la décision 28. | Indispensable |
| | Le chrono et la réflexion de l'IA s'arrêtent (garanti par la logique). | Indispensable |

### Décision 30 : l'écran cible

**Les tailles** (en pixels effectifs, après la mise à l'échelle de Windows)

| Rôle | Taille | Référence |
|---|---|---|
| Référence de conception | 1920 × 1080 (16:9) | La plus répandue (Steam, octobre 2026) |
| Vidéoprojecteur de salle le plus probable | 1280 × 800 (WXGA, 16:10) | Très courant en enseignement (Epson, guides éducation) |
| À vérifier aussi | 1366 × 768, 1920 × 1200, 1024 × 768 (XGA, 4:3) | Portables anciens, écrans 16:10, vieux vidéoprojecteurs |
| Pire cas pris en charge | 800 × 600 (SVGA) | Encore cité pour les vidéoprojecteurs d'enseignement (ViewSonic) |
| Fenêtre minimale | 800 × 600 | Couvre le pire cas et un 1366 × 768 à 125 % (1093 × 614) |

**Les dispositions** (points de rupture de Microsoft)
- **Grande** (largeur ≥ 1008) : plateau à gauche, cartouche complet à droite.
- **Moyenne** (641 à 1007) : disposition compacte ; cartouche plus étroit, escalier de l'IA replié en une ligne dépliable, nomenclature réduite aux derniers coups. Dans une fenêtre plus haute que large, le cartouche passe sous le plateau.
- **Petite** (≤ 640) : non prise en charge.
- Textes, chrono et annonces sont dimensionnés d'après la taille d'une case (grille commune, décision 19).

**La mise à l'échelle** : Qt 6 suit la mise à l'échelle de chaque écran (« Per-Monitor DPI Aware V2 ») ; dessins vectoriels nets à toutes les tailles. À vérifier à 100 %, 125 % et 150 %, et en déplaçant la fenêtre entre deux écrans de mises à l'échelle différentes.

**Le plein écran** : démarrage en fenêtre ; F11 bascule en plein écran (dernier choix retenu) ; le mode présentation passe en plein écran automatiquement, sur l'écran où se trouve la fenêtre. Bonus plus tard : une vue présentateur.

**Le préréglage « Projection »** : thème Calque, contraste élevé, et **taille de texte calculée** pour que le plus petit texte à lire pendant une partie (prénoms, annonces, consigne) mesure au moins **2,5 % de la hauteur de l'image**, comme le recommande l'outil Draper fondé sur la norme AVIXA DISCAS. Un second clic rétablit les réglages précédents.

**La matrice de tests** (sur les deux thèmes) : 1920 × 1080 à 100, 125 et 150 % ; 1280 × 800 ; 1366 × 768 ; 1024 × 768 ; 800 × 600 ; une fenêtre en hauteur ; deux écrans de mises à l'échelle différentes ; **le vrai vidéoprojecteur de la salle, lu depuis le fond** (définition native à relever avant la soutenance).

### Décision 31 : les six groupes validés

| Groupe | Contenu | Référence qui le soutient |
|---|---|---|
| **Langues** | Système de traduction officiel de Qt (`qsTr`, `lupdate`, `lrelease`, Qt Linguist, `qt_add_translations` dans CMake), qui gère les pluriels. Mêmes noms et lettres de robots dans les deux langues ; seuls les noms de couleurs dans les phrases sont traduits. | Documentation Qt « Internationalization with Qt ». Les lettres traduites se télescoperaient (*Blue*, *Black*). |
| **Son et musique** | Musique instrumentale minimaliste ou ambiante, jamais chantée, plus discrète pendant la réflexion. Sons sobres et « techniques » (glissement, contact du mur, tic des 10 dernières secondes, annonce, manche gagnée). Chaque son important a un signal visuel. Volumes séparés (musique, effets) et coupure totale. Sources Kenney (CC0), Incompetech (CC BY 4.0), Freesound (licence son par son), et un **fichier des crédits**. Lecture avec QtMultimedia. | Mini Metro (Disasterpeace) ; *Journal of Cognition* 2023 sur la musique chantée ; Game Accessibility Guidelines (« aucune information essentielle par le son seul », « volumes séparés ») ; licences CC. |
| **Fabrication des pièces** | Deux niveaux de détail (riche dans les fiches, simplifié sur le plateau) ; test de la silhouette ; même épaisseur de trait et même niveau de simplification partout ; SVG dessinés par nous (Inkscape), affichés avec VectorImage ou convertis avec `svgtoqml` ; Kenney (CC0) seulement en inspiration, aucune illustration officielle. | Guides de dessin pour le jeu vidéo (Unity) ; documentation Qt VectorImage ; licence CC0 de Kenney. |
| **Vortex et cible de la manche** | Vortex en spirale aux 4 couleurs, seule pièce multicolore, reconnaissable à sa forme ; il ne tourne plus avec « moins d'animations ». Cible en cours sur l'aplat jaune et reproduite en grand dans le bloc central ; les 16 autres cibles discrètes, au trait. | WCAG 1.4.1 (la couleur ne doit pas être le seul moyen de transmettre une information) ; critères Apple « Reduced Motion » (effets de tourbillon). |
| **Inclinaison du robot** | En plus du glissement décidé (décision 17), le robot s'incline légèrement en glissant et se redresse à l'arrêt ; coupé avec « moins d'animations ». | Principe d'animation « follow through and overlapping action » (les 12 principes de Disney, Thomas et Johnston, 1981), appliqué aux interfaces (Interaction Design Foundation). |
| **Structure de départ** | Partir de la structure du prototype de l'ami : module QML, singletons `Theme` et `Reglages`, réglages mémorisés, panneau de recherche de l'IA. Son singleton `Textes` est remplacé par le système de traduction de Qt. | Bonnes pratiques Qt Quick (séparer interface et logique, singletons, contrôles fournis). |

### Décision 32 : l'architecture du frontend

```
┌──────────────────────────────────────────────────────────────────┐
│ 1. LES ÉCRANS (QML)                ce qu'on voit                 │
│    écrans · plan · cartouche · composants communs                │
│    → lisent des propriétés, appellent des actions. Aucune règle. │
├──────────────────────────────────────────────────────────────────┤
│ 2. LES MODÈLES DE VUE (C++ avec Qt)   ce que les écrans affichent │
│    Partie · Analyse · Défi · Atelier · Clavier · Sons · Export   │
├──────────────────────────────────────────────────────────────────┤
│ 3. LES PORTS (C++ pur, notre interface interne)                  │
│    Port Jeu · Port Solveur · Port Défis                          │
├───────────────────────────────┬──────────────────────────────────┤
│ 4a. ADAPTATEURS DE DÉVELOPPEMENT │ 4b. ADAPTATEURS RÉELS          │
│    Fausse logique                │    Jonction avec la logique   │
│    Faux solveur                  │    Client des solveurs        │
│                                  │    (QProcess, JSON)           │
└───────────────────────────────┴──────────────────────────────────┘
```

1. **Écrans (QML)** : aucune règle du jeu. Quatre dossiers : écrans, plan, cartouche, composants communs. Navigation avec `StackView`.
2. **Modèles de vue (C++ avec Qt)** : exposés au QML comme types QML ou singletons ; pas de propriétés de contexte ; le C++ ne manipule jamais le QML. Les listes (joueurs, robots, coups) sont des modèles de liste Qt.
3. **Ports (C++ pur)** : Jeu (état, actions, événements), Solveur (résoudre, progrès, distances, arrêter, version), Défis (banque).
4. **Adaptateurs** : fausse logique et faux solveur (des « fakes » qui fonctionnent, avec des positions et réponses préparées) pendant le développement ; jonction avec la logique et client des solveurs (`QProcess`, format JSON de l'équipe IA) à réception de leur code.

**Stratégie de tests**

| Niveau | Outil | Ce qu'on vérifie |
|---|---|---|
| Modèles de vue | Qt Test, avec la fausse logique | Le comportement (phases, annonces, analyse) ; la majorité des tests. |
| Composants QML | Qt Quick Test | L'affichage de chaque composant. |
| Code QML | qmllint (à lancer régulièrement, il ne tourne pas tout seul) | Les erreurs de QML. |
| Tests de contrat | Qt Test | Les mêmes tests sur la fausse logique puis sur la jonction réelle : tout écart est localisé. Outil central du contrôle qualité. |
| Rendu | Captures reproductibles, tests avec des personnes | Décisions 21 et 30. |

**Arborescence**

```
frontend/
  src/app/                 démarrage
  src/presentation/        modèles de vue
  src/ports/               interfaces internes
  src/adaptateurs/fausse_logique/  solveurs/  logique/
  qml/ecrans/  qml/plan/  qml/cartouche/  qml/commun/
  ressources/svg/  sons/  musiques/  traductions/  CREDITS.md
  tests/presentation/  tests/qml/  tests/contrat/
```

### Décision 33 : priorités et ordre de construction

**Indispensable (garanti pour la soutenance)**
- Fondations : architecture (ports, fausse logique, faux solveur), jonction avec la logique et client des solveurs, tests de contrat.
- Plan d'ingénieur de base : grille et repères, murs, bloc central, cibles géométriques, vortex, trajectoire en cotes, thème Calque.
- Les 5 robots en version plateau (vue de dessus, lettre) et les deux éditions (5e robot, barrières diagonales).
- Écrans : Accueil (simple), Préparation, Partie (phases, buzzers et pavé, sablier, démonstration, nomenclature, bande des phases), Fin de manche courte (verdict, tracé de l'IA), Fin de partie, Paramètres (solveur et état, thème, taille du texte), Pause et sa règle.
- IA visible de base : panneau et escalier, preuve d'optimalité, « l'IA trace son plan ».
- Atelier de base : tirer une position, coller une référence, bibliothèque de planches, modifier, « Faire résoudre par l'IA ».
- Accessibilité de base : lettres sur les robots, jamais la couleur seule, tout au clavier, texte agrandissable.
- Tous les textes par le système de traduction de Qt dès le début (français) ; matrice de tests d'écran, vidéoprojecteur compris.

**Important**
- Analyse détaillée (trois volets, courbe de distance, classement des coups, carte des distances, pas à pas).
- Mode présentation et export en image de l'Atelier.
- Mode Défi de base (choix, défi en cours, indices, étoiles).
- Traduction anglaise complète.
- Thème Cyanotype, préréglage « Projection », « moins d'animations ».
- Animations riches (glissement réaliste, crayon, rebond, inclinaison), aperçu du coup, repérage des cases, nom au survol, cadre-sablier.
- Son et musique.
- Fiches techniques des robots, règles animées, page « Comment pense l'IA ».
- Schéma du clavier et test des buzzers.

**Souhaitable (réserve d'environ 20 %)**
- Carte de l'exploration, mode entraînement, niveau qui s'adapte, défi du jour, statistiques de fin de partie, générique dans le cartouche, réglages avancés de l'Atelier, export du résumé, plan de démonstration vivant de l'accueil.

**Pas cette fois**
- Vue présentateur, téléphones-manettes, jeu en réseau, comparaison Prolog / Python à l'écran (décision 6), fenêtres de moins de 640 pixels de large, classement des défis de type Glicko.

**Ordre de construction**
1. Le squelette qui marche : fenêtre, plateau simple, fausse logique, un robot qu'on déplace, faux solveur qui affiche une solution.
2. Tranche 1 : une partie complète entre joueurs.
3. Tranche 2 : l'IA visible et la partie contre l'IA.
4. Tranche 3 : l'Atelier (la soutenance est alors assurée).
5. La jonction réelle, dès réception du code des autres équipes (à tout moment).
6. Les « importants », puis les « souhaitables » selon le temps restant.

### Les besoins du frontend envers la logique (à vérifier dans leur code à la jonction)

Ce ne sont pas des exigences imposées (décision 29) : c'est la liste de ce dont nos écrans ont besoin. À la jonction, on vérifie ce que leur code fournit déjà, et l'on adapte ou l'on complète de notre côté. Elle sert aussi de grille de contrôle qualité.

**Bilan de la jonction (30/11, décision 42).** Fournis par la logique : tirer, valider (avec la raison et la case en cause), lire et produire une référence (notation avec les faces) ; les messages sont des **codes** traduits par le frontend ; la pause arrête le chrono de la logique. Pas encore : la banque de défis et la carte des distances (écrans Défis, solveur). Le relais `ModeleIA` reste dans le frontend : il sera revu à la jonction avec l'IA.

- Une **banque de défis** rangée par édition et par niveau : pour chaque défi, la position, la cible, la longueur optimale et la **solution optimale** (d'où l'interface tire les indices 3 à 5).
- La **carte des distances** de chaque défi, pour les indices « cases d'approche » et le mode entraînement (ou un moyen de la demander au solveur).
- Pour l'Atelier (décision 24) : **tirer une position** (plateau, robots, cible) pour une édition, **valider une position** modifiée à la main en donnant la raison d'un refus et la case en cause, et **lire ou produire une référence du plan**.
- Pour l'IA adversaire (décision 35) : en attendant la jonction, le modèle de vue `ModeleIA` joue un rôle de relais qui prend trois décisions de comportement. **À comparer à leur code**, et à retirer du frontend si la logique s'en charge déjà :
  1. l'IA annonce dès que le solveur répond, en annonçant la longueur de sa solution ;
  2. pendant sa démonstration, l'IA joue un coup toutes les 700 ms et les humains ne peuvent ni jouer ni abandonner (« seul le démonstrateur joue ») ;
  3. une réponse reçue pendant la pause est annoncée à la reprise.
- **La langue des messages de la logique** (décision 40) : les raisons de refus d'une position (Atelier) et les autres messages viennent de la logique et s'affichent tels quels. À voir à la jonction : des codes que le frontend traduit, ou des messages déjà dans les deux langues.
- Pour la pause (décision 25) : **arrêter le chrono et la réflexion de l'IA** (y compris son temps de réflexion simulé), puis les reprendre exactement où ils en étaient.

### Les besoins du frontend envers l'IA (à vérifier dans leur code à la jonction)

Même principe : ce que nos écrans aimeraient recevoir des solveurs. Ce qui manque à la jonction se traduit par un affichage plus simple (par exemple, l'escalier sans le détail par profondeur), jamais par un blocage.

- Des messages de **progrès** pendant la recherche (profondeur, positions explorées, temps), pour le panneau « l'IA réfléchit » et la preuve d'optimalité. Pour l'escalier de recherche (décision 19), il faut le nombre de positions explorées **par profondeur**, et le signal « profondeur terminée sans solution ».
- La **table des distances** de l'heuristique, pour la carte des distances (amélioration 2).
- En bonus, un **résumé de l'exploration** par case, pour la carte de l'exploration (amélioration 3).
- La **distance exacte** (nombre minimal de coups restants) depuis chaque position intermédiaire de la solution d'un joueur, pour la courbe de distance et le classement des coups (décision 20). Quelques résolutions courtes par manche.
- Pour l'IA adversaire (décision 35) : **ce que veulent dire les niveaux** facile, moyen et difficile, et **quand l'IA annonce** pendant la manche (équipe IA ou équipe logique, à voir dans leur code).
- Répondre à une demande **« version »** (nom du solveur, langage, version du protocole), pour afficher l'état du solveur dans les paramètres (décision 25).
- En bonus, pour l'Atelier : respecter une **limite de temps**, une **profondeur maximale** et une liste de **robots autorisés** donnés dans la demande, et renvoyer la borne prouvée quand le temps est dépassé.

### Décision 7 : comment l'interface parle aux solveurs

C'est la même approche que les moteurs d'échecs et leurs interfaces (protocole UCI) : le moteur et l'interface sont deux programmes séparés qui échangent du texte.

Exemple d'échange proposé le 20/11 (le format retenu, décision 46, est décrit dans `ia/README.md`) :

```
interface → solveur   {"type":"solve", "board":{...}, "robots":{...}, "target":{...}}
solveur → interface   {"type":"progress", "depth":4, "explored":15230}
solveur → interface   {"type":"solution", "moves":[["red","up"],["blue","left"]]}
interface → solveur   {"type":"stop"}
```

Ce que ça apporte :
- Prolog et Python sont traités exactement de la même façon. Changer de solveur revient à lancer un autre programme.
- Un solveur se teste seul dans un terminal, sans l'interface. L'équipe IA n'attend donc pas le frontend.
- Si un solveur plante, le jeu continue.
- Le solveur peut envoyer ses progrès au fur et à mesure, ce qui permet d'afficher la recherche en direct.

Options écartées :
- **Un petit serveur web local par solveur** : trop d'infrastructure (ports, serveur dans chaque langage), et le suivi en direct est plus compliqué.
- **Prolog et Python intégrés dans le programme C++** : deux intégrations fragiles à compiler sous Windows. Un plantage du solveur ferait tomber le jeu, et changer de solveur obligerait à recompiler.

## 2. Propositions à confirmer

Rien pour l'instant. Le tri du 23/11 a montré que presque toutes les propositions étaient couvertes par des décisions ; les autres sont devenues la décision 31.

## 3. Choix ouverts (déjà évoqués, pas encore tranchés)

Aucun de notre ressort pour l'instant.

## 4. Pas encore vérifié

- **Les plateaux** (disposition du jeu commercial ou plateaux faits maison) : choix de l'équipe logique (décision 29). L'interface affiche les plateaux fournis, quels qu'ils soient.
