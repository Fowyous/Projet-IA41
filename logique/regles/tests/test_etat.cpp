// Etat (positions des pions), Pion, Coup et options de règle (porté de l'ancien moteur, test_etat.cpp et
// test_regles_edition.cpp ; option coupsExacts ajoutée d'après les livrets, décision B4).
#include <doctest/doctest.h>

#include <rr/regles/coup.hpp>
#include <rr/regles/etat.hpp>
#include <rr/regles/regles.hpp>

#include <array>
#include <vector>

using namespace rr::regles;

TEST_CASE("un état rend la position de chaque pion, selon sa couleur")
{
    const std::array quatre{Case{1, 2}, Case{3, 4}, Case{5, 6}, Case{9, 10}};
    const Etat e{quatre};

    CHECK(e.nbPions() == 4);
    CHECK(e.position(Couleur::ROUGE) == Case{1, 2});
    CHECK(e.position(Couleur::VERT) == Case{3, 4});
    CHECK(e.position(Couleur::BLEU) == Case{5, 6});
    CHECK(e.position(Couleur::JAUNE) == Case{9, 10});
}

TEST_CASE("un état à 5 pions place le pion noir en dernier")
{
    const std::array cinq{Case{1, 2}, Case{3, 4}, Case{5, 6}, Case{9, 10}, Case{14, 0}};
    const Etat e{cinq};

    CHECK(e.nbPions() == 5);
    CHECK(e.position(Couleur::JAUNE) == Case{9, 10});
    CHECK(e.position(Couleur::NOIR) == Case{14, 0});
}

TEST_CASE("les pions d'un état, dans l'ordre des couleurs, et le pion d'une case")
{
    const std::array quatre{Case{1, 2}, Case{3, 4}, Case{5, 6}, Case{9, 10}};
    const Etat e{quatre};
    CHECK(e.pions() == std::vector<Pion>{{Couleur::ROUGE, Case{1, 2}},
                                         {Couleur::VERT, Case{3, 4}},
                                         {Couleur::BLEU, Case{5, 6}},
                                         {Couleur::JAUNE, Case{9, 10}}});
    CHECK(e.pionEn(Case{5, 6}) == Couleur::BLEU);
    CHECK_FALSE(e.pionEn(Case{5, 7}).has_value());
}

TEST_CASE("deplace rend un nouvel état où seul ce pion a changé de case")
{
    const std::array quatre{Case{1, 2}, Case{3, 4}, Case{5, 6}, Case{9, 10}};
    const Etat e{quatre};
    const Etat apres = e.deplace(Couleur::VERT, Case{3, 9});
    CHECK(apres.position(Couleur::VERT) == Case{3, 9});
    CHECK(apres.position(Couleur::ROUGE) == Case{1, 2});
    CHECK(e.position(Couleur::VERT) == Case{3, 4}); // l'état d'origine ne change pas
    CHECK_FALSE(apres == e);
}

TEST_CASE("le rebond : même pion, direction opposée, juste après")
{
    CHECK(estRebond(Coup{Couleur::ROUGE, Directions::EST}, Coup{Couleur::ROUGE, Directions::OUEST}));
    CHECK_FALSE(estRebond(Coup{Couleur::ROUGE, Directions::EST}, Coup{Couleur::ROUGE, Directions::NORD}));
    CHECK_FALSE(estRebond(Coup{Couleur::VERT, Directions::EST}, Coup{Couleur::ROUGE, Directions::OUEST}));
}

TEST_CASE("édition 1999 : 4 pions, ricochet obligatoire, rebond interdit, au plus le nombre annoncé")
{
    const Regles r = Regles::pourEdition(Edition::E1999);
    CHECK(r.edition == Edition::E1999);
    CHECK(r.nbPions == 4);
    CHECK(r.ricochetObligatoire);
    CHECK_FALSE(r.rebondAutorise);
    CHECK_FALSE(r.coupsExacts); // « égal ou inférieur » (règle de 1999)
}

TEST_CASE("édition 2013 : 5 pions, ricochet obligatoire, rebond autorisé, exactement le nombre annoncé")
{
    const Regles r = Regles::pourEdition(Edition::E2013);
    CHECK(r.edition == Edition::E2013);
    CHECK(r.nbPions == 5);
    CHECK(r.ricochetObligatoire);
    CHECK(r.rebondAutorise);
    CHECK(r.coupsExacts); // « in exactly 9 moves » (livret 2013)
}
