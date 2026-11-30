#pragma once
// Le déroulement d'une partie (livrets 1999 et 2013, docs/logique/recherche-regles-officielles.md ; décisions B4,
// B5, B7, B10 à B12). Pur : nouvelle() met en place, appliquer() applique une action datée et rend le nouvel état.
// Aucune horloge n'est lue ici : l'appelant date chaque action (millisecondes depuis le début de la partie), ce qui
// rend les tests déterministes et la pause exacte. Réécrit d'après l'architecture de l'équipe (Jeux, Tour, Coup,
// ExecuteurCoup) et le moteur éprouvé de l'ancien projet.
//
//   RÉFLEXION ──1re annonce──► SABLIER ──fin──► DÉMONSTRATION ──réussite ou plus d'annonceur──► RÉSULTAT
//       │  (sablier automatique,             (dans l'ordre des annonces ;          │ Suivante ou délai
//       │   plafond : cible remélangée)       échec : pions remis, suivant)        ▼
//       └──────────────────────────────── nouvelle cible ◄──────────────────── manche suivante ──► FIN

#include <rr/donnees/notation.hpp>
#include <rr/donnees/tirage.hpp>
#include <rr/regles/cible.hpp>
#include <rr/regles/coup.hpp>
#include <rr/regles/deplacement.hpp>
#include <rr/regles/etat.hpp>
#include <rr/regles/plateau.hpp>
#include <rr/regles/regles.hpp>

#include <array>
#include <chrono>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace rr::partie {

// Repère du temps d'une partie : son début. Un instant n'est pas une durée (deux instants ne s'additionnent pas).
struct RepereDePartie {
    using rep = std::int64_t;
    using period = std::milli;
    using duration = std::chrono::milliseconds;
    using time_point = std::chrono::time_point<RepereDePartie, duration>;
    static constexpr bool is_steady = true;
};
using Duree = std::chrono::milliseconds;
using Instant = std::chrono::time_point<RepereDePartie, Duree>;

enum class Phase : std::uint8_t { REFLEXION, SABLIER, DEMONSTRATION, RESULTAT, FIN };

// Départage de deux annonces égales : 1999 « le moins de jetons, puis l'ordre des annonces » ; 2013 « l'ordre ».
enum class Departage : std::uint8_t { MOINS_DE_JETONS_PUIS_ORDRE, ORDRE_DES_ANNONCES };

// Durées d'une manche ; une durée absente veut dire « pas de limite ».
struct ReglagesChrono {
    std::optional<Duree> plafondReflexion;   // réflexion trop longue → personne n'a réussi (RÉSULTAT)
    std::optional<Duree> sablierAutomatique; // réflexion sans annonce → le sablier part seul (livrets : 4 à 5 min)
    Duree sablier;                           // après la première annonce (livrets : environ 1 min)
    std::optional<Duree> demonstration;      // temps maximal d'une démonstration
    std::optional<Duree> mancheSuivante;     // RÉSULTAT → manche suivante d'elle-même ; vide : on attend Suivante

    static ReglagesChrono classique();       // réflexion libre, sablier auto 5 min, sablier 60 s, démo libre ;
                                             // les préréglages attendent Suivante au résultat (analyse)
    static ReglagesChrono rapide();          // plafond 3 min, sablier 30 s, démonstration 60 s
    friend bool operator==(const ReglagesChrono&, const ReglagesChrono&) = default;
};

struct ReglagesPartie {
    regles::Regles regles;
    ReglagesChrono chrono;
    Departage departage;
    std::optional<int> jetonsPourGagner;     // vide : 8 / 6 / 5 pour 2 / 3 / 4 joueurs, sinon les 17
    // Vide : tout est tiré avec la graine. Sinon, une position posée (faite de nos faces ou non, par exemple depuis
    // l'Atelier) : ses pions, sa cible en première manche, et les autres cibles de son plateau en pioche.
    std::optional<donnees::PositionPosee> depart;
    std::uint64_t graine;

    static ReglagesPartie pourEdition(regles::Edition edition, std::uint64_t graine);
    friend bool operator==(const ReglagesPartie&, const ReglagesPartie&) = default;
};

struct Joueur {
    std::string prenom;
    std::vector<regles::Cible> jetons; // cibles gagnées
    friend bool operator==(const Joueur&, const Joueur&) = default;
};

// Une annonce, gardée même quand son auteur la baisse ensuite.
struct Annonce {
    int joueur;
    int nbCoups;
    Instant instant;
    int rang; // ordre d'arrivée dans la manche (départage d'un même instant)
    friend bool operator==(const Annonce&, const Annonce&) = default;
};

struct Manche {
    int numero;                               // 1 pour la première cible, +1 à chaque nouvelle cible
    regles::Cible cible;
    regles::Etat depart;                      // pions au début de la manche, remis en place après un échec
    Phase phase;
    Instant debut;                            // début de la réflexion
    std::vector<Annonce> annonces;
    std::optional<Instant> finSablier;
    std::vector<int> annonceurs;              // démonstrations restantes, dans l'ordre ; le premier démontre
    std::vector<regles::Coup> coups;          // coups acceptés de la démonstration en cours
    std::array<std::uint8_t, regles::Etat::MAX_PIONS> axes{}; // axes parcourus par pion (1 vertical, 2 horizontal)
    std::optional<regles::Coup> dernierCoup;  // avec la direction de son arrivée (rebond)
    std::optional<Instant> finDemo;
    std::optional<Instant> finResultat;
    std::optional<int> gagnant;               // en RÉSULTAT
    friend bool operator==(const Manche&, const Manche&) = default;
};

struct EtatPartie {
    ReglagesPartie reglages;
    std::array<std::string, 4> faces;
    regles::Plateau plateau;
    regles::Etat pions;
    std::vector<Joueur> joueurs;
    int jetonsPourGagner;
    Manche manche;
    std::vector<regles::Cible> pioche;        // cibles pas encore gagnées, hors cible en cours
    donnees::Alea alea;
    Instant dernierInstant{};
    std::optional<Instant> debutPause;
    friend bool operator==(const EtatPartie&, const EtatPartie&) = default;
};

// Pourquoi une action est refusée : un code stable, que le frontend traduit (décision B7). Un refus n'est pas une
// erreur du programme : l'état rendu est celui d'avant (échéances traitées jusqu'à l'instant de l'action).
enum class CodeRefus : std::uint8_t {
    // mise en place
    NB_JOUEURS,             // 1 à 8
    PRENOM_VIDE,
    JETONS_INVALIDES,       // imposés hors de 1 à 17
    DEPART_INVALIDE,        // position imposée d'une autre édition, mal assemblée ou mal placée
    // déroulement
    TEMPS_RECULE,           // instant antérieur au dernier instant de la partie
    PHASE_INTERDITE,
    JOUEUR_INCONNU,
    ANNONCE_HORS_LIMITES,   // 1 à 99
    ANNONCE_PAS_PLUS_BASSE, // jamais à la hausse (ni égale) pour soi
    PAS_TON_TOUR,           // seul l'annonceur courant démontre
    PION_INCONNU,           // pion absent de l'édition (le noir en 1999)
    DEPLACEMENT_IMPOSSIBLE, // le coup ne déplace pas le pion (ou finirait sur une barrière) : non compté
    REBOND_INTERDIT,        // non compté
    PARTIE_TERMINEE,
    EN_PAUSE,
    DEJA_EN_PAUSE,
    PAS_EN_PAUSE,
};

struct Refus {
    CodeRefus code;
    friend bool operator==(const Refus&, const Refus&) = default;
};

// Les actions. Un joueur = son indice dans la partie. Sans joueur, Deplacer et Abandonner visent l'annonceur courant.
struct Tic {};                                   // le temps passe : traite les échéances
// appui : instant de l'appui sur le buzzer, qui date l'annonce (départage, sablier) ; il peut précéder une annonce
// déjà validée. Vide : l'instant de l'action. Un appui après l'action est ramené à l'instant de l'action.
struct Annoncer { int joueur; int nbCoups; std::optional<Instant> appui = std::nullopt; };
struct Deplacer { std::optional<int> joueur; regles::Coup coup; };
struct Abandonner { std::optional<int> joueur; };
struct Suivante {};                              // RÉSULTAT → manche suivante sans attendre
struct Pause {};
struct Reprendre { bool memeManche = true; };    // faux, en réflexion ou au sablier : la cible retourne dans la pioche
struct Terminer {};                              // fin immédiate, avec le classement du moment
using Action = std::variant<Tic, Annoncer, Deplacer, Abandonner, Suivante, Pause, Reprendre, Terminer>;

struct Resultat {
    EtatPartie etat;
    std::optional<Refus> refus;
    std::vector<regles::Segment> trajet; // segments du coup joué par un Deplacer accepté (pour l'animation)
};

std::variant<EtatPartie, Refus> nouvelle(const ReglagesPartie& reglages, std::span<const std::string> prenoms);

// Traite d'abord, dans l'ordre et chacune à son propre instant, les échéances jusqu'à instant inclus ; puis l'action.
Resultat appliquer(const EtatPartie& etat, Instant instant, const Action& action);

// Prochaine échéance (fin du sablier, sablier automatique, plafond, fin de démonstration, manche suivante) ;
// rien en pause, en fin de partie, ou s'il n'y en a pas.
std::optional<Instant> prochaineEcheance(const EtatPartie& etat);

// La dernière annonce de chaque joueur dans la manche, dans l'ordre où ils démontreraient (départage compris).
std::vector<Annonce> annoncesEnVigueur(const EtatPartie& etat);

// Classement : jetons décroissants, puis ordre des joueurs ; ex aequo = même rang (victoire partagée, B12).
struct Classement {
    int joueur;
    int jetons;
    int rang; // 1 = premier
    friend bool operator==(const Classement&, const Classement&) = default;
};
std::vector<Classement> classement(const EtatPartie& etat);

} // namespace rr::partie
