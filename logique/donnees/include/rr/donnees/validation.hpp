#pragma once
// Validation d'une position posée, par exemple modifiée à la main dans l'Atelier : la raison d'un refus (un code,
// que le frontend traduit, décision B7) et la case en cause s'il y en a une. Un pion peut être posé sur une cible ;
// en 2013, jamais sur une case à barrière diagonale, où aucun arrêt n'est possible (livret 2013).

#include <rr/donnees/notation.hpp>
#include <rr/regles/case.hpp>

#include <cstdint>
#include <optional>

namespace rr::donnees {

enum class CodeRefusPosition : std::uint8_t {
    NOMBRE_DE_PIONS,        // pas le nombre de l'édition (4 en 1999, 5 en 2013)
    PION_DANS_BLOC_CENTRAL,
    PIONS_SUPERPOSES,
    PION_SUR_BARRIERE,
    CIBLE_ABSENTE,          // la cible n'est pas, à cette case, une cible de ce plateau
    // Plateau modifié à la main (Atelier) : cibles et barrières déplacées.
    CIBLES_SUPERPOSEES,
    CIBLE_DANS_BLOC_CENTRAL,
    CIBLE_SUR_BARRIERE,
    BARRIERE_DANS_BLOC_CENTRAL,
};

struct RefusPosition {
    CodeRefusPosition code;
    std::optional<regles::Case> caseEnCause;
    friend bool operator==(const RefusPosition&, const RefusPosition&) = default;
};

// Le premier refus trouvé (nombre de pions, puis chaque pion dans l'ordre des couleurs, puis le plateau : cibles
// et barrières, puis la cible), ou rien.
std::optional<RefusPosition> validerPosition(const PositionPosee& position);

} // namespace rr::donnees
