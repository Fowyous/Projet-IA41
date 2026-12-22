:- encoding(utf8).
% DFS limité et itératif. Même protocole JSON que bfs.pl.
:- module(dfs, [dfs/3, dfs_iteratif/3, main/0]).
:- use_module(library(lists)).
:- use_module(library(option)).
:- use_module(library(http/json)).
:- use_module(library(readutil)).
:- use_module('../plateau').   % plateau commun à tous les solveurs Prolog
:- use_module(elagage).        % coupes propres au DFS


profondeur_max_defaut(30).
limite_temps_defaut(60.0).
ignorer_progres(_, _).

% dfs(+Position, +Options, -Resultat). iteratif(false) fixe la profondeur.
dfs_iteratif(P, Options, R) :- dfs(P, [iteratif(true)|Options], R).
dfs(Position, Options, resultat(Statut, Coups, Explores, Profondeur, Duree)) :-
    profondeur_max_defaut(MaxDefaut),
    limite_temps_defaut(TempsDefaut),
    option(profondeur_max(Max), Options, MaxDefaut),
    option(limite_temps(Secondes), Options, TempsDefaut),
    option(progres(Progres), Options, ignorer_progres),
    option(arret(Arret), Options, fail),
    option(iteratif(Iteratif), Options, true),
    ( Iteratif == true -> Debut = 0 ; Debut = Max ),
    get_time(Depart),
    Fin is Depart + Secondes,
    Stats = stats(0, 0),
    catch(resoudre_dfs(Position, Debut, Max, Progres, Arret, Fin, Stats, Statut, Coups),
          interruption(Statut), Coups = []),
    Stats = stats(Explores, Profondeur),
    get_time(Maintenant),
    Duree is Maintenant - Depart.

resoudre_dfs(Position, Debut, Max, Progres, Arret, Fin, Stats, Statut, Coups) :-
    controle(Arret, Fin),
    preparer_plateau(Position, Plateau),
    Contexte = contexte(Position, Plateau, Stats, Arret, Fin),
    ( between(Debut, Max, Limite),
      essayer_limite(Contexte, Limite, Progres, Coups)
    -> Statut = solution
    ;  Statut = profondeur, Coups = []
    ).

% Une table de visites neuve par limite. Elle est libérée même en cas d'arrêt.
essayer_limite(Contexte, Limite, Progres, Coups) :-
    Contexte = contexte(Position, _, Stats, Arret, Fin),
    Position = position(_, _, _, _, _, Depart),
    controle(Arret, Fin),
    ( setup_call_cleanup(trie_new(Visites),
                         once(explorer(Contexte, Visites, Depart, 0, Limite, Coups)),
                         trie_destroy(Visites))
    -> controle(Arret, Fin),
       length(Coups, Longueur),
       nb_setarg(2, Stats, Longueur)
    ;  controle(Arret, Fin),
       nb_setarg(2, Stats, Limite),
       arg(1, Stats, Nombre),
       ( Limite > 0 -> call(Progres, Limite, Nombre) ; true ),
       fail  % between essaie alors la profondeur suivante.
    ).

% Si la cible est atteinte, il ne reste aucun coup à ajouter.
explorer(contexte(Position, _, _, _, _), _, Etat, _, _, []) :-
    est_but(Position, Etat), !.

explorer(Contexte, Visites, Etat, Profondeur, Limite, [coup(Robot, Direction)|Suite]) :-
    Profondeur < Limite,
    Contexte = contexte(Position, Plateau, Stats, Arret, Fin),
    Reste is Limite - Profondeur,
    cible_accessible(Plateau, Position, Etat, Reste),
    enregistrer_visite(Visites, Etat, Profondeur),
    compter_etat(Stats, Arret, Fin),

    % Si la suite échoue, Prolog revient à voisin_dfs pour essayer un autre coup.
    voisin_dfs(Plateau, Position, Etat, Reste, Numero-Sens, Suivant),
    ProfondeurSuivante is Profondeur + 1,
    explorer(Contexte, Visites, Suivant, ProfondeurSuivante, Limite, Suite),
    lettre_robot(Numero, Robot),
    lettre_direction(Sens, Direction).

% Le trie joue le rôle du dictionnaire Python et conserve les visites
% quand on revient d'une branche. Seul un trajet plus court mérite un nouvel essai.
enregistrer_visite(Visites, Etat, Profondeur) :-
    cle_etat(Etat, Cle),
    ( trie_lookup(Visites, Cle, Ancienne) -> Profondeur < Ancienne ; true ),
    trie_update(Visites, Cle, Profondeur).

% Un numéro de case va de 0 à 255. Multiplier par 256 laisse la place
% pour ajouter la case suivante sans perdre les informations précédentes.
cle_etat(etat(Positions, Dernier, Axes), Cle) :-
    ( Dernier == aucun -> CodeCoup = 0
    ; Dernier = Robot-Direction, CodeCoup is 1 + 4*Robot + Direction ),
    Entete is Axes * 32 + CodeCoup,
    foldl(ajouter_case, Positions, Entete, Cle).

ajouter_case(Case, Avant, Apres) :- Apres is Avant * 256 + Case.

compter_etat(Stats, Arret, Fin) :-
    arg(1, Stats, Nombre),
    Total is Nombre + 1,
    nb_setarg(1, Stats, Total),
    ( Total mod 128 =:= 0 -> controle(Arret, Fin) ; true ).

controle(Arret, Fin) :-
    ( call(Arret) -> throw(interruption(arret))
    ; get_time(T), T >= Fin -> throw(interruption(temps))
    ; true ).

% Communication JSON adaptée des BFS du groupe.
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
    % Distinguer les booléens JSON des chaînes "true" et "false".
    catch(atom_json_dict(Ligne, Message, [value_string_as(atom), true(@(true)), false(@(false))]), _, fail),
    is_dict(Message),
    !,
    (   get_dict(type, Message, Type) -> true ; Type = inconnu ),
    traiter_message(Type, Message, File).
traiter_ligne(_, _) :-
    envoyer(_{type: error, message: "message JSON illisible"}).

traiter_message(stop, _, _) :- !,
    flag(dfs_numero, Prochain, Prochain),
    Courant is Prochain - 1,
    assertz(stop_pour(Courant)).
traiter_message(solve, Message, File) :- !,
    flag(dfs_numero, Numero, Numero + 1),
    thread_send_message(File, solve(Numero, Message)).
traiter_message(version, _, _) :- !,
    envoyer(_{type: version, name: "DFS", language: "Prolog", protocol: 1}).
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
        call_cleanup(resoudre(Numero, Message),retractall(stop_pour(Numero))),
        boucle(File)
    ).

resoudre(Numero, Message) :-
    catch(( lire_demande(Message, Position),
            profondeur_max_defaut(PD), limite_temps_defaut(LD),
            ( get_dict(maxDepth, Message, ProfMax) -> true ; ProfMax = PD ),
            ( get_dict(timeLimit, Message, Limite) -> true ; Limite = LD ),
            ( integer(ProfMax), number(Limite) -> true ; throw(erreur_position("limites invalides")) ),
            % Sans option, conserver l'IDDFS des anciens clients.
            (   get_dict(iteratif, Message, Mode)
            ->  ( Mode == @(true) -> Iteratif = true
                ; Mode == @(false) -> Iteratif = false
                ; throw(erreur_position("iteratif doit être un booléen JSON")) )
            ;   Iteratif = true
            ),
            dfs(Position,
                [ profondeur_max(ProfMax), limite_temps(Limite), iteratif(Iteratif),
                  progres(envoyer_progres), arret(stop_pour(Numero)) ],
                resultat(Statut, Coups, Explores, Profondeur, Duree)),
            Ms is round(Duree * 1000),
            Commun = _{explored: Explores, depth: Profondeur, timeMs: Ms},
            (   Statut == solution
            ->  coups_json(Coups, Json),
                envoyer(Commun.put(_{type: solution, moves: Json, optimal: Iteratif}))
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
    dfs(Position, [progres(afficher_progres)],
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
