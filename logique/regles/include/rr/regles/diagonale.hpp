#pragma once
// Barrière diagonale de l'édition 2013 : le robot de sa couleur la traverse, les autres sont déviés d'un
// quart de tour ; aucun robot ne peut s'arrêter sur sa case (livret 2013).

#include <rr/regles/couleur.hpp>

#include <cstdint>

namespace rr::regles {

// MONTANTE « / » va du coin bas gauche au coin haut droit de la case (y vers le bas) ; DESCENDANTE « \ ».
enum class Pente : std::uint8_t { MONTANTE, DESCENDANTE };

struct Diagonale {
    Pente pente;
    Couleur couleur;
    friend constexpr bool operator==(const Diagonale&, const Diagonale&) = default;
};

} // namespace rr::regles
