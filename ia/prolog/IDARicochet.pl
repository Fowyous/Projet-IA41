/*
% Example d'usage
%
% noeud_initial(N),
% ida_etoile(N, Chemin, Profondeur),
% chemin_vers_directions(Chemin, M).


noeud_initial(N) :-
    Murs = [wall(4,0,e),
    wall(10,0,e),
    wall(6,1,e),
    wall(6,1,n),
    wall(8,1,e)]

    Robots = [red-(10,13), blue-(12,9), green-(3,10), yellow-(4,10), silver-(1,4)],
    Cible = green,        % colour of the robot that must reach the goal
    Goal  = (13,14),     % goal cell (X,Y)
    N = noeud(Robots, Cible, Goal, Murs, 16).
*/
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

% bfs(+N, +Bloque, +Queue, +A0, -A)
% N c'est la taille de la grille
% Bloque c'est le les pairs de murs bloque
bfs(_, _, [], A, A).
bfs(N, Bloque, [P|Queue], A0, A) :-
	get_assoc(P, A0, DP),
	D1 is DP+1,
	findall(C,
		(directions(Dirs),
		get_dict(_,Dirs,[DX,DY]),
		glisserCells(N, Bloque,P,(DX,DY),Cs),
		member(C,Cs)),
		Cands),
	ajoutNouv(Cands,D1,A0,A1,Nouv),
	append(Queue,Nouv,Queue1),
	bfs(N,Bloque,Queue1,A1,A).

% calcHeuristicTotal(+Size, +Walls, +Goal, -Distances)
%Distance c'est une liste de (X,Y)-Moves pairs, où Moves c'est l'heuristique qui est le nombre de mouves necessaire pour aller d'une case vers le but si la robot peut s'arreter a n'importe quel case.
calcHeuristicTotal(N, Walls, (GX,GY), Distances) :-
	mettreCoinsBloquants(Walls, Bloque),
	empty_assoc(A0),
	put_assoc((GX,GY), A0, 0, A1),
	bfs(N, Bloque, [(GX, GY)], A1, A),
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
calcHeuristic(noeud(Robots, Target, _, _, _), Distances, H) :-
	memberchk(Target-Pos, Robots),
	(	memberchk(Pos-D, Distances),
		D \== none
	->	H = D
	;	H is inf
	).

% noeud(+Robots, +Target, +Goal, +Walls, +Size)
% Robot : list de Couleur-(X,Y)
% Walls : list de wall(X,Y,Cote)

% est_bloque(+Noeud, +X, +Y, +Direction)
% vrai si le robot dans la position X,Y est bloqué dans la direction Direction par un mur ou un pion
est_bloque(noeud(Robots, _, _, Walls, Size), X, Y, Dir) :-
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
	;  memberchk(_-(NX, NY), Robots)
	-> true %un robot occupe la case voisine
	; fail
		).
% glisser(+Noeud, +RobotKey, +Direction, -(XF,YF))
% Position où le robot s'arrête en glissant dans Direction (calcul seulement)
glisser(Noeud, RobotKey, Dir, (XF, YF)) :-
	Noeud = noeud(Robots, _, _, _, _),
	memberchk(RobotKey-(X0, Y0), Robots),
	glisser_(Noeud, X0, Y0, Dir, XF, YF).
% glisser_(+Noeud, +X, +Y, +Direction, -XF, -YF)
glisser_(Noeud, X, Y, Dir, XF, YF) :-
	(	est_bloque(Noeud, X, Y, Dir)
	->	XF = X, YF = Y
	;	directions(Dirs),
		get_dict(Dir, Dirs, [DX, DY]),
		X1 is X + DX,
		Y1 is Y + DY,
		glisser_(Noeud, X1, Y1, Dir, XF, YF)
	).

%prochainMouves(+Noeud, -Successeurs).
%Retourne la liste des nouveaux noeuds : chacun correspond à un mouvement ou un robot part dans une direction
prochainMouves(Noeud, Successeurs) :-
	Noeud = noeud(Robots, Target, Goal, Walls, Size),
	directions(Dirs),
	dict_pairs(Dirs, _, DirPairs),
	findall(noeud(NouveauxRobots, Target, Goal, Walls, Size),
	(	member(RobotKey-Position, Robots),
		member(Direction-_, DirPairs),
		glisser(Noeud, RobotKey, Direction, NouvellePosition),
		NouvellePosition \== Position,
		select(RobotKey-Position, Robots,RobotKey-NouvellePosition, NouveauxRobots)
	),
	Successeurs).

% ida_etoile(+Racine, -Chemin, -Profondeur)
% Retourne (Chemin, Profondeur) si trouvé, sinon ([], -1)
ida_etoile(Racine, Chemin, Profondeur) :-
	Racine = noeud(_, _, Goal, Walls, Size),
	calcHeuristicTotal(Size, Walls, Goal, Distances),
	calcHeuristic(Racine, Distances, Limite),
	ida_boucle(Distances, [Racine], Limite, Sortie),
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
	recherche(Distances, Chemin, 0, Limite, T, Chemin2),
	(	T == -1
	->	Sortie = trouve(Chemin2)
	;	T =:= inf
	->	Sortie = echec
	;	ida_boucle(Distances, Chemin, T, Sortie)
	).
% recherche(+Distances, +Chemin, +G, +Limite, -T, -CheminFinal)
% T = nouvelle limite, -1 si trouvé, inf si impossible
% G le cout du départ jusqu'au dernier noeud ajouté au chemin
recherche(Distances, Chemin, G, Limite, T, CheminFinal) :-
	Chemin = [Noeud | _],
	calcHeuristic(Noeud, Distances, H),
	F is G + H,
	(	F > Limite
	->	T = F, CheminFinal = Chemin
	;	H =:= 0
	->	T = -1, CheminFinal = Chemin
	;	G1 is G + 1,
		prochainMouves(Noeud, Successeurs),
		Min0 is inf,
		explorer(Successeurs, Distances, Chemin, G1, Limite, Min0, T, CheminFinal)
	).
% explorer(+Successeurs, +Distances, +Chemin, +G1, +Limite, +Min0, -T, -CheminFinal)
explorer([], _, Chemin, _, _, Min, Min, Chemin).
explorer([S | Ss], Distances, Chemin, G1, Limite, Min0, T, CheminFinal) :-
	(	memberchk(S, Chemin)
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
mouvement_entre(noeud(RA,_,_,_,_), noeud(RB,_,_,_,_), Mouvement) :-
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

