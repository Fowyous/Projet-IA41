:- encoding(utf8).
/*  elagage.pl : coupes propres au DFS d'Elio (rayons, zones de la cible, coups filtrés).
    Le plateau et les règles viennent du module commun ia/prolog/plateau.pl.
*/
:- module(elagage, [preparer_plateau/2, cible_accessible/4, voisin_dfs/6]).
:- use_module(library(apply)).
:- use_module(library(lists)).
:- use_module('../plateau', [successeur/4]).


preparer_plateau(position(_,Murs,Diags,But,_,_),Cache) :-
    ( arg(_,Diags,D), D \== 0 -> Cache=diagonales
    ; findall(Dirs,(between(0,255,P),
         findall(D-Ray,(between(0,3,D),rayon(Murs,P,D,Ray)),Dirs)),Liste),
      Lignes =.. [table|Liste],
      zone([But],Lignes,A), zone(A,Lignes,B), zone(B,Lignes,C),
      maplist(masque,[[But],A,B,C],Bits), Zones =.. [zones|Bits],
      Cache=rapide(Lignes,Zones)
    ).

pas_dfs(0,-16). pas_dfs(1,1). pas_dfs(2,16). pas_dfs(3,-1).
rayon(Murs,P,D,Ray) :-
    I is P+1, arg(I,Murs,M),
    ( M /\ (1<<D) =\= 0 -> Ray=[]
    ; pas_dfs(D,Pas), Q is P+Pas, Ray=[Q|Suite], rayon(Murs,Q,D,Suite) ).

% Sur les trois derniers coups, exclure seulement les cases impossibles
% même si les robots pouvaient s'arrêter librement avant les murs.
zone(Avant,Lignes,Apres) :-
    findall(Q,(member(P,Avant), I is P+1, arg(I,Lignes,Dirs),
               member(_-Ray,Dirs), member(Q,Ray)), Cases),
    append(Avant,Cases,Toutes), sort(Toutes,Apres).
masque(Cases,Bits) :- foldl(ajouter_bit,Cases,0,Bits).
ajouter_bit(P,A,B) :- B is A \/ (1<<P).
dans_zone(Zones,I,P) :- arg(I,Zones,B), B /\ (1<<P) =\= 0.

cible_accessible(diagonales, _, _, _) :- !.
cible_accessible(_, _, _, Reste) :- Reste > 3, !.
cible_accessible(rapide(_,Zones), position(_,_,_,_,Gagnants,_),
                 etat(Positions,_,_), Reste) :-
    Indice is Reste+1,
    once((member(Robot,Gagnants), nth0(Robot,Positions,Case),
          dans_zone(Zones,Indice,Case))).

% Avec des diagonales, un seul coup peut emprunter les deux axes.
voisin_dfs(diagonales, Position, Etat, _, Coup, Suivant) :-
    successeur(Position, Etat, Coup, Suivant).

voisin_dfs(rapide(Lignes, Zones), Position, Etat, Reste, Robot-Direction, Suivant) :-
    Position = position(Edition, _, _, _, Gagnants, _),
    Etat = etat(Cases, Dernier, Axes),
    choisir_robot(Reste, Gagnants, Cases, Zones, Robot),
    nth0(Robot, Cases, Depart, Autres),
    Index is Depart + 1,
    arg(Index, Lignes, Directions),
    member(Direction-Rayons, Directions),
    Opposee is (Direction + 2) mod 4,
    Dernier \== Robot-Opposee,
    arret_rayon(Rayons, Autres, Depart, Arrivee),
    Arrivee =\= Depart,
    ( Reste =< 4, Gagnants == [Robot] -> dans_zone(Zones, Reste, Arrivee) ; true ),

    nth0(Robot, NouvellesCases, Arrivee, Autres),
    ( Edition =:= 1999 -> DernierCoup = Robot-Direction ; DernierCoup = aucun ),
    ( memberchk(Robot, Gagnants) ->
        Axe is 1 + Direction mod 2,
        NouveauxAxes is Axes \/ (Axe << (2 * Robot))
    ; NouveauxAxes = Axes ),
    Suivant = etat(NouvellesCases, DernierCoup, NouveauxAxes).

% Si le robot cible a besoin de tous les coups restants, il doit jouer maintenant.
% Sinon nth0 énumère tous les robots en laissant Robot libre.
choisir_robot(1, Gagnants, _, _, Robot) :- !, member(Robot, Gagnants).
choisir_robot(Reste, [Cible], Cases, Zones, Cible) :-
    Reste =< 4,
    nth0(Cible, Cases, Case),
    \+ dans_zone(Zones, Reste, Case), !.
choisir_robot(_, _, _, _, _).

arret_rayon([], _, Case, Case).
arret_rayon([Prochaine|Suite], Autres, Case, Fin) :-
    ( memberchk(Prochaine, Autres) -> Fin = Case
    ; arret_rayon(Suite, Autres, Prochaine, Fin) ).
