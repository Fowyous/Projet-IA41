// Contrôle des invariants d'un plateau assemblé (porté de l'ancien moteur, test_controleur.cpp).
#include <doctest/doctest.h>

#include <rr/donnees/controleur.hpp>

#include <array>
#include <optional>
#include <string>
#include <vector>

using namespace rr::donnees;
using namespace rr::regles;

namespace {

using Anomalies = std::vector<std::string>;

// 17 cases loin du bloc central et loin les unes des autres.
const std::array<Case, 17> PLACES{
    Case{1, 1}, Case{3, 1}, Case{5, 1}, Case{10, 1}, Case{12, 1}, Case{14, 1},
    Case{1, 4}, Case{3, 4}, Case{5, 4}, Case{10, 4}, Case{12, 4}, Case{14, 4},
    Case{1, 12}, Case{3, 12}, Case{5, 12}, Case{10, 12}, Case{12, 12},
};

// Les 16 symboles (couleur × forme, dans cet ordre), puis le vortex : un par place.
std::vector<Cible> ciblesConformes()
{
    std::vector<Cible> cibles;
    std::size_t i = 0;
    for (const Couleur c : {Couleur::ROUGE, Couleur::VERT, Couleur::BLEU, Couleur::JAUNE})
        for (const Forme f : {Forme::CERCLE, Forme::TRIANGLE, Forme::CARRE, Forme::HEXAGONE})
            cibles.push_back(Cible::coloree(c, f, PLACES[i++]));
    cibles.push_back(Cible::vortex(PLACES[16]));
    return cibles;
}

// Chaque cible reçoit un coin en L (murs N et E), sauf celle de la case sansMur.
Plateau plateauAvec(const std::vector<Cible>& cibles, std::optional<Case> sansMur = std::nullopt)
{
    ConstructeurPlateau c;
    for (const Cible& cible : cibles) {
        if (cible.position() != sansMur) {
            c.ajouterMur(cible.position(), Directions::NORD);
            c.ajouterMur(cible.position(), Directions::EST);
        }
        c.ajouterCible(cible);
    }
    return c.construire();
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
        cibles[1] = Cible::coloree(Couleur::ROUGE, Forme::CERCLE, PLACES[1]); // à la place du ROUGE TRIANGLE
        CHECK(controler(plateauAvec(cibles)) == Anomalies{"symbole ROUGE CERCLE présent 2 fois"});
    }
    SUBCASE("deux vortex")
    {
        auto cibles = ciblesConformes();
        cibles[0] = Cible::vortex(PLACES[0]);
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
        cibles[16] = Cible::vortex(Case{7, 7});
        CHECK(controler(plateauAvec(cibles)) == Anomalies{"cible VORTEX en (7,7) : dans le bloc central"});
    }
}

TEST_CASE("une diagonale sur une cible ou dans le bloc central est une anomalie")
{
    ConstructeurPlateau c;
    for (const Cible& cible : ciblesConformes()) {
        c.ajouterMur(cible.position(), Directions::NORD);
        c.ajouterMur(cible.position(), Directions::EST);
        c.ajouterCible(cible);
    }
    c.ajouterDiagonale(Case{2, 2}, Diagonale{Pente::MONTANTE, Couleur::BLEU}); // permise
    CHECK(controler(c.construire()) == Anomalies{});

    c.ajouterDiagonale(PLACES[0], Diagonale{Pente::MONTANTE, Couleur::BLEU});
    c.ajouterDiagonale(Case{8, 7}, Diagonale{Pente::DESCENDANTE, Couleur::VERT});
    CHECK(controler(c.construire()) == Anomalies{"diagonale en (1,1) : sur la cible ROUGE CERCLE",
                                                 "diagonale en (8,7) : dans le bloc central"});
}
