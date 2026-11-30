#pragma once
// Couleur d'un robot et d'une cible colorée. Ordre du frontend et de l'ancien moteur (il sert d'index) ;
// NOIR = 5e robot de l'édition 2013. Le vortex n'a pas de couleur (pas de MULTICOLORE, voir Cible).

#include <cstdint>

namespace rr::regles {

enum class Couleur : std::uint8_t { ROUGE, VERT, BLEU, JAUNE, NOIR };

} // namespace rr::regles
