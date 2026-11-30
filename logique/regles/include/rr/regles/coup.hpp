#pragma once
// Un coup : quel pion, dans quelle direction (il glisse jusqu'au premier obstacle). Une solution est une suite
// de coups qui peut déplacer plusieurs pions (livrets) ; le Coup de l'équipe ne portait qu'un seul pion.

#include <rr/regles/couleur.hpp>
#include <rr/regles/directions.hpp>

namespace rr::regles {

struct Coup {
    Couleur pion;
    Directions direction;
    friend constexpr bool operator==(const Coup&, const Coup&) = default;
};

// Rebond : le coup repart dans la direction opposée au coup qui le précède immédiatement, avec le même pion
// (précédent donné avec la direction de son arrivée, qui diffère du départ après une barrière diagonale).
constexpr bool estRebond(Coup precedent, Coup coup)
{
    return precedent.pion == coup.pion && precedent.direction == opposee(coup.direction);
}

} // namespace rr::regles
