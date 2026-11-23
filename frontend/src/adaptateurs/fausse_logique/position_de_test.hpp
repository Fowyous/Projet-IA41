#pragma once

#include "ports/types.hpp"

namespace rr {

// Position fixe du squelette : carré rouge en D6, solution optimale en 3 coups
// (R Est, R Sud, R Ouest), vérifiée par une recherche en largeur le 24/11/2026.
EtatPartie positionDeTest();

} // namespace rr
