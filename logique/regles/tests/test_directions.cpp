// Directions de déplacement (nom et ordre repris du code de l'équipe : NORD, EST, SUD, OUEST).
#include <doctest/doctest.h>

#include <rr/regles/directions.hpp>

using namespace rr::regles;

TEST_CASE("la direction opposée")
{
    CHECK(opposee(Directions::NORD) == Directions::SUD);
    CHECK(opposee(Directions::SUD) == Directions::NORD);
    CHECK(opposee(Directions::EST) == Directions::OUEST);
    CHECK(opposee(Directions::OUEST) == Directions::EST);
}

TEST_CASE("verticale ou horizontale")
{
    CHECK(estVerticale(Directions::NORD));
    CHECK(estVerticale(Directions::SUD));
    CHECK_FALSE(estVerticale(Directions::EST));
    CHECK_FALSE(estVerticale(Directions::OUEST));
}

TEST_CASE("perpendiculaires : base du ricochet obligatoire")
{
    CHECK(sontPerpendiculaires(Directions::NORD, Directions::EST));
    CHECK(sontPerpendiculaires(Directions::OUEST, Directions::SUD));
    CHECK_FALSE(sontPerpendiculaires(Directions::NORD, Directions::SUD));  // un rebond n'est pas un ricochet
    CHECK_FALSE(sontPerpendiculaires(Directions::EST, Directions::EST));
}

TEST_CASE("l'ordre NORD, EST, SUD, OUEST sert d'index (murs, coups possibles)")
{
    CHECK(static_cast<int>(Directions::NORD) == 0);
    CHECK(static_cast<int>(Directions::EST) == 1);
    CHECK(static_cast<int>(Directions::SUD) == 2);
    CHECK(static_cast<int>(Directions::OUEST) == 3);
}
