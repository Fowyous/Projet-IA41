#ifndef VERIFICATION_H
#define VERIFICATION_H

#include "Coup.h"
#include "Plateaux.h"
#include "Regles.h"

#include <vector>

// Le verdict sur une solution : un code et le rang du coup qui décide.
enum class CodeVerdict {
    VALIDE,
    COUP_NUL,           // le mouvement ne déplace pas son pion, ou finirait sur une barrière diagonale (2013)
    REBOND_INTERDIT,    // même pion, direction opposée, juste après, alors que les règles l'interdisent
    PION_INCONNU,       // pion absent du plateau
    CIBLE_NON_ATTEINTE,
    SANS_RICOCHET,      // le pion de la cible y est arrivé sans avoir changé de direction
    COUPS_EN_TROP,      // 1999 : la cible était atteinte avant le dernier mouvement
};

// rang = numéro (à partir de 1) du mouvement qui décide : VALIDE → nombre de mouvements de la solution ;
// COUP_NUL, REBOND_INTERDIT, PION_INCONNU → mouvement fautif ; COUPS_EN_TROP → mouvement qui a atteint la cible ;
// sinon → nombre de mouvements joués.
struct Verdict {
    CodeVerdict code;
    int rang;
    friend bool operator==(const Verdict&, const Verdict&) = default;
};

/**
 * @brief Juge une solution jouée depuis la position de depart (ses pions) pour atteindre la cible, hors d'une
 * partie : Atelier, positions publiées, solveurs. Mêmes règles que la démonstration (Jeux::jouerMouvement) :
 * chaque mouvement doit déplacer son pion ; rebond selon l'édition ; réussite quand un pion accepté par la cible
 * s'y arrête, ricochet fait (une déviation par une barrière compte). En 2013 (coupsExacts), seul compte l'état
 * après le dernier mouvement. 0 mouvement n'est jamais valide.
 */
Verdict verifierSolution(const Plateaux& depart, const CiblePlacee& cible, const std::vector<Mouvement>& mouvements,
                         const Regles& regles);

#endif
