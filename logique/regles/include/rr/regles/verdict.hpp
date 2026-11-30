#pragma once
// Le verdict sur une solution : un code et le rang du coup qui décide (codes repris de l'ancien moteur).

#include <cstdint>

namespace rr::regles {

enum class CodeVerdict : std::uint8_t {
    VALIDE,
    COUP_NUL,           // le coup ne déplace pas son pion, ou finirait sur une barrière diagonale (2013)
    REBOND_INTERDIT,    // même pion, direction opposée, juste après, alors que les règles l'interdisent
    CIBLE_NON_ATTEINTE,
    SANS_RICOCHET,      // le pion de la cible y est arrivé sans avoir changé de direction
    COUPS_EN_TROP,      // la cible était atteinte avant le dernier coup
};

// rang = numéro (à partir de 1) du coup qui décide : VALIDE → nombre de coups de la solution ;
// COUP_NUL, REBOND_INTERDIT → coup fautif ; COUPS_EN_TROP → coup qui a atteint la cible ; sinon → coups joués.
struct Verdict {
    CodeVerdict code;
    int rang;
    friend constexpr bool operator==(const Verdict&, const Verdict&) = default;
};

} // namespace rr::regles
