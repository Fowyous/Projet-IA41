:- encoding(utf8).
/*  Les quatre solveurs Prolog sur les mêmes positions, depuis ia/prolog :

        swipl -g run_tests -t halt test_solveurs.pl

    Chaque solution doit avoir la longueur attendue (la plus courte, trouvée par le BFS)
    et être rejouable avec les règles du plateau commun.
*/
:- use_module(library(plunit)).
:- use_module(library(lists)).
:- use_module(plateau).
:- use_module(bfs/bfs, [bfs/3]).
:- use_module(dfs/dfs, [dfs/3]).
:- use_module(astar/astar, [a_etoile/3]).
:- ensure_loaded(ida/'IDARicochet').      % l'IDA* n'est pas un module : resoudre/4

% position(Texte, Longueur de la solution la plus courte)
position("1999 | 1B 3A 2A 4A | R:6,3 V:4,2 B:3,9 J:12,14 | cible:J-hexagone", 6).
% Le rouge atteint la cible en 2 coups mais sans ricochet : il en faut 5.
position("1999 | 3B 1B 4B 2A | R:14,3 V:10,8 B:9,3 J:9,2 | cible:R-cercle", 5).
% Diagonales de 2013.
position("2013 | 1D 3D 2D 4D | R:4,8 V:8,3 B:7,2 J:0,9 N:5,11 | cible:V-carre", 5).
position("2013 | 1D 2C 3A 4C | R:8,2 V:7,9 B:13,6 J:5,4 N:9,9 | cible:V-triangle", 4).
% Vortex : n'importe quel robot.
position("1999 | 1A 2B 3A 4B | R:15,12 V:4,11 B:5,15 J:11,13 | cible:vortex", 4).
position("2013 | 1C 2D 3B 4A | R:3,12 V:12,10 B:2,15 J:13,8 N:7,0 | cible:vortex", 6).

solution(bfs, Texte, Coups) :-
    lire_position(Texte, P), bfs(P, [], resultat(solution, Coups, _, _, _)).
solution(dfs, Texte, Coups) :-
    lire_position(Texte, P), dfs(P, [], resultat(solution, Coups, _, _, _)).
solution(ida, Texte, Coups) :-                  % sans table des états vus : le plus lent des quatre
    resoudre(Texte, [limite_temps(600)], solution, Coups).
solution(astar, Texte, Coups) :-
    lire_position(Texte, P), a_etoile(P, [], resultat(solution, Coups, _, _, _)).

% Rejoue les coups avec les règles du plateau commun et vérifie le but.
rejouable(Texte, Coups) :-
    lire_position(Texte, P),
    P = position(_, _, _, _, _, Depart),
    foldl(jouer(P), Coups, Depart, Fin),
    est_but(P, Fin).

jouer(P, coup(LR, LD), Etat, Suivant) :-
    lettre_robot(R, LR), lettre_direction(D, LD),
    once(successeur(P, Etat, R-D, Suivant)).

verifier(Solveur) :-
    forall(position(Texte, Longueur),
           (   solution(Solveur, Texte, Coups),
               length(Coups, Longueur),
               rejouable(Texte, Coups)
           ->  true
           ;   format(user_error, "~w se trompe sur ~s~n", [Solveur, Texte]), fail
           )).

:- begin_tests(solveurs).
test(bfs)   :- verifier(bfs).
test(dfs)   :- verifier(dfs).
test(ida)   :- verifier(ida).
test(astar) :- verifier(astar).
:- end_tests(solveurs).
