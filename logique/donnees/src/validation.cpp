#include <rr/donnees/validation.hpp>

#include <algorithm>

namespace rr::donnees {

std::optional<RefusPosition> validerPosition(const PositionPosee& p)
{
    if (static_cast<int>(p.pions.size()) != p.regles.nbPions)
        return RefusPosition{CodeRefusPosition::NOMBRE_DE_PIONS, std::nullopt};

    for (std::size_t i = 0; i < p.pions.size(); ++i) {
        const Coordonnees c = p.pions[i];
        if (!Plateaux::estDansPlateau(c.x, c.y))
            return RefusPosition{CodeRefusPosition::PION_HORS_PLATEAU, c};
        if (Plateaux::estBlocCentral(c.x, c.y))
            return RefusPosition{CodeRefusPosition::PION_DANS_BLOC_CENTRAL, c};
        for (std::size_t j = 0; j < i; ++j)
            if (p.pions[j] == c)
                return RefusPosition{CodeRefusPosition::PIONS_SUPERPOSES, c};
        if (p.plateau.getCase(c.x, c.y).getDiagonale())
            return RefusPosition{CodeRefusPosition::PION_SUR_BARRIERE, c};
    }

    const auto cibles = p.plateau.getCibles();
    for (const CiblePlacee& c : cibles) {
        if (Plateaux::estBlocCentral(c.x, c.y))
            return RefusPosition{CodeRefusPosition::CIBLE_DANS_BLOC_CENTRAL, Coordonnees{c.x, c.y}};
        if (p.plateau.getCase(c.x, c.y).getDiagonale())
            return RefusPosition{CodeRefusPosition::CIBLE_SUR_BARRIERE, Coordonnees{c.x, c.y}};
    }
    for (int y = 0; y < Plateaux::TAILLE; ++y)
        for (int x = 0; x < Plateaux::TAILLE; ++x)
            if (Plateaux::estBlocCentral(x, y) && p.plateau.getCase(x, y).getDiagonale())
                return RefusPosition{CodeRefusPosition::BARRIERE_DANS_BLOC_CENTRAL, Coordonnees{x, y}};

    const bool cibleSurLePlateau = std::ranges::any_of(cibles, [&](const CiblePlacee& c) {
        return c.x == p.cible.x && c.y == p.cible.y && c.cible.memeSymbole(p.cible.cible);
    });
    if (!cibleSurLePlateau)
        return RefusPosition{CodeRefusPosition::CIBLE_ABSENTE, std::nullopt};
    return std::nullopt;
}

} // namespace rr::donnees
