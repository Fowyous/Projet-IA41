#pragma once
// Glissade d'un robot, partagée par les fichiers de la fausse logique.

#include <optional>

#include "ports/types.hpp"

namespace rr {

// Fait glisser le robot dans etat ; nullopt si le robot est absent ou ne bouge pas.
std::optional<Deplacement> glisser(EtatPartie& etat, Coup coup);

} // namespace rr
