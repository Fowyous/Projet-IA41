#include <rr/donnees/tirage.hpp>

#include <rr/donnees/assembleur.hpp>

#include <array>
#include <vector>

namespace rr::donnees {

PositionPosee tirerPosition(Edition edition, Alea& alea)
{
    const Quarts quarts = quartsDe(edition);
    std::array<std::size_t, 4> ordre{0, 1, 2, 3};
    alea.melanger(ordre);
    std::array<Face, 4> faces;
    std::array<std::string, 4> noms;
    for (std::size_t place = 0; place < 4; ++place) {
        const auto& choix = quarts[ordre[place]];
        faces[place] = choix[static_cast<std::size_t>(alea.entier(0, static_cast<int>(choix.size()) - 1))];
        noms[place] = faces[place].id;
    }
    Plateaux plateau = assembler(faces); // quarts différents : marques différentes

    const Regles regles = Regles::pourEdition(edition);
    std::vector<Coordonnees> libres;
    for (int y = 0; y < Plateaux::TAILLE; ++y)
        for (int x = 0; x < Plateaux::TAILLE; ++x) {
            const Case& ici = plateau.getCase(x, y);
            const bool interdite = Plateaux::estBlocCentral(x, y) || ici.getDiagonale() ||
                                   (edition == Edition::E2013 && ici.getCible());
            if (!interdite)
                libres.push_back(Coordonnees{x, y});
        }
    std::vector<Coordonnees> pions;
    for (int i = 0; i < regles.nbPions; ++i) {
        const auto k = static_cast<std::size_t>(alea.entier(0, static_cast<int>(libres.size()) - 1));
        pions.push_back(libres[k]);
        libres.erase(libres.begin() + static_cast<std::ptrdiff_t>(k));
    }

    const auto cibles = plateau.getCibles();
    const CiblePlacee cible = cibles[static_cast<std::size_t>(alea.entier(0, static_cast<int>(cibles.size()) - 1))];
    return PositionPosee{regles, noms, std::move(plateau), pions, cible};
}

Position versPosition(const PositionPosee& p)
{
    return Position{p.regles.edition, p.faces, p.pions, Symbole{p.cible.cible.getCouleur(), p.cible.cible.getForme()}};
}

} // namespace rr::donnees
