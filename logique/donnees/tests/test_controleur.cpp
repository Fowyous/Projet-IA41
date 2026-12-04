// Contrôle des invariants d'un plateau assemblé (porté de l'ancien moteur, test_controleur.cpp).
#include <doctest/doctest.h>

#include <rr/donnees/controleur.hpp>

#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace rr::donnees;
namespace {

using Anomalies = std::vector<std::string>;
using Place = std::pair<int, int>;

// 17 cases loin du bloc central et loin les unes des autres.
const std::array<Place, 17> PLACES{{
    {1, 1}, {3, 1}, {5, 1}, {10, 1}, {12, 1}, {14, 1},
    {1, 4}, {3, 4}, {5, 4}, {10, 4}, {12, 4}, {14, 4},
    {1, 12}, {3, 12}, {5, 12}, {10, 12}, {12, 12},
}};

CiblePlacee en(Place p, Cible c)
{
    return CiblePlacee{p.first, p.second, c};
}

// Les 16 symboles (couleur × forme, dans cet ordre), puis le vortex : un par place.
std::vector<CiblePlacee> ciblesConformes()
{
    std::vector<CiblePlacee> cibles;
    std::size_t i = 0;
    for (const Couleur c : {Couleur::ROUGE, Couleur::VERT, Couleur::BLEU, Couleur::JAUNE})
        for (const Forme f : {Forme::CERCLE, Forme::TRIANGLE, Forme::CARRE, Forme::HEXAGONE})
            cibles.push_back(en(PLACES[i++], Cible(c, f, false)));
    cibles.push_back(en(PLACES[16], Cible::vortex(false)));
    return cibles;
}

// Chaque cible reçoit un coin en L (murs N et E), sauf celle de la case sansMur.
Plateaux plateauAvec(const std::vector<CiblePlacee>& cibles, std::optional<Place> sansMur = std::nullopt)
{
    Plateaux p;
    for (const CiblePlacee& c : cibles) {
        if (Place{c.x, c.y} != sansMur) {
            p.ajouterMur(c.x, c.y, NORD);
            p.ajouterMur(c.x, c.y, EST);
        }
        p.placerCible(c.x, c.y, c.cible);
    }
    return p;
}

} // namespace

TEST_CASE("un plateau conforme n'a aucune anomalie")
{
    CHECK(controler(plateauAvec(ciblesConformes())) == Anomalies{});
}

TEST_CASE("chaque plateau abîmé donne exactement son anomalie")
{
    SUBCASE("une cible en moins")
    {
        auto cibles = ciblesConformes();
        cibles.erase(cibles.begin() + 3);
        CHECK(controler(plateauAvec(cibles)) == Anomalies{"16 cibles au lieu de 17"});
    }
    SUBCASE("un symbole en double")
    {
        auto cibles = ciblesConformes();
        cibles[1] = en(PLACES[1], Cible(Couleur::ROUGE, Forme::CERCLE, false)); // à la place du ROUGE TRIANGLE
        CHECK(controler(plateauAvec(cibles)) == Anomalies{"symbole ROUGE CERCLE présent 2 fois"});
    }
    SUBCASE("deux vortex")
    {
        auto cibles = ciblesConformes();
        cibles[0] = en(PLACES[0], Cible::vortex(false));
        CHECK(controler(plateauAvec(cibles)) == Anomalies{"2 vortex au lieu de 1"});
    }
    SUBCASE("une cible hors d'un coin en L")
    {
        CHECK(controler(plateauAvec(ciblesConformes(), PLACES[5])) ==
              Anomalies{"cible VERT TRIANGLE en (14,1) : pas dans un coin en L"});
    }
    SUBCASE("une cible dans le bloc central")
    {
        auto cibles = ciblesConformes();
        cibles[16] = CiblePlacee{7, 7, Cible::vortex(false)};
        CHECK(controler(plateauAvec(cibles)) == Anomalies{"cible VORTEX en (7,7) : dans le bloc central"});
    }
}

TEST_CASE("une diagonale sur une cible ou dans le bloc central est une anomalie")
{
    Plateaux p = plateauAvec(ciblesConformes());
    p.ajouterDiagonale(2, 2, Diagonale{Pente::MONTANTE, Couleur::BLEU}); // permise
    CHECK(controler(p) == Anomalies{});

    p.ajouterDiagonale(1, 1, Diagonale{Pente::MONTANTE, Couleur::BLEU});
    p.ajouterDiagonale(8, 7, Diagonale{Pente::DESCENDANTE, Couleur::VERT});
    CHECK(controler(p) == Anomalies{"diagonale en (1,1) : sur la cible ROUGE CERCLE",
                                                 "diagonale en (8,7) : dans le bloc central"});
}
