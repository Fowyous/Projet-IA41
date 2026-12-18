:- encoding(utf8).
:- module(plateau_dfs,
          [lire_position/2, est_but/2, lettre_robot/2, lettre_direction/2,
           preparer_plateau/2, cible_accessible/4, voisin_dfs/6]).
:- use_module(library(apply)).
:- use_module(library(lists)).
:- use_module(library(http/json)).

:- dynamic dossier_module/1.
:- prolog_load_context(directory, D), assertz(dossier_module(D)).

lettre_robot(I, L) :- nth0(I, ['R','V','B','J','N'], L).
lettre_direction(I, L) :- nth0(I, ['N','E','S','O'], L).
couleur(I, C) :- nth0(I, [rouge,vert,bleu,jaune,noir], C).
centre(Case) :- memberchk(Case, [119,120,135,136]).
exiger(But, Message) :-
    ( call(But) -> true ; throw(erreur_position(Message)) ).

lire_position(Texte, position(Edition,Murs,Diags,Cible,Gagnants,etat(Robots,aucun,0))) :-
    exiger(split_string(Texte,"|"," \t",[E,F,R,C]), "position attendue en quatre parties"),
    exiger(memberchk(E,["1999","2013"]), "édition attendue : 1999 ou 2013"),
    number_string(Edition,E),
    split_string(F," \t"," \t",Noms),
    exiger((length(Noms,4),maplist(nom_face(Edition),Noms)), "quatre faces valides sont attendues"),
    maplist(lire_face,Noms,Faces),
    maplist(marque,Faces,Marques), sort(Marques,Distinctes),
    exiger(length(Distinctes,4), "quatre marques distinctes sont nécessaires"),
    assembler(Faces,Murs,Diags,Cibles),
    ( Edition =:= 1999 -> Dernier=3 ; Dernier=4 ),
    numlist(0,Dernier,Indices),
    split_string(R," \t"," \t",Jetons),
    exiger(maplist(position_robot(Diags),Indices,Jetons,Robots), "robots mal placés ou incomplets"),
    exiger(is_set(Robots), "deux robots sur la même case"),
    exiger(cible_choisie(C,Indices,Couleur,Forme,Gagnants), "cible mal écrite"),
    exiger(memberchk(cible(Couleur,Forme,Cible),Cibles), "cible absente du plateau").

nom_face(Edition, Nom) :-
    string_chars(Nom,[Quart,Cote]),
    memberchk(Quart,['1','2','3','4']),
    ( Edition =:= 1999 -> memberchk(Cote,['A','B']) ; memberchk(Cote,['A','B','C','D']) ).
lire_face(Nom, Face) :-
    dossier_module(Ici),
    directory_file_path(Ici,'../../logique/donnees/faces',Dossier),
    atom_concat(Nom,'.json',Fichier),
    directory_file_path(Dossier,Fichier,Chemin),
    setup_call_cleanup(open(Chemin,read,Flux,[encoding(utf8)]),
        json_read_dict(Flux,Face,[value_string_as(atom)]), close(Flux)).
marque(Face, Marque) :- Marque = Face.marque.

position_robot(Diags, I, Jeton, Case) :-
    split_string(Jeton,":,","",[Nom,X,Y]),
    lettre_robot(I,L), atom_string(L,Nom),
    number_string(A,X), integer(A), between(0,15,A),
    number_string(B,Y), integer(B), between(0,15,B),
    Case is 16*B+A, \+ centre(Case),
    Index is Case+1, arg(Index,Diags,0).

cible_choisie("cible:vortex", Indices, null, vortex, Indices) :- !.
cible_choisie(Texte, _, Couleur, Forme, [Robot]) :-
    split_string(Texte,":-","",["cible",L,F]),
    atom_string(Lettre,L), atom_string(Forme,F),
    lettre_robot(Robot,Lettre), Robot < 4, couleur(Robot,Couleur).

assembler(Faces, Murs, Diags, Cibles) :-
    length(Zeros,256), maplist(=(0),Zeros),
    Murs =.. [murs|Zeros], Diags =.. [diagonales|Zeros],
    forall((between(0,255,Case), between(0,3,D),
            (centre(Case) -> true ; \+ case_voisine(Case,D,_))),
           fermer(Murs,Case,D)),
    forall((nth0(Quart,Faces,Face), member(Mur,Face.murs),
            case_face(Quart,Mur,P), atom_chars(Mur.cotes,Cotes), member(Cote,Cotes),
            lettre_direction(Initiale,Cote), D is (Initiale+Quart) mod 4),
           fermer(Murs,P,D)),
    forall((nth0(Quart,Faces,Face), member(Diag,Face.diagonales), case_face(Quart,Diag,P)),
           placer_miroir(Quart,Diag,P,Diags)),
    findall(cible(Couleur,Forme,P),
            (nth0(Quart,Faces,Face),member(C,Face.cibles),case_face(Quart,C,P),
             get_dict(couleur,C,Couleur),get_dict(forme,C,Forme)), Cibles).

case_face(Quart, Element, Case) :-
    X = Element.x, Y = Element.y,
    nth0(Quart,[16*Y+X,16*X+15-Y,16*(15-Y)+15-X,16*(15-X)+Y], Calcul),
    Case is Calcul.

case_voisine(Case,D,Suivante) :-
    X is Case mod 16, Y is Case // 16,
    nth0(D,[0-(-1),1-0,0-1,(-1)-0],DX-DY),
    A is X+DX, B is Y+DY, between(0,15,A), between(0,15,B),
    Suivante is 16*B+A.

fermer(Murs,Case,D) :-
    fermer_cote(Murs,Case,D),
    ( case_voisine(Case,D,Autre) ->
        Oppose is (D+2) mod 4, fermer_cote(Murs,Autre,Oppose)
    ; true ).
fermer_cote(Murs,Case,D) :-
    I is Case+1, arg(I,Murs,Masque),
    Bit is Masque \/ (1<<D), nb_setarg(I,Murs,Bit).

placer_miroir(Quart,Diag,Case,Diags) :-
    couleur(Robot,Diag.couleur),
    ( Diag.sens == '/' -> Initial=1 ; Initial=3 ),
    Inversion is 2*(Quart mod 2), Masque is xor(Initial,Inversion),
    I is Case+1, nb_setarg(I,Diags,miroir(Robot,Masque)).

est_but(position(_,_,_,Cible,Gagnants,_), etat(Robots,_,Axes)) :-
    member(Robot,Gagnants), nth0(Robot,Robots,Cible),
    Masque is 3<<(2*Robot), Axes /\ Masque =:= Masque, !.

successeur(position(Edition,Murs,Diags,_,Gagnants,_),etat(Robots,Dernier,Axes),
           Robot-D,etat(Suivant,Dernier1,Axes1)) :-
    nth0(Robot,Robots,Depart,Autres), between(0,3,D),
    Oppose is (D+2) mod 4, Dernier \== Robot-Oppose,
    trajet(Murs,Diags,Robot,Autres,Depart,D,0,0,Fin,Arrivee,AxesCoup),
    Fin =\= Depart, I is Fin+1, arg(I,Diags,0),
    nth0(Robot,Suivant,Fin,Autres),
    ( Edition =:= 1999 -> Dernier1=Robot-Arrivee ; Dernier1=aucun ),
    ( memberchk(Robot,Gagnants) -> Axes1 is Axes \/ (AxesCoup<<(2*Robot)) ; Axes1=Axes ).

% Une case et une direction déjà rencontrées signalent une boucle.
trajet(Murs,_Diags,_Robot,Autres,Case,D,Vus,Axes,Fin,Arrivee,Total) :-
    Bit is 1<<(4*Case+D), Vus /\ Bit =:= 0,
    I is Case+1, arg(I,Murs,Masque),
    pas_dfs(D,Pas), Suivante is Case+Pas,
    ( Masque /\ (1<<D) =\= 0 ; memberchk(Suivante,Autres) ), !,
    Fin=Case, Arrivee=D, Total=Axes.
trajet(Murs,Diags,Robot,Autres,Case,D,Vus,Axes,Fin,Arrivee,Total) :-
    Bit is 1<<(4*Case+D), Vus /\ Bit =:= 0,
    pas_dfs(D,Pas), Suivante is Case+Pas, I is Suivante+1,
    arg(I,Diags,Miroir),
    ( Miroir=miroir(Couleur,Masque), Couleur =\= Robot -> Dir is xor(D,Masque) ; Dir=D ),
    Vus1 is Vus \/ Bit, Axes1 is Axes \/ (1<<(D mod 2)),
    trajet(Murs,Diags,Robot,Autres,Suivante,Dir,Vus1,Axes1,Fin,Arrivee,Total).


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
