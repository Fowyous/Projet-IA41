#include "adaptateurs/fausse_logique/faux_solveur.hpp"

#include "adaptateurs/fausse_logique/position_de_test.hpp"

namespace rr {

void FauxSolveur::resoudre(const EtatPartie& depart, Rappel rappel)
{
    if (depart != positionDeTest()) {
        rappel(std::nullopt);
        return;
    }
    rappel(Solution{{{Couleur::Rouge, Direction::Est}, {Couleur::Rouge, Direction::Sud}, {Couleur::Rouge, Direction::Ouest}}});
}

} // namespace rr
