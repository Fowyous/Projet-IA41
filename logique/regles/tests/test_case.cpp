// Case : une coordonnée du plateau 16 × 16 (porté de l'ancien moteur, test_case.cpp).
#include <doctest/doctest.h>

#include <rr/regles/case.hpp>

using namespace rr::regles;

TEST_CASE("une case se repère par sa colonne x et sa ligne y, index = y*16 + x")
{
    const Case c{3, 5};
    CHECK(c.x() == 3);
    CHECK(c.y() == 5);
    CHECK(c.index() == 83);

    const Case coinDuCentre = Case::depuisIndex(119);
    CHECK(coinDuCentre.x() == 7);
    CHECK(coinDuCentre.y() == 7);
    CHECK(coinDuCentre == Case{7, 7});
    CHECK(Case::depuisIndex(255) == Case{15, 15});
}

TEST_CASE("la voisine d'une case suit la direction, y augmente vers le bas")
{
    const Case c{3, 5};
    CHECK(c.voisine(Directions::NORD) == Case{3, 4});
    CHECK(c.voisine(Directions::SUD) == Case{3, 6});
    CHECK(c.voisine(Directions::EST) == Case{4, 5});
    CHECK(c.voisine(Directions::OUEST) == Case{2, 5});
}

TEST_CASE("une case au bord du plateau n'a pas de voisine vers l'extérieur")
{
    CHECK_FALSE(Case{3, 0}.voisine(Directions::NORD).has_value());
    CHECK_FALSE(Case{4, 15}.voisine(Directions::SUD).has_value());
    CHECK_FALSE(Case{15, 2}.voisine(Directions::EST).has_value());
    CHECK_FALSE(Case{0, 9}.voisine(Directions::OUEST).has_value());
    CHECK(Case{0, 0}.voisine(Directions::EST) == Case{1, 0});
}

TEST_CASE("validité d'une coordonnée venue de l'extérieur")
{
    CHECK(Case::estValide(0, 0));
    CHECK(Case::estValide(15, 15));
    CHECK_FALSE(Case::estValide(-1, 3));
    CHECK_FALSE(Case::estValide(3, 16));
}
