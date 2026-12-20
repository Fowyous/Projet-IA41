:- encoding(utf8).
/*  IDA* de Fowyous, complété pour suivre toutes les règles du jeu
    (ricochet, diagonales, pas de retour immédiat en 1999, vortex).

    Dans un terminal :
        swipl -q -g main -t halt ida/IDARicochet.pl -- "1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:R-hexagone"
    Lancé par le jeu (messages JSON, une ligne par message, comme bfs.pl) :
        swipl -q -g main -t halt ida/IDARicochet.pl
*/
:- use_module(library(lists)).
:- use_module(library(apply)).
:- use_module(library(assoc)).
:- use_module(library(http/json)).
:- use_module(library(readutil)).
:- use_module('../plateau', [lire_position/2, lire_demande/2, lettre_robot/2]).   % plateau commun

/*
% Example d'usage
%
% lire_position("1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:R-hexagone", P),
% noeud_depuis_position(P, N),
% ida_etoile(N, Chemin, Profondeur),
% chemin_vers_directions(Chemin, M).
%
% Exemple d'origine, écrit à la main (sans diagonales, édition 2013) :



noeud_initial(N) :-
    Murs = [wall(4,0,e),
    wall(10,0,e),
    wall(6,1,e),
    wall(6,1,n),
    wall(8,1,e)]

    Robots = [red-(10,13), blue-(12,9), green-(3,10), yellow-(4,10), silver-(1,4)],
    Cible = green,        % colour of the robot that must reach the goal
    Goal  = (13,14),     % goal cell (X,Y)
    N = noeud(Robots, Cible, Goal, Murs, 16, info(2013, [], [Cible], aucun, [], aucun)).
*/

% noeud(+Robots, +Target, +Goal, +Walls, +Size, +Info)
% Info = info(Edition, Diagonales, Gagnants, Dernier, Axes, Coup), ajouté pour suivre toutes les règles :
%   Diagonales : liste de (X,Y)-diag(Couleur, Sens), Sens = '/' ou '\\' ; un robot de cette couleur la traverse
%   Gagnants   : robots acceptés par le goal (tous pour le vortex)
%   Dernier    : Robot-DirectionArrivée du dernier coup en 1999, sinon aucun
%   Axes       : liste Robot-Bits (1 a roulé à la verticale, 2 à l'horizontale, 3 les deux)
%   Coup       : Robot-Direction qui a mené à ce noeud, ou aucun pour la racine
%   Le Coup ne fait pas partie de l'état : deux noeuds aux mêmes Robots, Dernier et Axes sont égaux.
%   Une ancienne noeud/5 vaut une noeud/6 en 2013 sans diagonales : voir noeud_complet/2.
noeud_complet(noeud(R, T, G, W, S), noeud(R, T, G, W, S, info(2013, [], [T], aucun, [], aucun))) :- !.
noeud_complet(Noeud, Noeud).

% deviation(+Sens, +(DX,DY), -(DX1,DY1)) : une diagonale d'une autre couleur dévie d'un quart de tour.
deviation('/', (DX, DY), (DX1, DY1)) :- DX1 is -DY, DY1 is -DX.
deviation('\\', (DX, DY), (DY, DX)).
vecteur_direction(D, (DX, DY)) :- dir(D, DX, DY).

directions(dirs{
    e: [1, 0],
    w: [-1, 0],
    n: [0, -1],
    s: [0, 1]
}).
dir(e,  1,  0).
dir(w, -1,  0).
dir(n,  0, -1).
dir(s,  0,  1).

% signe(A, B, S) : S = signe de A - B
signe(A, B, -1) :- A < B, !.
signe(A, B,  1) :- A > B, !.
signe(_, _,  0).

oppose(opp{
    e: w,
    w: e,
    n: s,
    s: n
}).

% le pair de cases qu'on peut pas passer de l'un vers l'autre quand il y aun mur (X,Y,Cote)
wallPair(X, Y, Cote, Pair) :-
    directions(Dirs),
    get_dict(Cote, Dirs, [DX, DY]),
    X2 is X + DX,
    Y2 is Y + DY,
    sort([(X, Y), (X2, Y2)], Pair).

%mettre_coins_bloquants(+Walls, -Bloque).
%Convertir un mur(X,Y,Cote). vers un set de deux murs adjascents bloqué
% un mur sur le cote N de (x,y) dloque le mouvement entre (x,y) et (x,y-1)
%Walls est sous la forme ex: [wall(2,3,n), wall(4,5,e)]
mettreCoinsBloquants(Walls, Bloque):-
	findall(Pair,
		(member(wall(X,Y,Cote),Walls),
		wallPair(X,Y, Cote, Pair)),
		Pairs),
	sort(Pairs, Bloque).

%cellAdjascente(+N, +Bloque, +Pos, +Dir, -Next).
%un pas vers la direction Dir. Fail si en dehors de la grille ou bloque par mur. Ce predicat est utilisé pour calculer l'heuristique. Du coup pas de robot pris en compte.
%N est la taille de la grille
cellAdjascente(N, Bloque, (X,Y), (DX,DY), (NX,NY)):-
	NX is X + DX,
	NY is Y + DY,
	NX >= 0, NX < N,
	NY >= 0, NY < N,
	sort([(X,Y),(NX,NY)],Edge),
	\+ memberchk(Edge, Bloque).

%glisserCase(+N, +Bloque, +Pos, +Dir, -Cells)
%Utilisé pour le calcul de l'heuristique
%Tout les cells passent en glissant de Pos vers la direction Dir
glisserCells(N, Bloque, P, Dir, [Q|Rest]):-
	cellAdjascente(N,Bloque,P,Dir,Q),
	glisserCells(N,Bloque, Q,Dir,Rest).
glisserCells(_,_,_,_,[]).

%glisserCells(+N, +Bloque, +Diags, +Couleur, +Pos, +Dir, +Pas, -Cells)
%Même chose avec les diagonales : celles d'une autre couleur que Couleur dévient la glissade,
%et on ne s'arrête jamais sur une diagonale. Pas limite une glissade qui tournerait en rond.
glisserCells(N, Bloque, Diags, Couleur, P, Dir, Pas, Cells):-
	Pas < 1024,
	cellAdjascente(N,Bloque,P,Dir,Q), !,
	Pas1 is Pas + 1,
	(	memberchk(Q-diag(C, Sens), Diags)
	->	( C == Couleur -> Dir1 = Dir ; deviation(Sens, Dir, Dir1) ),
		glisserCells(N,Bloque,Diags,Couleur,Q,Dir1,Pas1,Cells)
	;	Cells = [Q|Rest],
		glisserCells(N,Bloque,Diags,Couleur,Q,Dir,Pas1,Rest)
	).
glisserCells(_,_,_,_,_,_,_,[]).

%ajouNouv(+Cands, +D, +A0, -A, -Nouv)
%Pour chaque candidat de Cands, verifie si c'est déja une clé de A0
%Si c'est pas dans A0 ajoute la dans A avec la valeur D et l'inclut dans Nouv.
%Si c'est dans A0 ne change pas  A et ne l'ajoute pas a Nouv
% A c'est la resultat et Nouv contient les nouveau candidats.
% Sans changer d'ordre. Les candidats qui se repetent ne s'ajoutent qu'une seule fois.
ajoutNouv([], _, A, A, []).
ajoutNouv([C|Cs], D, A0, A, Nouv) :-
    (   get_assoc(C, A0, _)
    ->  A1 = A0, Nouv = Nouv1
    ;   put_assoc(C, A0, D, A1), Nouv = [C|Nouv1]
    ),
    ajoutNouv(Cs, D, A1, A, Nouv1).

% bfs(+N, +Bloque, +Diags, +Couleur, +Queue, +A0, -A)
% N c'est la taille de la grille
% Bloque c'est le les pairs de murs bloque
% Diags et Couleur : les diagonales et la couleur du robot (une glissade se parcourt dans les deux sens)
bfs(_, _, _, _, [], A, A).
bfs(N, Bloque, Diags, Couleur, [P|Queue], A0, A) :-
	get_assoc(P, A0, DP),
	D1 is DP+1,
	findall(C,
		(directions(Dirs),
		get_dict(_,Dirs,[DX,DY]),
		glisserCells(N, Bloque, Diags, Couleur, P,(DX,DY), 0, Cs),
		member(C,Cs)),
		Cands),
	ajoutNouv(Cands,D1,A0,A1,Nouv),
	append(Queue,Nouv,Queue1),
	bfs(N,Bloque,Diags,Couleur,Queue1,A1,A).

% calcHeuristicTotal(+Size, +Walls, +Goal, +Diags, +Couleur, -Distances)
%Distance c'est une liste de (X,Y)-Moves pairs, où Moves c'est l'heuristique qui est le nombre de mouves necessaire pour aller d'une case vers le but si la robot peut s'arreter a n'importe quel case.
%Avec des diagonales, la carte dépend de la couleur du robot.
calcHeuristicTotal(N, Walls, (GX,GY), Diags, Couleur, Distances) :-
	mettreCoinsBloquants(Walls, Bloque),
	empty_assoc(A0),
	put_assoc((GX,GY), A0, 0, A1),
	bfs(N, Bloque, Diags, Couleur, [(GX, GY)], A1, A),
	N1 is N - 1,
	findall((X,Y)-D,
	( between(0, N1, X),
	  between(0, N1, Y),
	  ( get_assoc((X,Y),A,D0)
	  ->D = D0
	  ; D = none
	  )
	),
	Distances).

% calcHeuristic(+Noeud, +Distances, -H)
% calcule l'heuristique d'un noeud et renvoi la valeure dans H
% Distances : liste Robot-Carte, une carte par robot accepté par le goal ; on garde la plus petite valeur.
calcHeuristic(Noeud, _, 0) :-
	estBut(Noeud), !.
calcHeuristic(noeud(Robots, _, _, _, _, info(_, _, Gagnants, _, _, _)), Distances, H) :-
	findall(HR,
		(	member(Target, Gagnants),
			memberchk(Target-Carte, Distances),
			calcHeuristicRobot(Robots, Target, Carte, HR)
		),
		Valeurs),
	min_list(Valeurs, H).

calcHeuristicRobot(Robots, Target, Distances, H) :-
	memberchk(Target-Pos, Robots),
	(	memberchk(Pos-D, Distances),
		D \== none
	->	( D =:= 0 -> H = 2 ; H = D )   % sur le goal sans ricochet : il doit repartir puis revenir
	;	H is inf
	).

% estBut(+Noeud) : un robot accepté est sur le goal et a roulé sur les deux axes (ricochet).
estBut(noeud(Robots, _, Goal, _, _, info(_, _, Gagnants, _, Axes, _))) :-
	member(Robot, Gagnants),
	memberchk(Robot-Goal, Robots),
	memberchk(Robot-3, Axes), !.

% noeud(+Robots, +Target, +Goal, +Walls, +Size)
% Robot : list de Couleur-(X,Y)
% Walls : list de wall(X,Y,Cote)

% est_bloque(+Noeud, +RobotKey, +X, +Y, +Direction)
% vrai si le robot dans la position X,Y est bloqué dans la direction Direction par un mur ou un pion
% RobotKey : le robot qui glisse ; il a quitté sa case de départ et ne se bloque pas lui-même.
est_bloque(noeud(Robots, _, _, Walls, Size, _), RobotKey, X, Y, Dir) :-
	directions(Dirs),
	get_dict(Dir, Dirs, [DX, DY]),
	NX is X + DX,
	NY is Y + DY,
	(   \+ (0 =< NX, NX < Size, 0 =< NY, NY < Size)
	-> true %Bord du plateau
	;  memberchk(wall(X,Y,Dir),Walls)
	-> true %Mur sur la case courante
	;  oppose(Opp),
	   get_dict(Dir,Opp, ODir),
	   memberchk(wall(NX, NY, ODir), Walls)
   	->true %Mur sur la case voisine
	;  member(Autre-(NX, NY), Robots), Autre \== RobotKey
	-> true %un robot occupe la case voisine
	; fail
		).
% glisser(+Noeud, +RobotKey, +Direction, -(XF,YF))
% Position où le robot s'arrête en glissant dans Direction (calcul seulement)
glisser(Noeud, RobotKey, Dir, (XF, YF)) :-
	glisser(Noeud, RobotKey, Dir, (XF, YF), _, _).
% glisser(+Noeud, +RobotKey, +Direction, -(XF,YF), -DirFin, -Axes)
% Une diagonale d'une autre couleur dévie le robot. Échoue si la glissade tourne en rond.
% DirFin : direction d'arrivée ; Axes : 1 vertical, 2 horizontal, 3 les deux.
glisser(Noeud, RobotKey, Dir, (XF, YF), DirFin, Axes) :-
	Noeud = noeud(Robots, _, _, _, _, _),
	memberchk(RobotKey-(X0, Y0), Robots),
	glisser_(Noeud, RobotKey, X0, Y0, Dir, 0, 0, XF, YF, DirFin, Axes).
% glisser_(+Noeud, +RobotKey, +X, +Y, +Direction, +Pas, +Axes0, -XF, -YF, -DirFin, -Axes)
glisser_(Noeud, RobotKey, X, Y, Dir, Pas, Axes0, XF, YF, DirFin, Axes) :-
	(	est_bloque(Noeud, RobotKey, X, Y, Dir)
	->	XF = X, YF = Y, DirFin = Dir, Axes = Axes0
	;	Pas < 1024,                 % au-delà, la glissade tourne en rond : coup impossible
		directions(Dirs),
		get_dict(Dir, Dirs, [DX, DY]),
		X1 is X + DX,
		Y1 is Y + DY,
		( memberchk(Dir, [n, s]) -> Axe = 1 ; Axe = 2 ),
		Axes1 is Axes0 \/ Axe,
		Noeud = noeud(_, _, _, _, _, info(_, Diags, _, _, _, _)),
		(	memberchk((X1, Y1)-diag(Couleur, Sens), Diags), Couleur \== RobotKey
		->	deviation(Sens, (DX, DY), Vecteur), vecteur_direction(Dir1, Vecteur)
		;	Dir1 = Dir
		),
		Pas1 is Pas + 1,
		glisser_(Noeud, RobotKey, X1, Y1, Dir1, Pas1, Axes1, XF, YF, DirFin, Axes)
	).

%prochainMouves(+Noeud, -Successeurs).
%Retourne la liste des nouveaux noeuds : chacun correspond à un mouvement ou un robot part dans une direction
prochainMouves(Noeud, Successeurs) :-
	Noeud = noeud(Robots, Target, Goal, Walls, Size, Info),
	Info = info(Edition, Diags, Gagnants, Dernier, Axes, _),
	directions(Dirs),
	dict_pairs(Dirs, _, DirPairs),
	oppose(Opp),
	findall(noeud(NouveauxRobots, Target, Goal, Walls, Size,
	              info(Edition, Diags, Gagnants, NouveauDernier, NouveauxAxes, RobotKey-Direction)),
	(	member(RobotKey-Position, Robots),
		member(Direction-_, DirPairs),
		get_dict(Direction, Opp, Oppose),
		Dernier \== RobotKey-Oppose,            % 1999 : pas de retour immédiat du même robot
		glisser(Noeud, RobotKey, Direction, NouvellePosition, Arrivee, AxesCoup),
		NouvellePosition \== Position,
		\+ memberchk(NouvellePosition-_, Diags),   % un robot ne s'arrête jamais sur une diagonale
		select(RobotKey-Position, Robots,RobotKey-NouvellePosition, NouveauxRobots),
		( Edition =:= 1999 -> NouveauDernier = RobotKey-Arrivee ; NouveauDernier = aucun ),
		ajouterAxes(Gagnants, RobotKey, AxesCoup, Axes, NouveauxAxes)
	),
	Successeurs).

% ajouterAxes(+Gagnants, +Robot, +AxesCoup, +Axes0, -Axes) : seuls les robots gagnants sont suivis.
ajouterAxes(Gagnants, Robot, AxesCoup, Axes0, Axes) :-
	(	memberchk(Robot, Gagnants)
	->	( selectchk(Robot-A0, Axes0, Reste) -> true ; A0 = 0, Reste = Axes0 ),
		A is A0 \/ AxesCoup,
		msort([Robot-A|Reste], Axes)
	;	Axes = Axes0
	).

% memeEtat(+Noeud, +Chemin) : le chemin passe déjà par le même état (le coup qui y mène ne compte pas).
memeEtat(noeud(R, _, _, _, _, info(_, _, _, D, A, _)), Chemin) :-
	member(noeud(R, _, _, _, _, info(_, _, _, D, A, _)), Chemin), !.

% ida_etoile(+Racine, -Chemin, -Profondeur)
% Retourne (Chemin, Profondeur) si trouvé, sinon ([], -1)
ida_etoile(Racine0, Chemin, Profondeur) :-
	noeud_complet(Racine0, Racine),
	Racine = noeud(_, _, Goal, Walls, Size, info(_, Diags, Gagnants, _, _, _)),
	findall(Robot-Carte,
		( member(Robot, Gagnants), calcHeuristicTotal(Size, Walls, Goal, Diags, Robot, Carte) ),
		Distances),
	calcHeuristic(Racine, Distances, Limite),
	(	Limite =:= inf
	->	Sortie = echec                      % goal hors de portée, même en s'arrêtant n'importe où
	;	catch(ida_boucle(Distances, [Racine], Limite, Sortie), interruption(Raison), Sortie = Raison)
	),
	nb_setval(ida_statut, Sortie),
	(	Sortie = trouve(Inverse)
	->	reverse(Inverse, Chemin),
		length(Chemin, N),
		Profondeur is N - 1
	;	Chemin = [],
		Profondeur = -1
	).
% ida_boucle(+Distances, +Chemin, +Limite, -Sortie)
% Chemin est une pile : le noeud courant est en tête
ida_boucle(Distances, Chemin, Limite, Sortie) :-
	ida_option(profondeur_max, Max),
	(	Limite > Max
	->	Sortie = profondeur
	;	recherche(Distances, Chemin, 0, Limite, T, Chemin2),
		(	T == -1
		->	Sortie = trouve(Chemin2)
		;	T =:= inf
		->	Sortie = echec
		;	ida_option(progres, Progres),
			flag(ida_noeuds, Noeuds, Noeuds),
			call(Progres, Limite, Noeuds),
			ida_boucle(Distances, Chemin, T, Sortie)
		)
	).

% Options de la recherche, fixées par resoudre/4 : profondeur maximale, heure limite,
% but d'arrêt et but de progression. Valeurs par défaut si ida_etoile est appelé seul.
ida_option(Nom, Valeur) :-
	(	nb_current(ida_options, Options), memberchk(Nom-V, Options)
	->	Valeur = V
	;	ida_defaut(Nom, Valeur)
	).
ida_defaut(profondeur_max, 30).
ida_defaut(fin, inf).
ida_defaut(arret, fail).
ida_defaut(progres, ignorer_progres).
ignorer_progres(_, _).

% Compte les noeuds et regarde, tous les 256, si le jeu demande l'arrêt ou si le temps est écoulé.
controle_ida :-
	flag(ida_noeuds, N, N + 1),
	(	N mod 256 =:= 0
	->	ida_option(arret, Arret), ida_option(fin, Fin),
		(	call(Arret) -> throw(interruption(arret))
		;	get_time(T), T > Fin -> throw(interruption(temps))
		;	true
		)
	;	true
	).
% recherche(+Distances, +Chemin, +G, +Limite, -T, -CheminFinal)
% T = nouvelle limite, -1 si trouvé, inf si impossible
% G le cout du départ jusqu'au dernier noeud ajouté au chemin
recherche(Distances, Chemin, G, Limite, T, CheminFinal) :-
	controle_ida,
	Chemin = [Noeud | _],
	calcHeuristic(Noeud, Distances, H),
	F is G + H,
	(	F > Limite
	->	T = F, CheminFinal = Chemin
	;	estBut(Noeud)
	->	T = -1, CheminFinal = Chemin
	;	G1 is G + 1,
		prochainMouves(Noeud, Successeurs),
		Min0 is inf,
		explorer(Successeurs, Distances, Chemin, G1, Limite, Min0, T, CheminFinal)
	).
% explorer(+Successeurs, +Distances, +Chemin, +G1, +Limite, +Min0, -T, -CheminFinal)
explorer([], _, Chemin, _, _, Min, Min, Chemin).
explorer([S | Ss], Distances, Chemin, G1, Limite, Min0, T, CheminFinal) :-
	(	memeEtat(S, Chemin)
	->	explorer(Ss, Distances, Chemin, G1, Limite, Min0, T, CheminFinal)
	;	recherche(Distances, [S | Chemin], G1, Limite, T1, C1),
		(	T1 == -1
		->	T = -1, CheminFinal = C1
		;	(	T1 < Min0
			->	Min1 = T1
			;	Min1 = Min0
			),
			explorer(Ss, Distances, Chemin, G1, Limite, Min1, T, CheminFinal)
		)
	).


% premier_mouvement(RobotsAvant, RobotsApres, Mouvement)
premier_mouvement([C-(X,Y)|Rs], Suivants, Mouvement) :-
	member(C-(X2,Y2), Suivants),
	(	X2 =:= X, Y2 =:= Y
	->	premier_mouvement(Rs, Suivants, Mouvement)
	;	signe(X2, X, DX),
		signe(Y2, Y, DY),
		dir(Direction, DX, DY),
		Mouvement = (C, Direction)
	).

% mouvement_entre(NoeudAvant, NoeudApres, Mouvement)
% Le coup noté dans le noeud donne la direction de départ, même si une diagonale a dévié le robot.
mouvement_entre(_, noeud(_,_,_,_,_,info(_,_,_,_,_,C-D)), (C, D)) :- !.
mouvement_entre(noeud(RA,_,_,_,_,_), noeud(RB,_,_,_,_,_), Mouvement) :-
	premier_mouvement(RA, RB, Mouvement).


% chemin_vers_directions(Chemin, Mouvements)
chemin_vers_directions([], []).
chemin_vers_directions([_], []).
chemin_vers_directions([P,S|Reste], Mouvements) :-
	(	mouvement_entre(P, S, M)
	->	Mouvements = [M|Autres]
	;	Mouvements = Autres
	),
	chemin_vers_directions([S|Reste], Autres).



/* ---------------------------------------------------------------------------
   Entrée depuis la notation du jeu, et dialogue JSON (même protocole que bfs.pl)
   --------------------------------------------------------------------------- */

% noeud_depuis_position(+Position, -Noeud) : Position lue par lire_position/2 du plateau commun.
% Les robots sont nommés par leur lettre ('R', 'V', 'B', 'J', 'N').
noeud_depuis_position(position(Edition, Murs, Diagonales, Cible, Indices, etat(Cases, _, _)), Noeud) :-
	findall(Lettre-XY, ( nth0(I, Cases, Case), lettre_robot(I, Lettre), case_xy(Case, XY) ), Robots),
	% Chaque mur une seule fois (côtés e et s ; le côté n ou w est celui de la case voisine),
	% sans les bords du plateau, déjà vus par est_bloque : la liste reste courte.
	findall(wall(X, Y, Cote),
		( between(0, 255, Case), I is Case + 1, arg(I, Murs, Bits),
		  nth0(D, [n, e, s, w], Cote), memberchk(Cote, [e, s]), Bits /\ (1 << D) =\= 0,
		  case_xy(Case, (X, Y)),
		  \+ (Cote == e, X =:= 15), \+ (Cote == s, Y =:= 15) ),
		Walls),

	findall(XY-diag(Lettre, Sens),
		( between(0, 255, Case), I is Case + 1, arg(I, Diagonales, diag(R, Sens)),
		  lettre_robot(R, Lettre), case_xy(Case, XY) ),
		Diags),
	maplist(lettre_robot, Indices, Gagnants),
	Gagnants = [Target|_],
	case_xy(Cible, Goal),
	Noeud = noeud(Robots, Target, Goal, Walls, 16, info(Edition, Diags, Gagnants, aucun, [], aucun)).

case_xy(Case, (X, Y)) :- X is Case mod 16, Y is Case // 16.

lettre_jeu(n, 'N').  lettre_jeu(e, 'E').  lettre_jeu(s, 'S').  lettre_jeu(w, 'O').

% resoudre(+Texte, +Options, -Statut, -Coups) : Coups = [coup(Robot, Direction)] en lettres du jeu.
% Texte : la notation, ou une position déjà lue (plateau envoyé en entier par le jeu).
% Options : profondeur_max(N), limite_temps(Secondes), arret(But), progres(But).
resoudre(Texte, Options, Statut, Coups) :-
	(	Texte = position(_, _, _, _, _, _)
	->	Position = Texte
	;	lire_position(Texte, Position)
	),
	noeud_depuis_position(Position, Racine),
	get_time(Debut),
	option_ou(limite_temps(Secondes), Options, 60.0),
	Fin is Debut + Secondes,
	option_ou(profondeur_max(Max), Options, 30),
	option_ou(arret(Arret), Options, fail),
	option_ou(progres(Progres), Options, ignorer_progres),
	nb_setval(ida_options, [profondeur_max-Max, fin-Fin, arret-Arret, progres-Progres]),
	flag(ida_noeuds, _, 0),
	ida_etoile(Racine, Chemin, _),
	nb_getval(ida_statut, Sortie),
	(	Sortie = trouve(_) -> Statut = solution
	;	Sortie = echec -> Statut = aucune
	;	Statut = Sortie
	),
	chemin_vers_directions(Chemin, Mouvements),
	findall(coup(R, L), ( member((R, D), Mouvements), lettre_jeu(D, L) ), Coups).

option_ou(Option, Options, Defaut) :-
	(	memberchk(Option, Options) -> true ; arg(1, Option, Defaut) ).

:- dynamic stop_pour/1.        % numéro de la recherche à interrompre

envoyer(Dict) :-
	with_mutex(sortie_json,
	           ( json_write_dict(current_output, Dict, [width(0)]),
	             nl,
	             flush_output )).

% Fil de lecture : permet de recevoir « stop » pendant une recherche.
lire_entree(File) :-
	read_line_to_string(user_input, Ligne),
	(	Ligne == end_of_file
	->	thread_send_message(File, fin)
	;	Ligne == ""
	->	lire_entree(File)
	;	traiter_ligne(Ligne, File),
		lire_entree(File)
	).

traiter_ligne(Ligne, File) :-
	catch(atom_json_dict(Ligne, Message, [value_string_as(atom)]), _, fail),
	is_dict(Message),
	!,
	(	get_dict(type, Message, Type) -> true ; Type = inconnu ),
	traiter_message(Type, Message, File).
traiter_ligne(_, _) :-
	envoyer(_{type: error, message: "message JSON illisible"}).

traiter_message(stop, _, _) :- !,
	flag(ida_numero, Prochain, Prochain),
	Courant is Prochain - 1,
	assertz(stop_pour(Courant)).
traiter_message(solve, Message, File) :- !,
	flag(ida_numero, Numero, Numero + 1),
	thread_send_message(File, solve(Numero, Message)).
traiter_message(version, _, _) :- !,
	envoyer(_{type: version, name: "IDA*", language: "Prolog", protocol: 1}).
traiter_message(Type, _, _) :-
	format(string(M), "type inconnu : ~w", [Type]),
	envoyer(_{type: error, message: M}).

servir :-
	message_queue_create(File),
	thread_create(lire_entree(File), _, [detached(true)]),
	boucle(File).

boucle(File) :-
	thread_get_message(File, Demande),
	(	Demande == fin
	->	true
	;	Demande = solve(Numero, Message),
		call_cleanup(repondre(Numero, Message), retractall(stop_pour(Numero))),
		boucle(File)
	).

repondre(Numero, Message) :-
	catch(( lire_demande(Message, Position),
	        ( get_dict(maxDepth, Message, Max) -> true ; Max = 30 ),
	        ( get_dict(timeLimit, Message, Limite) -> true ; Limite = 60.0 ),
	        ( integer(Max), number(Limite) -> true ; throw(erreur_position("limites invalides")) ),
	        get_time(Debut),
	        resoudre(Position, [ profondeur_max(Max), limite_temps(Limite),
	                          arret(stop_pour(Numero)), progres(envoyer_progres) ],
	                 Statut, Coups),
	        get_time(Fin),
	        Ms is round((Fin - Debut) * 1000),
	        flag(ida_noeuds, Noeuds, Noeuds),
	        length(Coups, Longueur),
	        Commun = _{explored: Noeuds, depth: Longueur, timeMs: Ms},
	        (	Statut == solution
	        ->	findall([R, D], member(coup(R, D), Coups), Json),
	            envoyer(Commun.put(_{type: solution, moves: Json, optimal: true}))
	        ;	envoyer(Commun.put(_{type: no_solution, reason: Statut}))
	        ) ),
	      Erreur,
	      ( message_erreur(Erreur, Texte2),
	        envoyer(_{type: error, message: Texte2}) )).

envoyer_progres(Limite, Noeuds) :-
	envoyer(_{type: progress, depth: Limite, explored: Noeuds}).

message_erreur(erreur_position(M), M) :- !.
message_erreur(Erreur, M) :- format(string(M), "~q", [Erreur]).

main :-
	set_stream(user_input, encoding(utf8)),
	set_stream(user_output, encoding(utf8)),
	arguments(Args),
	(	Args = [Notation|_]
	->	en_terminal(Notation)
	;	servir
	).

% Arguments de l'utilisateur, sans le nom du programme ni le séparateur `--`.
arguments(Args) :-
	current_prolog_flag(argv, Argv),
	(	append(_, ['--'|Apres], Argv) -> Args0 = Apres ; Args0 = Argv ),
	(	Args0 = [Premier|Reste],
		current_prolog_flag(executable, Exe),
		file_base_name(Premier, Base), file_base_name(Exe, Base)
	->	Args = Reste
	;	Args = Args0
	).

en_terminal(Notation) :-
	get_time(Debut),
	catch(resoudre(Notation, [], Statut, Coups), erreur_position(M),
	      ( format(user_error, "Erreur : ~w~n", [M]), halt(1) )),
	get_time(Fin),
	Duree is Fin - Debut,
	flag(ida_noeuds, Noeuds, Noeuds),
	(	Statut == solution
	->	length(Coups, Nombre),
		findall(Mot, ( member(coup(R, D), Coups), atom_concat(R, D, Mot) ), Mots),
		atomic_list_concat(Mots, ' ', Texte),
		format("Solution en ~d coups : ~w~n", [Nombre, Texte])
	;	format("Pas de solution (~w)~n", [Statut])
	),
	format("~d noeuds explores, ~2f s~n", [Noeuds, Duree]).
