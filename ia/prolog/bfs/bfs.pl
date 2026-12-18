:- encoding(utf8).
/*  bfs.pl : solveur BFS (recherche en largeur). Trouve une solution la plus courte.

    Dans un terminal :
        swipl -q -g main -t halt bfs/bfs.pl -- "1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:R-hexagone"
    Lancé par le jeu (messages JSON, une ligne par message) :
        swipl -q -g main -t halt bfs/bfs.pl
*/
:- module(bfs, [bfs/3, main/0]).

:- use_module(library(lists)).
:- use_module(library(option)).
:- use_module(library(rbtrees)).
:- use_module(library(http/json)).
:- use_module(library(readutil)).
:- use_module('../plateau').   % plateau commun à tous les solveurs Prolog

ignorer_progres(_, _).

profondeur_max_defaut(30).
limite_temps_defaut(60.0).      % secondes

%!  bfs(+Position, +Options, -Resultat)
%
%   Explore tous les états à 1 coup, puis à 2 coups, etc.
%   Options : profondeur_max(N), limite_temps(Secondes),
%             progres(But)  appelé avec (Profondeur, Explores) après chaque profondeur,
%             arret(But)    la recherche s'interrompt dès que ce but réussit.
%   Resultat = resultat(Statut, Coups, Explores, Profondeur, DureeSecondes) avec
%   Statut parmi solution, aucune, profondeur, temps, arret ;
%   Coups = liste de coup(LettreRobot, LettreDirection).
bfs(Position, Options, Resultat) :-
    profondeur_max_defaut(PD), limite_temps_defaut(LD),
    option(profondeur_max(ProfMax), Options, PD),
    option(limite_temps(Limite), Options, LD),
    option(progres(Progres), Options, ignorer_progres),
    option(arret(Arret), Options, fail),
    get_time(Debut),
    Position = position(_, _, _, _, _, Depart),
    % Vus sert à la fois d'ensemble des états déjà vus et de chemin de retour :
    % état -> parent(ÉtatPrécédent, Coup), ou `aucun` pour le départ.
    rb_new(Vide),
    rb_insert_new(Vide, Depart, aucun, Vus0),
    Contexte = contexte(Position, ProfMax, Limite, Debut, Arret, Progres),
    niveaux(Contexte, [Depart], 0, Vus0, 1, Statut, Vus, Explores, Profondeur),
    (   Statut == solution
    ->  Profondeur >= 1,
        but_trouve(Vus, Coups)
    ;   Coups = []
    ),
    get_time(Fin),
    Duree is Fin - Debut,
    Resultat = resultat(Statut, Coups, Explores, Profondeur, Duree).

% niveaux(+Ctx, +Niveau, +Prof, +Vus, +N, -Statut, -VusFinal, -Explores, -ProfFinale)
niveaux(contexte(_, ProfMax, _, _, _, _), Niveau, Prof, Vus, N, Statut, Vus, N, Prof) :-
    (   Niveau == []         -> Statut = aucune
    ;   Prof >= ProfMax      -> Statut = profondeur
    ),
    !.
niveaux(Ctx, Niveau, Prof, Vus0, N0, Statut, Vus, N, ProfFinale) :-
    Ctx = contexte(_, _, _, _, _, Progres),
    traiter_niveau(Niveau, Ctx, Vus0, N0, [], Vus1, N1, Suivant, Issue),
    (   Issue = but(Etat)
    ->  Statut = solution, Vus = Vus1, N = N1, ProfFinale is Prof + 1,
        nb_setval(bfs_but, Etat)
    ;   Issue = interrompu(Raison)
    ->  Statut = Raison, Vus = Vus1, N = N1, ProfFinale = Prof
    ;   Prof1 is Prof + 1,
        call(Progres, Prof1, N1),
        niveaux(Ctx, Suivant, Prof1, Vus1, N1, Statut, Vus, N, ProfFinale)
    ).

% Développe tous les états d'un niveau. Suivant est dans l'ordre de découverte.
traiter_niveau([], _, Vus, N, Acc, Vus, N, Suivant, continue) :-
    reverse(Acc, Suivant).
traiter_niveau([Etat|Autres], Ctx, Vus0, N0, Acc0, Vus, N, Suivant, Issue) :-
    Ctx = contexte(Position, _, Limite, Debut, Arret, _),
    get_time(Maintenant),
    (   call(Arret)
    ->  Vus = Vus0, N = N0, Suivant = [], Issue = interrompu(arret)
    ;   Maintenant - Debut > Limite
    ->  Vus = Vus0, N = N0, Suivant = [], Issue = interrompu(temps)
    ;   findall(Coup-Nouveau, successeur(Position, Etat, Coup, Nouveau), Successeurs),
        traiter_successeurs(Successeurs, Position, Etat, Vus0, N0, Acc0, Vus1, N1, Acc1, Issue1),
        (   Issue1 = continue
        ->  traiter_niveau(Autres, Ctx, Vus1, N1, Acc1, Vus, N, Suivant, Issue)
        ;   Vus = Vus1, N = N1, Suivant = [], Issue = Issue1
        )
    ).

traiter_successeurs([], _, _, Vus, N, Acc, Vus, N, Acc, continue).
traiter_successeurs([Coup-Nouveau|Reste], Position, Etat, Vus0, N0, Acc0, Vus, N, Acc, Issue) :-
    (   rb_lookup(Nouveau, _, Vus0)               % déjà vu par un chemin aussi court
    ->  traiter_successeurs(Reste, Position, Etat, Vus0, N0, Acc0, Vus, N, Acc, Issue)
    ;   rb_insert_new(Vus0, Nouveau, parent(Etat, Coup), Vus1),
        N1 is N0 + 1,
        % Tester le but dès la création évite de développer un niveau de plus.
        (   est_but(Position, Nouveau)
        ->  Vus = Vus1, N = N1, Acc = Acc0, Issue = but(Nouveau)
        ;   traiter_successeurs(Reste, Position, Etat, Vus1, N1, [Nouveau|Acc0], Vus, N, Acc, Issue)
        )
    ).

% Remonte du but jusqu'au départ pour reconstituer les coups.
but_trouve(Vus, Coups) :-
    nb_getval(bfs_but, But),
    remonter(Vus, But, [], Coups).

remonter(Vus, Etat, Acc, Coups) :-
    rb_lookup(Etat, Parent, Vus),
    (   Parent == aucun
    ->  Coups = Acc
    ;   Parent = parent(Pere, Robot-Dir),
        lettre_robot(Robot, LR), lettre_direction(Dir, LD),
        remonter(Vus, Pere, [coup(LR, LD)|Acc], Coups)
    ).

/* ---------------------------------------------------------------------------
   Protocole JSON avec le jeu : un message par ligne.
   --------------------------------------------------------------------------- */

:- dynamic stop_pour/1.        % numéro de la recherche à interrompre

envoyer(Dict) :-
    with_mutex(sortie_json,
               ( json_write_dict(current_output, Dict, [width(0)]),
                 nl,
                 flush_output )).

coups_json([], []).
coups_json([coup(R, D)|Reste], [[R, D]|Json]) :- coups_json(Reste, Json).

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
    flag(bfs_numero, Prochain, Prochain),
    Courant is Prochain - 1,
    assertz(stop_pour(Courant)).
traiter_message(solve, Message, File) :- !,
    flag(bfs_numero, Numero, Numero + 1),
    thread_send_message(File, solve(Numero, Message)).
traiter_message(version, _, _) :- !,
    envoyer(_{type: version, name: "BFS", language: "Prolog", protocol: 1}).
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
            bfs(Position,
                [ profondeur_max(ProfMax), limite_temps(Limite),
                  progres(envoyer_progres), arret(stop_pour(Numero)) ],
                resultat(Statut, Coups, Explores, Profondeur, Duree)),
            Ms is round(Duree * 1000),
            Commun = _{explored: Explores, depth: Profondeur, timeMs: Ms},
            (   Statut == solution
            ->  coups_json(Coups, Json),
                envoyer(Commun.put(_{type: solution, moves: Json, optimal: true}))
            ;   envoyer(Commun.put(_{type: no_solution, reason: Statut}))
            ) ),
          Erreur,
          ( message_erreur(Erreur, Texte2),
            envoyer(_{type: error, message: Texte2}) )).

envoyer_progres(Profondeur, Explores) :-
    envoyer(_{type: progress, depth: Profondeur, explored: Explores}).

message_erreur(erreur_position(M), M) :- !.
message_erreur(Erreur, M) :- message_to_codes_(Erreur, M).
message_to_codes_(Erreur, M) :- format(string(M), "~q", [Erreur]).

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
    ->  Args = Reste                            % le premier élément était le programme
    ;   Args = Args0
    ).

en_terminal(Notation) :-
    catch(lire_position(Notation, Position), erreur_position(M),
          ( format(user_error, "Erreur : ~w~n", [M]), halt(1) )),
    bfs(Position, [progres(afficher_progres)],
        resultat(Statut, Coups, Explores, _, Duree)),
    (   Statut == solution
    ->  length(Coups, Nombre),
        findall(Mot, ( member(coup(R, D), Coups), atom_concat(R, D, Mot) ), Mots),
        atomic_list_concat(Mots, ' ', Texte),
        format("Solution en ~d coups : ~w~n", [Nombre, Texte])
    ;   format("Pas de solution (~w)~n", [Statut])
    ),
    format("~d etats, ~2f s~n", [Explores, Duree]).

afficher_progres(Profondeur, Explores) :-
    format("profondeur ~d : ~d etats~n", [Profondeur, Explores]).
