#include <rr/donnees/validation.hpp>

#include <algorithm>

namespace rr::donnees {

std::optional<RefusPosition> validerPosition(const PositionPosee& p)
{
    if (p.pions.nbPions() != p.regles.nbPions)
        return RefusPosition{CodeRefusPosition::NOMBRE_DE_PIONS, std::nullopt};

    const auto pions = p.pions.pions();
    for (std::size_t i = 0; i < pions.size(); ++i) {
        const regles::Case c = pions[i].position;
        if (regles::Plateau::estBlocCentral(c))
            return RefusPosition{CodeRefusPosition::PION_DANS_BLOC_CENTRAL, c};
        for (std::size_t j = 0; j < i; ++j)
            if (pions[j].position == c)
                return RefusPosition{CodeRefusPosition::PIONS_SUPERPOSES, c};
        if (p.plateau.diagonale(c))
            return RefusPosition{CodeRefusPosition::PION_SUR_BARRIERE, c};
    }

    const auto cibles = p.plateau.cibles();
    for (std::size_t i = 0; i < cibles.size(); ++i) {
        const regles::Case c = cibles[i].position();
        if (regles::Plateau::estBlocCentral(c))
            return RefusPosition{CodeRefusPosition::CIBLE_DANS_BLOC_CENTRAL, c};
        for (std::size_t j = 0; j < i; ++j)
            if (cibles[j].position() == c)
                return RefusPosition{CodeRefusPosition::CIBLES_SUPERPOSEES, c};
        if (p.plateau.diagonale(c))
            return RefusPosition{CodeRefusPosition::CIBLE_SUR_BARRIERE, c};
    }
    for (int i = 0; i < regles::Case::TAILLE * regles::Case::TAILLE; ++i) {
        const regles::Case c = regles::Case::depuisIndex(i);
        if (regles::Plateau::estBlocCentral(c) && p.plateau.diagonale(c))
            return RefusPosition{CodeRefusPosition::BARRIERE_DANS_BLOC_CENTRAL, c};
    }

    if (std::ranges::find(p.plateau.cibles(), p.cible) == p.plateau.cibles().end())
        return RefusPosition{CodeRefusPosition::CIBLE_ABSENTE, std::nullopt};
    return std::nullopt;
}

} // namespace rr::donnees
