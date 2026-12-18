:- encoding(utf8).
/*  plateau.pl : plateau et règles de Rasende Roboter, partagés par les solveurs Prolog.

    Ces règles sont les mêmes que celles de ia/python/plateau.py et du modèle C++
    (Plateaux::glisser, verifierSolution). Aucune recherche ici : BFS, DFS, A* et IDA*
    peuvent tous charger ce module.

    Représentations :
      - une case est l'entier Y*16 + X (colonne X de 0 à 15, ligne Y de 0 à 15, ligne 0 en haut) ;
      - une direction est un entier : 0 = N, 1 = E, 2 = S, 3 = O (un quart de tour = +1) ;
      - un robot est un indice : 0 = R, 1 = V, 2 = B, 3 = J, 4 = N (noir, 2013 seulement) ;
      - un état est  etat(Positions, Dernier, Axes)  :
          Positions : liste des cases des robots, dans l'ordre R V B J (N) ;
          Dernier   : Robot-DirectionArrivée du dernier coup (1999), ou `aucun` ;
          Axes      : 2 bits par robot (1 = a roulé à la verticale, 2 = à l'horizontale) ;
      - une position (une manche) est
          position(Edition, Murs, Diagonales, Cible, Gagnants, Depart)
        où Murs et Diagonales sont des termes de 256 arguments, lus avec arg/3.
*/
:- module(plateau,
          [ lire_position/2,      % +Texte, -Position
            lire_position/3,      % +Texte, +DossierFaces, -Position
            lire_plateau/2,       % +Dict, -Position   (plateau envoyé en entier par le jeu)
            lire_demande/2,       % +Message, -Position (notation ou plateau)
            successeur/4,         % +Position, +Etat, -Coup, -NouvelEtat   (par retour arrière)
            glisser/7,            % +Position, +Positions, +Robot, +Dir, -Case, -DirArrivee, -Axes
            est_but/2,            % +Position, +Etat
            lettre_robot/2,       % ?Indice, ?Lettre
            lettre_direction/2    % ?Indice, ?Lettre
          ]).

:- use_module(library(lists)).
:- use_module(library(apply)).
:- use_module(library(http/json)).

% Dossier des faces, déduit de l'emplacement de ce fichier (ia/prolog/ -> logique/donnees/faces).
:- dynamic dossier_source/1.
:- prolog_load_context(directory, D), asserta(dossier_source(D)).

dossier_faces(Dossier) :-
    dossier_source(Ici),
    atomic_list_concat([Ici, '/../../logique/donnees/faces'], Relatif),
    absolute_file_name(Relatif, Dossier).

taille(16).
couleurs([rouge, vert, bleu, jaune, noir]).
lettre_robot(I, L)     :- nth0(I, ['R', 'V', 'B', 'J', 'N'], L).
lettre_direction(D, L) :- nth0(D, ['N', 'E', 'S', 'O'], L).

% pas(+Direction, -DX, -DY)
pas(0,  0, -1).
pas(1,  1,  0).
pas(2,  0,  1).
pas(3, -1,  0).

% Déviation par une diagonale : deviation(+Sens, +DirectionAvant, -DirectionApres).
deviation('/',  0, 1).   deviation('/',  1, 0).   deviation('/',  2, 3).   deviation('/',  3, 2).
deviation('\\', 0, 3).   deviation('\\', 1, 2).   deviation('\\', 2, 1).   deviation('\\', 3, 0).

% Coin haut-gauche de chaque quart : haut gauche, haut droite, bas droite, bas gauche.
decalage(0, 0, 0).   decalage(1, 8, 0).   decalage(2, 8, 8).   decalage(3, 0, 8).

erreur(Message) :- throw(erreur_position(Message)).

/* ---------------------------------------------------------------------------
   Construction du plateau
   --------------------------------------------------------------------------- */

% Un mur sépare deux cases : on le pose des deux côtés.
ajouter_mur(Murs, X, Y, D) :-
    poser_bit(Murs, X, Y, D),
    pas(D, DX, DY),
    VX is X + DX,
    VY is Y + DY,
    Oppose is (D + 2) mod 4,
    (   between(0, 15, VX), between(0, 15, VY)
    ->  poser_bit(Murs, VX, VY, Oppose)
    ;   true
    ).

poser_bit(Murs, X, Y, D) :-
    Index is Y*16 + X + 1,
    arg(Index, Murs, Avant),
    Apres is Avant \/ (1 << D),
    nb_setarg(Index, Murs, Apres).

% Tourne une case de la face de `Place` quarts de tour, puis la décale.
placer(X0, Y0, Place, X, Y) :-
    tourner(Place, X0, Y0, X1, Y1),
    decalage(Place, DX, DY),
    X is X1 + DX,
    Y is Y1 + DY.

tourner(0, X, Y, X, Y) :- !.
tourner(N, X0, Y0, X, Y) :-
    X1 is 7 - Y0,
    Y1 is X0,
    N1 is N - 1,
    tourner(N1, X1, Y1, X, Y).

% Assemble les 4 faces : Murs, Diagonales et la liste des cible(Couleur, Forme, Case).
construire_plateau(Noms, Dossier, Murs, Diagonales, Cibles) :-
    functor(Murs, murs, 256),
    functor(Diagonales, diagonales, 256),
    forall(between(1, 256, I),
           ( nb_setarg(I, Murs, 0), nb_setarg(I, Diagonales, 0) )),
    forall(between(0, 15, I),                         % les bords
           ( ajouter_mur(Murs, I, 0, 0), ajouter_mur(Murs, I, 15, 2),
             ajouter_mur(Murs, 0, I, 3), ajouter_mur(Murs, 15, I, 1) )),
    forall(( member(X, [7, 8]), member(Y, [7, 8]), between(0, 3, D) ),   % le bloc central
           ajouter_mur(Murs, X, Y, D)),
    maplist(charger_face(Dossier), Noms, Faces),
    findall(Marque, ( member(F, Faces), get_dict(marque, F, Marque) ), Marques),
    sort(Marques, Distinctes),
    (   length(Distinctes, 4)
    ->  true
    ;   erreur("deux faces ont la même marque : plateau impossible")
    ),
    forall(nth0(Place, Faces, Face), poser_face(Murs, Diagonales, Place, Face)),
    findall(cible(Couleur, Forme, Case),
            ( nth0(Place, Faces, Face),
              get_dict(cibles, Face, Liste),
              member(C, Liste),
              get_dict(x, C, X0), get_dict(y, C, Y0),
              get_dict(couleur, C, Couleur), get_dict(forme, C, Forme),
              placer(X0, Y0, Place, X, Y),
              Case is Y*16 + X ),
            Cibles).

charger_face(Dossier, Nom, Face) :-
    atomic_list_concat([Dossier, '/', Nom, '.json'], Fichier),
    (   exists_file(Fichier)
    ->  setup_call_cleanup(open(Fichier, read, In, [encoding(utf8)]),
                           json_read_dict(In, Face, [value_string_as(atom)]),
                           close(In))
    ;   format(string(M), "face introuvable : ~w", [Fichier]),
        erreur(M)
    ).

poser_face(Murs, Diagonales, Place, Face) :-
    get_dict(murs, Face, ListeMurs),
    forall(member(Mur, ListeMurs),
           ( get_dict(x, Mur, X0), get_dict(y, Mur, Y0), get_dict(cotes, Mur, Cotes),
             placer(X0, Y0, Place, X, Y),
             atom_chars(Cotes, Lettres),
             forall(member(L, Lettres),
                    ( lettre_direction(I, L),
                      D is (I + Place) mod 4,
                      ajouter_mur(Murs, X, Y, D) )) )),
    get_dict(diagonales, Face, ListeDiagonales),
    couleurs(Couleurs),
    forall(member(Diag, ListeDiagonales),
           ( get_dict(x, Diag, X0), get_dict(y, Diag, Y0),
             get_dict(couleur, Diag, Couleur), get_dict(sens, Diag, Sens0),
             placer(X0, Y0, Place, X, Y),
             (   Place mod 2 =:= 1                    % un quart de tour inverse la pente
             ->  ( Sens0 == '/' -> Sens = '\\' ; Sens = '/' )
             ;   Sens = Sens0
             ),
             nth0(Robot, Couleurs, Couleur),
             Index is Y*16 + X + 1,
             nb_setarg(Index, Diagonales, diag(Robot, Sens)) )).

/* ---------------------------------------------------------------------------
   Lecture de la notation
     « 1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:R-hexagone »
   Les erreurs sont lancées sous la forme  erreur_position(Message).
   --------------------------------------------------------------------------- */

lire_position(Texte, Position) :-
    dossier_faces(Dossier),
    lire_position(Texte, Dossier, Position).

lire_position(Texte, Dossier,
              position(Edition, Murs, Diagonales, Cible, Gagnants,
                       etat(Positions, aucun, 0))) :-
    split_string(Texte, "|", " ", Parties),
    (   Parties = [PEdition, PFaces, PRobots, PCible]
    ->  true
    ;   erreur("notation attendue : édition | 4 faces | robots | cible")
    ),
    lire_edition(PEdition, Edition),
    lire_faces(PFaces, Edition, Noms),
    construire_plateau(Noms, Dossier, Murs, Diagonales, Cibles),
    (   Edition =:= 1999 -> NbRobots = 4 ; NbRobots = 5 ),
    lire_robots(PRobots, NbRobots, Edition, Diagonales, Positions),
    lire_cible(PCible, NbRobots, Cibles, Cible, Gagnants).

lire_edition(Texte, Edition) :-
    (   number_string(E, Texte), memberchk(E, [1999, 2013])
    ->  Edition = E
    ;   erreur("notation attendue : édition | 4 faces | robots | cible")
    ).

lire_faces(Texte, Edition, Noms) :-
    mots(Texte, Mots),
    (   length(Mots, 4), maplist(face_valide(Edition), Mots)
    ->  maplist(en_atome, Mots, Noms)
    ;   erreur("4 faces valides pour cette édition sont attendues")
    ).

face_valide(Edition, Mot) :-
    string_chars(Mot, [Quart, Lettre]),
    memberchk(Quart, ['1', '2', '3', '4']),
    (   Edition =:= 1999 -> Valides = ['A', 'B'] ; Valides = ['A', 'B', 'C', 'D'] ),
    memberchk(Lettre, Valides).

mots(Texte, Mots) :-
    split_string(Texte, " ", " ", Brut),
    exclude(==(""), Brut, Mots).

en_atome(Chaine, Atome) :- atom_string(Atome, Chaine).

lire_robots(Texte, NbRobots, _Edition, Diagonales, Positions) :-
    mots(Texte, Mots),
    (   length(Mots, NbRobots)
    ->  true
    ;   format(string(M), "~d robots attendus", [NbRobots]),
        erreur(M)
    ),
    numlist(1, NbRobots, Numeros),
    maplist(robot_numero(Diagonales), Numeros, Mots, Positions),
    (   is_set(Positions) -> true ; erreur("deux robots sur la même case") ).

robot_numero(Diagonales, Numero, Mot, Case) :-
    I is Numero - 1,
    lire_robot(I, Mot, Diagonales, Case).

lire_robot(I, Mot, Diagonales, Case) :-
    lettre_robot(I, Lettre),
    (   split_string(Mot, ":", "", [Nom, Coordonnees]),
        atom_string(Lettre, Nom),
        split_string(Coordonnees, ",", "", [PX, PY]),
        number_string(X, PX), number_string(Y, PY),
        between(0, 15, X), between(0, 15, Y)
    ->  true
    ;   format(string(M), "robot mal écrit : ~s", [Mot]),
        erreur(M)
    ),
    Case is Y*16 + X,
    Index is Case + 1,
    arg(Index, Diagonales, SurDiagonale),
    (   ( SurDiagonale \== 0 ; ( memberchk(X, [7, 8]), memberchk(Y, [7, 8]) ) )
    ->  format(string(M2), "case interdite pour le robot ~s", [Mot]),
        erreur(M2)
    ;   true
    ).

lire_cible(Texte, NbRobots, Cibles, Case, Gagnants) :-
    (   string_concat("cible:", Nom, Texte)
    ->  true
    ;   erreur("cible attendue : cible:B-triangle ou cible:vortex")
    ),
    (   Nom == "vortex"
    ->  Couleur = null, Forme = vortex,
        Dernier is NbRobots - 1,
        numlist(0, Dernier, Gagnants)
    ;   (   split_string(Nom, "-", "", [PLettre, PForme]),
            atom_string(Lettre, PLettre),
            memberchk(Lettre, ['R', 'V', 'B', 'J']),
            lettre_robot(Robot, Lettre),
            couleurs(Couleurs), nth0(Robot, Couleurs, Couleur),
            atom_string(Forme, PForme)
        ->  Gagnants = [Robot]
        ;   format(string(M), "cible inconnue : ~s", [Nom]),
            erreur(M)
        )
    ),
    (   memberchk(cible(Couleur, Forme, Case0), Cibles)
    ->  Case = Case0
    ;   format(string(M2), "cible absente de ce plateau : ~s", [Nom]),
        erreur(M2)
    ).

/* ---------------------------------------------------------------------------
   Lecture d'un plateau envoyé en entier par le jeu (Atelier : plateau modifié,
   qui n'a pas de notation), même format qu'en Python :
     _{edition: 1999, walls: [256 masques, bit D = mur dans la direction D],
       diagonals: [_{x: 3, y: 5, robot: 'V', sens: '/'}],
       robots: [[X, Y], ...] dans l'ordre R V B J (N),
       target: _{x: 9, y: 4, robot: 'R'}}        robot null : vortex
   --------------------------------------------------------------------------- */

lire_demande(Message, Position) :-
    (   get_dict(board, Message, Plateau)
    ->  lire_plateau(Plateau, Position)
    ;   get_dict(position, Message, Texte), atom(Texte)
    ->  lire_position(Texte, Position)
    ;   erreur("position absente ou invalide")
    ).

lire_plateau(Plateau, position(Edition, Murs, Diagonales, Cible, Gagnants,
                               etat(Positions, aucun, 0))) :-
    (   is_dict(Plateau), get_dict(edition, Plateau, Edition), memberchk(Edition, [1999, 2013])
    ->  true
    ;   erreur("plateau invalide : édition 1999 ou 2013 attendue")
    ),
    (   get_dict(walls, Plateau, Masques), is_list(Masques), length(Masques, 256),
        forall(member(M, Masques), ( integer(M), between(0, 15, M) ))
    ->  true
    ;   erreur("plateau invalide : 256 masques de murs attendus")
    ),
    functor(Murs, murs, 256),
    functor(Diagonales, diagonales, 256),
    forall(between(1, 256, I),
           ( nb_setarg(I, Murs, 0), nb_setarg(I, Diagonales, 0) )),
    forall(( nth0(Case, Masques, Masque), between(0, 3, D), Masque >> D /\ 1 =:= 1 ),
           ( X is Case mod 16, Y is Case // 16,
             ajouter_mur(Murs, X, Y, D) )),           % posés des deux côtés, comme les faces
    forall(between(0, 15, I),                         % les bords, même s'ils manquent
           ( ajouter_mur(Murs, I, 0, 0), ajouter_mur(Murs, I, 15, 2),
             ajouter_mur(Murs, 0, I, 3), ajouter_mur(Murs, 15, I, 1) )),
    (   get_dict(diagonals, Plateau, ListeDiagonales) -> true ; ListeDiagonales = [] ),
    forall(member(Diag, ListeDiagonales), poser_diagonale(Diagonales, Diag)),
    (   Edition =:= 1999 -> NbRobots = 4 ; NbRobots = 5 ),
    (   get_dict(robots, Plateau, Robots), is_list(Robots), length(Robots, NbRobots)
    ->  true
    ;   format(string(MR), "~d robots attendus en ~d", [NbRobots, Edition]),
        erreur(MR)
    ),
    maplist(case_de_robot(Diagonales), Robots, Positions),
    (   is_set(Positions) -> true ; erreur("deux robots sur la même case") ),
    (   get_dict(target, Plateau, C), is_dict(C),
        get_dict(x, C, CX), get_dict(y, C, CY), get_dict(robot, C, R)
    ->  true
    ;   erreur("cible absente")
    ),
    case_valide(CX, CY, Cible),
    (   R == null
    ->  Dernier is NbRobots - 1,
        numlist(0, Dernier, Gagnants)
    ;   memberchk(R, ['R', 'V', 'B', 'J'])
    ->  lettre_robot(Gagnant, R),
        Gagnants = [Gagnant]
    ;   erreur("cible invalide")
    ).

case_valide(X, Y, Case) :-
    (   integer(X), integer(Y), between(0, 15, X), between(0, 15, Y)
    ->  Case is Y*16 + X
    ;   format(string(M), "case hors du plateau : ~w,~w", [X, Y]),
        erreur(M)
    ).

poser_diagonale(Diagonales, Diag) :-
    (   is_dict(Diag),
        get_dict(x, Diag, X), get_dict(y, Diag, Y),
        get_dict(robot, Diag, Lettre), get_dict(sens, Diag, Sens),
        lettre_robot(Robot, Lettre), memberchk(Sens, ['/', '\\'])
    ->  case_valide(X, Y, Case),
        Index is Case + 1,
        nb_setarg(Index, Diagonales, diag(Robot, Sens))
    ;   erreur("diagonale invalide")
    ).

case_de_robot(Diagonales, Robot, Case) :-
    (   Robot = [X, Y] -> true ; erreur("robot mal écrit") ),
    case_valide(X, Y, Case),
    Index is Case + 1,
    arg(Index, Diagonales, SurDiagonale),
    (   ( SurDiagonale \== 0 ; ( memberchk(X, [7, 8]), memberchk(Y, [7, 8]) ) )
    ->  erreur("case interdite pour un robot")
    ;   true
    ).

/* ---------------------------------------------------------------------------
   Règles du jeu
   --------------------------------------------------------------------------- */

%!  glisser(+Position, +Positions, +Robot, +Dir, -Fin, -DirFin, -Axes)
%
%   Fait glisser un robot jusqu'au premier mur ou robot. Une diagonale d'une autre
%   couleur le dévie d'un quart de tour ; une diagonale de sa couleur, il la traverse.
%   Échoue si le coup est interdit : robot immobile, arrêt sur une diagonale, ou
%   trajet qui tourne en rond.
glisser(position(_, Murs, Diagonales, _, _, _), Positions, Robot, D0, Fin, DFin, Axes) :-
    nth0(Robot, Positions, Depart, Autres),
    avancer(Murs, Diagonales, Autres, Robot, Depart, D0, 0, 0, Fin, DFin, Axes),
    Fin =\= Depart,
    Index is Fin + 1,
    arg(Index, Diagonales, 0).

avancer(_, _, _, _, _, _, _, Pas, _, _, _) :-
    Pas > 1024, !, fail.                       % tourne en rond
avancer(Murs, Diagonales, Autres, Robot, Case, D, AxesAcc, Pas, Fin, DFin, Axes) :-
    Index is Case + 1,
    arg(Index, Murs, Bits),
    pas(D, DX, DY),
    Suivante is Case + DX + DY*16,
    (   ( Bits /\ (1 << D) =\= 0 ; memberchk(Suivante, Autres) )
    ->  Fin = Case, DFin = D, Axes = AxesAcc    % bloqué par un mur ou un robot
    ;   Axe is 1 + (D mod 2),                    % 1 = vertical (N, S), 2 = horizontal (E, O)
        AxesAcc1 is AxesAcc \/ Axe,
        Index1 is Suivante + 1,
        arg(Index1, Diagonales, Diag),
        (   Diag = diag(Couleur, Sens), Couleur =\= Robot
        ->  deviation(Sens, D, D1)
        ;   D1 = D
        ),
        Pas1 is Pas + 1,
        avancer(Murs, Diagonales, Autres, Robot, Suivante, D1, AxesAcc1, Pas1,
                Fin, DFin, Axes)
    ).

%!  successeur(+Position, +Etat, -Coup, -NouvelEtat)
%
%   Énumère par retour arrière les coups possibles, avec Coup = Robot-Direction.
%   L'ordre (robot puis direction) est le même qu'en Python.
successeur(Position, etat(Positions, Dernier, Axes), Robot-D, etat(Nouvelles, NDernier, NAxes)) :-
    Position = position(Edition, _, _, _, Gagnants, _),
    length(Positions, Nombre),
    Max is Nombre - 1,
    between(0, Max, Robot),
    between(0, 3, D),
    Oppose is (D + 2) mod 4,
    Dernier \== Robot-Oppose,                   % 1999 : pas de demi-tour immédiat
    glisser(Position, Positions, Robot, D, Case, Arrivee, AxesCoup),
    nth0(Robot, Positions, _, Reste),
    nth0(Robot, Nouvelles, Case, Reste),
    (   Edition =:= 1999 -> NDernier = Robot-Arrivee ; NDernier = aucun ),
    % Les axes ne comptent que pour les robots qui peuvent gagner : ne pas les noter
    % pour les autres évite de distinguer des états équivalents.
    (   memberchk(Robot, Gagnants)
    ->  NAxes is Axes \/ (AxesCoup << (2*Robot))
    ;   NAxes = Axes
    ).

%!  est_but(+Position, +Etat)
%
%   Un robot accepté est sur la cible et a roulé sur les deux axes (ricochet).
est_but(position(_, _, _, Cible, Gagnants, _), etat(Positions, _, Axes)) :-
    member(Robot, Gagnants),
    nth0(Robot, Positions, Cible),
    ( Axes >> (2*Robot) ) /\ 3 =:= 3,
    !.
