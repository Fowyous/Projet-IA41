#pragma once
// Les 4 directions de déplacement d'un robot. Nom et ordre repris du code de l'équipe (src/model/Directions.h) ;
// l'ordre NORD, EST, SUD, OUEST sert d'index (murs, coups possibles) et c'est celui du frontend.

#include <cstdint>

namespace rr::regles {

enum class Directions : std::uint8_t { NORD, EST, SUD, OUEST };

constexpr Directions opposee(Directions d)
{
    switch (d) {
    case Directions::NORD: return Directions::SUD;
    case Directions::EST: return Directions::OUEST;
    case Directions::SUD: return Directions::NORD;
    case Directions::OUEST: return Directions::EST;
    }
    return d; // inatteignable : toutes les valeurs sont traitées
}

constexpr bool estVerticale(Directions d)
{
    return d == Directions::NORD || d == Directions::SUD;
}

// Base du ricochet obligatoire (livrets 1999 et 2013) : un déplacement vertical et un horizontal.
constexpr bool sontPerpendiculaires(Directions a, Directions b)
{
    return estVerticale(a) != estVerticale(b);
}

} // namespace rr::regles
