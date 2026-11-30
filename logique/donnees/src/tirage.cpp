#include <rr/donnees/tirage.hpp>

#include <rr/donnees/assembleur.hpp>

#include <array>
#include <cassert>
#include <vector>

namespace rr::donnees {

int Alea::entier(int min, int max)
{
    assert(min <= max);
    const std::uint64_t etendue = static_cast<std::uint64_t>(static_cast<std::int64_t>(max) - min) + 1;
    // 2^64 mod etendue : les tirages sous ce seuil donneraient un biais, on les rejette.
    const std::uint64_t seuil = (0 - etendue) % etendue;
    std::uint64_t x = suivant();
    while (x < seuil)
        x = suivant();
    return static_cast<int>(static_cast<std::int64_t>(min) + static_cast<std::int64_t>(x % etendue));
}

PositionPosee tirerPosition(regles::Edition edition, Alea& alea)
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
    regles::Plateau plateau = assembler(faces); // quarts différents : marques différentes

    const regles::Regles regles = regles::Regles::pourEdition(edition);
    std::vector<regles::Case> libres;
    for (int i = 0; i < regles::Case::TAILLE * regles::Case::TAILLE; ++i) {
        const regles::Case c = regles::Case::depuisIndex(i);
        const bool interdite = regles::Plateau::estBlocCentral(c) || plateau.diagonale(c) ||
                               (edition == regles::Edition::E2013 && plateau.cibleEn(c));
        if (!interdite)
            libres.push_back(c);
    }
    std::vector<regles::Case> pions;
    for (int i = 0; i < regles.nbPions; ++i) {
        const auto k = static_cast<std::size_t>(alea.entier(0, static_cast<int>(libres.size()) - 1));
        pions.push_back(libres[k]);
        libres.erase(libres.begin() + static_cast<std::ptrdiff_t>(k));
    }

    const auto cibles = plateau.cibles();
    const regles::Cible cible = cibles[static_cast<std::size_t>(alea.entier(0, static_cast<int>(cibles.size()) - 1))];
    return PositionPosee{regles, noms, std::move(plateau), regles::Etat{pions}, cible};
}

Position versPosition(const PositionPosee& p)
{
    return Position{p.regles.edition, p.faces, p.pions, Symbole{p.cible.couleur(), p.cible.forme()}};
}

} // namespace rr::donnees
