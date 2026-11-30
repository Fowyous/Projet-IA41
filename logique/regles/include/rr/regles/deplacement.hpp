#pragma once
// Le déplacement d'un pion : il glisse jusqu'au premier obstacle (mur, bord, bloc central ou autre pion ; sa
// propre case de départ n'en est pas un) et traverse les cibles. En 2013, une barrière diagonale d'une autre
// couleur le dévie d'un quart de tour ; un coup qui finirait sur une case à barrière est interdit.

#include <rr/regles/coup.hpp>
#include <rr/regles/etat.hpp>
#include <rr/regles/plateau.hpp>
#include <rr/regles/regles.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace rr::regles {

// Un morceau en ligne droite du trajet d'un coup, de depart à arrivee, dans cette direction.
struct Segment {
    Case depart;
    Case arrivee;
    Directions direction;
    friend constexpr bool operator==(const Segment&, const Segment&) = default;
};

// Les segments du coup ; vide si le coup est nul, s'il finirait sur une case à barrière ou s'il bouclerait.
std::vector<Segment> trajet(const Plateau& plateau, const Etat& etat, Coup coup);

// Le coup résumé sans allouer (pour l'IA) : arrivée (case de départ si le trajet est vide), axes parcourus
// (1 = vertical, 2 = horizontal, 3 = les deux, 0 si vide) et direction du dernier segment.
struct Glissade {
    Case arrivee;
    std::uint8_t axes;
    Directions directionFinale;
    friend constexpr bool operator==(const Glissade&, const Glissade&) = default;
};
Glissade glissade(const Plateau& plateau, const Etat& etat, Coup coup);

// Case où s'arrête le pion ; sa case de départ si le coup est nul ou interdit.
Case arrivee(const Plateau& plateau, const Etat& etat, Couleur pion, Directions direction);

// État après le coup : seul le pion du coup change de case. N'en juge pas la validité (voir la vérification).
Etat jouer(const Plateau& plateau, const Etat& etat, Coup coup);

// Coups qui déplacent vraiment un pion, dans l'ordre des couleurs puis NORD, EST, SUD, OUEST ; sans les rebonds
// si les règles les interdisent (dernierCoup : le coup précédent, avec la direction de son arrivée).
std::vector<Coup> coupsPossibles(const Plateau& plateau, const Etat& etat, const Regles& regles,
                                 std::optional<Coup> dernierCoup);

// Une arrivée possible d'un pion : la direction jouée et la case où il s'arrête.
struct Destination {
    Directions direction;
    Case arrivee;
    friend constexpr bool operator==(const Destination&, const Destination&) = default;
};

// Nom et idée de l'équipe (Plateaux::destinationsPossibles) : les arrivées du pion s'il partait de la case
// depart (supposée ou réelle), dans l'ordre NORD, EST, SUD, OUEST, sans les directions nulles. Le pion quitte sa
// case réelle pour la simulation : il ne s'y bloque pas. Vide si depart est occupée par un autre pion ou dans
// le bloc central.
std::vector<Destination> destinationsPossibles(const Plateau& plateau, const Etat& etat, Couleur pion, Case depart);

} // namespace rr::regles
