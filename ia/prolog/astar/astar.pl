:- encoding(utf8).
/*  astar.pl : solveur A*. Trouve une solution la plus courte en développant peu d'états.

    Dans un terminal :
        swipl -q -g main -t halt astar/astar.pl -- "1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:R-hexagone"
    Lancé par le jeu (messages JSON, une ligne par message, comme bfs.pl) :
        swipl -q -g main -t halt astar/astar.pl

    État : celui du plateau commun, etat(Positions, Dernier, Axes).
    f = g + h, avec g le nombre de coups joués et h une estimation qui ne surestime jamais :
      h = 0 sur le but ; 2 si le robot est sur la cible sans ricochet (il doit repartir puis revenir) ;
      sinon la carte des distances du « jeu simplifié » où le robot gagnant, seul, peut s'arrêter
      sur n'importe quelle case de sa glissade (sauf une diagonale). Une case d'où la cible est
      inaccessible même ainsi vaut l'infini : l'état est abandonné.
    File de priorité : f croissant, puis g décroissant (le plus avancé d'abord), puis ordre d'arrivée.
    Le but est testé quand l'état sort de la file : la solution est alors la plus courte.
*/
:- module(astar, [a_etoile/3, main/0]).

:- use_module(library(lists)).
:- use_module(library(apply)).
:- use_module(library(option)).
:- use_module(library(heaps)).
:- use_module(library(http/json)).
:- use_module(library(readutil)).
:- use_module('../plateau').   % plateau commun à tous les solveurs Prolog

profondeur_max_defaut(30).
limite_temps_defaut(60.0).      % secondes
infini(1000000).
ignorer_progres(_, _).

pas(0,  0, -1).
pas(1,  1,  0).
pas(2,  0,  1).
pas(3, -1,  0).

% Déviation par une diagonale d'une autre couleur : deviation(+Sens, +DirectionAvant, -DirectionApres).
deviation('/',  0, 1).   deviation('/',  1, 0).   deviation('/',  2, 3).   deviation('/',  3, 2).
deviation('\\', 0, 3).   deviation('\\', 1, 2).   deviation('\\', 2, 1).   deviation('\\', 3, 0).

/* ---------------------------------------------------------------------------
   Carte des distances du jeu simplifié
   --------------------------------------------------------------------------- */

%!  carte(+Position, +Robot, -Carte)
%
%   Carte : terme de 256 arguments, le nombre minimal de coups du jeu simplifié pour amener
%   Robot sur la cible depuis chaque case (l'infini si c'est impossible). BFS à l'envers depuis
%   la cible, vague par vague : une glissade se parcourt dans les deux sens, diagonales comprises.
carte(position(_, Murs, Diagonales, Cible, _, _), Robot, Carte) :-
    infini(Infini),
    functor(Carte, carte, 256),
    forall(between(1, 256, I), nb_setarg(I, Carte, Infini)),
    I0 is Cible + 1,
    nb_setarg(I0, Carte, 0),
    vague([Cible], 0, Murs, Diagonales, Robot, Carte).

vague([], _, _, _, _, _) :- !.
vague(Cases, D, Murs, Diagonales, Robot, Carte) :-
    infini(Infini),
    D1 is D + 1,
    findall(C,
            ( member(Case, Cases), between(0, 3, Dir),
              case_de_glissade(Murs, Diagonales, Robot, Case, Dir, 0, C),
              I is C + 1, arg(I, Carte, Infini),
              nb_setarg(I, Carte, D1) ),
            Suivantes),
    vague(Suivantes, D1, Murs, Diagonales, Robot, Carte).

% Énumère les cases où la glissade partie de Case peut s'arrêter dans le jeu simplifié.
case_de_glissade(Murs, Diagonales, Robot, Case, D, Pas, C) :-
    Pas < 1024,                                % une glissade peut tourner en rond
    I is Case + 1,
    arg(I, Murs, Bits),
    Bits /\ (1 << D) =:= 0,
    pas(D, DX, DY),
    Suivante is Case + DX + 16 * DY,
    J is Suivante + 1,
    arg(J, Diagonales, Diag),
    Pas1 is Pas + 1,
    (   Diag = diag(Couleur, Sens)             % pas d'arrêt sur une diagonale
    ->  ( Couleur =\= Robot -> deviation(Sens, D, D1) ; D1 = D ),
        case_de_glissade(Murs, Diagonales, Robot, Suivante, D1, Pas1, C)
    ;   (   C = Suivante
        ;   case_de_glissade(Murs, Diagonales, Robot, Suivante, D, Pas1, C)
        )
    ).

%!  heuristique(+Position, +Cartes, +Etat, -H)
heuristique(Position, _, Etat, 0) :-
    est_but(Position, Etat), !.
heuristique(_, Cartes, etat(Cases, _, _), H) :-
    findall(V,
            ( member(Robot-Carte, Cartes),
              nth0(Robot, Cases, Case),
              I is Case + 1,
              arg(I, Carte, V0),
              ( V0 =:= 0 -> V = 2 ; V = V0 ) ),   % sur la cible sans ricochet
            Valeurs),
    min_list(Valeurs, H).

/* ---------------------------------------------------------------------------
   Recherche A*
   --------------------------------------------------------------------------- */

%!  a_etoile(+Position, +Options, -Resultat)
%
%   Options : profondeur_max(N), limite_temps(Secondes),
%             progres(But)  appelé avec (F, Developpes) quand f augmente,
%             arret(But)    la recherche s'interrompt dès que ce but réussit.
%   Resultat = resultat(Statut, Coups, Developpes, Profondeur, DureeSecondes) avec
%   Statut parmi solution, aucune, profondeur, temps, arret ;
%   Coups = liste de coup(LettreRobot, LettreDirection).
a_etoile(Position, Options, resultat(Statut, Coups, Developpes, Profondeur, Duree)) :-
    profondeur_max_defaut(PD), limite_temps_defaut(LD),
    option(profondeur_max(ProfMax), Options, PD),
    option(limite_temps(Secondes), Options, LD),
    option(progres(Progres), Options, ignorer_progres),
    option(arret(Arret), Options, fail),
    get_time(Debut),
    Fin is Debut + Secondes,
    Position = position(_, _, _, _, Gagnants, Depart),
    findall(R-C, ( member(R, Gagnants), carte(Position, R, C) ), Cartes),
    Stats = stats(0, 0, 0, false),          % développés, arrivées, plus grand f, profondeur atteinte
    setup_call_cleanup(
        ( trie_new(Meilleurs), trie_new(Parents) ),
        chercher(Position, Cartes, Depart, ProfMax, Progres, Arret, Fin,
                 Meilleurs, Parents, Stats, Statut, Coups, Longueur),
        ( trie_destroy(Meilleurs), trie_destroy(Parents) )),
    arg(1, Stats, Developpes),
    ( Statut == solution -> Profondeur = Longueur ; arg(3, Stats, Profondeur) ),
    get_time(Maintenant),
    Duree is Maintenant - Debut.

chercher(Position, Cartes, Depart, ProfMax, Progres, Arret, Fin,
         Meilleurs, Parents, Stats, Statut, Coups, Longueur) :-
    heuristique(Position, Cartes, Depart, H0),
    infini(Infini),
    (   H0 >= Infini
    ->  Statut = aucune, Coups = [], Longueur = 0
    ;   trie_insert(Meilleurs, Depart, 0),
        trie_insert(Parents, Depart, aucun),
        singleton_heap(Tas, p(H0, 0, 0), Depart),
        Ctx = ctx(Position, Cartes, ProfMax, Progres, Arret, Fin, Meilleurs, Parents, Stats),
        catch(explorer(Ctx, Tas, Issue), interruption(Raison), Issue = interrompu(Raison)),
        (   Issue = but(But, G)
        ->  Statut = solution, Longueur = G, remonter(Parents, But, [], Coups)
        ;   Issue = interrompu(Raison)
        ->  Statut = Raison, Coups = [], Longueur = 0
        ;   arg(4, Stats, true)
        ->  Statut = profondeur, Coups = [], Longueur = 0
        ;   Statut = aucune, Coups = [], Longueur = 0
        )
    ).

% explorer(+Ctx, +Tas, -Issue) : sort l'état de plus petit f jusqu'au but ou jusqu'à vider la file.
explorer(Ctx, Tas0, Issue) :-
    (   get_from_heap(Tas0, p(F, MoinsG, _), Etat, Tas1)
    ->  G is -MoinsG,
        Ctx = ctx(Position, _, ProfMax, Progres, Arret, Fin, Meilleurs, _, Stats),
        trie_lookup(Meilleurs, Etat, GConnu),
        (   G > GConnu                          % entrée périmée : un chemin plus court a suivi
        ->  explorer(Ctx, Tas1, Issue)
        ;   est_but(Position, Etat)
        ->  Issue = but(Etat, G)
        ;   compter(Stats, Arret, Fin),
            arg(3, Stats, FMax),
            (   F > FMax
            ->  nb_setarg(3, Stats, F), arg(1, Stats, N), call(Progres, F, N)
            ;   true
            ),
            (   G >= ProfMax
            ->  nb_setarg(4, Stats, true), Tas3 = Tas1
            ;   findall(Coup-Suivant, successeur(Position, Etat, Coup, Suivant), Successeurs),
                foldl(ajouter(Ctx, Etat, G), Successeurs, Tas1, Tas3)
            ),
            explorer(Ctx, Tas3, Issue)
        )
    ;   Issue = vide
    ).

% ajouter(+Ctx, +Parent, +G, +Coup-Suivant, +Tas0, -Tas) : met Suivant dans la file s'il le mérite.
ajouter(Ctx, Parent, G, Coup-Suivant, Tas0, Tas) :-
    Ctx = ctx(Position, Cartes, _, _, _, _, Meilleurs, Parents, Stats),
    G1 is G + 1,
    infini(Infini),
    (   trie_lookup(Meilleurs, Suivant, GConnu), GConnu =< G1
    ->  Tas = Tas0                              % déjà atteint par un chemin aussi court
    ;   heuristique(Position, Cartes, Suivant, H),
        (   H >= Infini
        ->  Tas = Tas0                          % la cible est hors de portée
        ;   trie_update(Meilleurs, Suivant, G1),
            trie_update(Parents, Suivant, parent(Parent, Coup)),
            arg(2, Stats, A0), A is A0 + 1, nb_setarg(2, Stats, A),
            F is G1 + H,
            MoinsG is -G1,
            add_to_heap(Tas0, p(F, MoinsG, A), Suivant, Tas)
        )
    ).

compter(Stats, Arret, Fin) :-
    arg(1, Stats, N0),
    N is N0 + 1,
    nb_setarg(1, Stats, N),
    (   N mod 256 =:= 0
    ->  (   call(Arret) -> throw(interruption(arret))
        ;   get_time(T), T > Fin -> throw(interruption(temps))
        ;   true
        )
    ;   true
    ).

% Remonte du but jusqu'au départ pour reconstituer les coups.
remonter(Parents, Etat, Acc, Coups) :-
    trie_lookup(Parents, Etat, Parent),
    (   Parent == aucun
    ->  Coups = Acc
    ;   Parent = parent(Pere, Robot-Dir),
        lettre_robot(Robot, LR), lettre_direction(Dir, LD),
        remonter(Parents, Pere, [coup(LR, LD)|Acc], Coups)
    ).

/* ---------------------------------------------------------------------------
   Protocole JSON avec le jeu : un message par ligne (comme bfs.pl).
   --------------------------------------------------------------------------- */

:- dynamic stop_pour/1.        % numéro de la recherche à interrompre

envoyer(Dict) :-
    with_mutex(sortie_json,
               ( json_write_dict(current_output, Dict, [width(0)]),
                 nl,
                 flush_output )).

% Fil de lecture : permet de recevoir « stop » pendant une recherche.
lire_entree(File) :-
    read_line_to_string(user_input, Ligne),
    (   Ligne == end_of_file
    ->  thread_send_message(File, fin)
    ;   Ligne == ""
    ->  lire_entree(File)
    ;   traiter_ligne(Ligne, File),
        lire_entree(File)
    ).

traiter_ligne(Ligne, File) :-
    catch(atom_json_dict(Ligne, Message, [value_string_as(atom)]), _, fail),
    is_dict(Message),
    !,
    (   get_dict(type, Message, Type) -> true ; Type = inconnu ),
    traiter_message(Type, Message, File).
traiter_ligne(_, _) :-
    envoyer(_{type: error, message: "message JSON illisible"}).

traiter_message(stop, _, _) :- !,
    flag(astar_numero, Prochain, Prochain),
    Courant is Prochain - 1,
    assertz(stop_pour(Courant)).
traiter_message(solve, Message, File) :- !,
    flag(astar_numero, Numero, Numero + 1),
    thread_send_message(File, solve(Numero, Message)).
traiter_message(version, _, _) :- !,
    envoyer(_{type: version, name: "A*", language: "Prolog", protocol: 1}).
traiter_message(Type, _, _) :-
    format(string(M), "type inconnu : ~w", [Type]),
    envoyer(_{type: error, message: M}).

servir :-
    message_queue_create(File),
    thread_create(lire_entree(File), _, [detached(true)]),
    boucle(File).

boucle(File) :-
    thread_get_message(File, Demande),
    (   Demande == fin
    ->  true
    ;   Demande = solve(Numero, Message),
        call_cleanup(resoudre(Numero, Message), retractall(stop_pour(Numero))),
        boucle(File)
    ).

resoudre(Numero, Message) :-
    catch(( (   get_dict(position, Message, Texte), atom(Texte)
            ->  true
            ;   throw(erreur_position("position absente ou invalide"))
            ),
            lire_position(Texte, Position),
            profondeur_max_defaut(PD), limite_temps_defaut(LD),
            ( get_dict(maxDepth, Message, ProfMax) -> true ; ProfMax = PD ),
            ( get_dict(timeLimit, Message, Limite) -> true ; Limite = LD ),
            ( integer(ProfMax), number(Limite) -> true ; throw(erreur_position("limites invalides")) ),
            a_etoile(Position,
                     [ profondeur_max(ProfMax), limite_temps(Limite),
                       progres(envoyer_progres), arret(stop_pour(Numero)) ],
                     resultat(Statut, Coups, Developpes, Profondeur, Duree)),
            Ms is round(Duree * 1000),
            Commun = _{explored: Developpes, depth: Profondeur, timeMs: Ms},
            (   Statut == solution
            ->  findall([R, D], member(coup(R, D), Coups), Json),
                envoyer(Commun.put(_{type: solution, moves: Json, optimal: true}))
            ;   envoyer(Commun.put(_{type: no_solution, reason: Statut}))
            ) ),
          Erreur,
          ( message_erreur(Erreur, Texte2),
            envoyer(_{type: error, message: Texte2}) )).

envoyer_progres(F, Developpes) :-
    envoyer(_{type: progress, depth: F, explored: Developpes}).

message_erreur(erreur_position(M), M) :- !.
message_erreur(Erreur, M) :- format(string(M), "~q", [Erreur]).

/* ---------------------------------------------------------------------------
   Point d'entrée
   --------------------------------------------------------------------------- */

main :-
    set_stream(user_input, encoding(utf8)),
    set_stream(user_output, encoding(utf8)),
    arguments(Args),
    (   Args = [Notation|_]
    ->  en_terminal(Notation)
    ;   servir
    ).

% Arguments de l'utilisateur, sans le nom du programme ni le séparateur `--`.
arguments(Args) :-
    current_prolog_flag(argv, Argv),
    (   append(_, ['--'|Apres], Argv) -> Args0 = Apres ; Args0 = Argv ),
    (   Args0 = [Premier|Reste],
        current_prolog_flag(executable, Exe),
        file_base_name(Premier, Base), file_base_name(Exe, Base)
    ->  Args = Reste
    ;   Args = Args0
    ).

en_terminal(Notation) :-
    catch(lire_position(Notation, Position), erreur_position(M),
          ( format(user_error, "Erreur : ~w~n", [M]), halt(1) )),
    a_etoile(Position, [progres(afficher_progres)],
             resultat(Statut, Coups, Developpes, _, Duree)),
    (   Statut == solution
    ->  length(Coups, Nombre),
        findall(Mot, ( member(coup(R, D), Coups), atom_concat(R, D, Mot) ), Mots),
        atomic_list_concat(Mots, ' ', Texte),
        format("Solution en ~d coups : ~w~n", [Nombre, Texte])
    ;   format("Pas de solution (~w)~n", [Statut])
    ),
    format("~d etats developpes, ~2f s~n", [Developpes, Duree]).

afficher_progres(F, Developpes) :-
    format("f = ~d : ~d etats developpes~n", [F, Developpes]).
