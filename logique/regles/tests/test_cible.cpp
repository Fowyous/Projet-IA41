// Cible : un symbole du plateau, coloré ou vortex (porté de l'ancien moteur, test_cible.cpp).
#include <doctest/doctest.h>

#include <rr/regles/cible.hpp>

using namespace rr::regles;

TEST_CASE("une cible colorée n'accepte que le robot de sa couleur")
{
    const Cible cercleRouge = Cible::coloree(Couleur::ROUGE, Forme::CERCLE, Case{4, 1});
    CHECK(cercleRouge.accepte(Couleur::ROUGE));
    CHECK_FALSE(cercleRouge.accepte(Couleur::BLEU));
    CHECK_FALSE(cercleRouge.accepte(Couleur::NOIR));
    CHECK_FALSE(cercleRouge.estVortex());
    CHECK(cercleRouge.couleur() == Couleur::ROUGE);
    CHECK(cercleRouge.forme() == Forme::CERCLE);
    CHECK(cercleRouge.position() == Case{4, 1});
}

TEST_CASE("le vortex accepte n'importe quel robot, y compris le noir (livret 2013)")
{
    const Cible vortex = Cible::vortex(Case{7, 5});
    CHECK(vortex.estVortex());
    CHECK(vortex.forme() == Forme::VORTEX);
    CHECK_FALSE(vortex.couleur().has_value());
    for (Couleur c : {Couleur::ROUGE, Couleur::VERT, Couleur::BLEU, Couleur::JAUNE, Couleur::NOIR})
        CHECK(vortex.accepte(c));
}

TEST_CASE("deux cibles sont égales si symbole et case sont les mêmes")
{
    CHECK(Cible::coloree(Couleur::VERT, Forme::TRIANGLE, Case{1, 2}) ==
          Cible::coloree(Couleur::VERT, Forme::TRIANGLE, Case{1, 2}));
    CHECK_FALSE(Cible::coloree(Couleur::VERT, Forme::TRIANGLE, Case{1, 2}) ==
                Cible::coloree(Couleur::VERT, Forme::TRIANGLE, Case{1, 3}));
    CHECK(Cible::coloree(Couleur::VERT, Forme::TRIANGLE, Case{1, 2})
              .memeSymbole(Cible::coloree(Couleur::VERT, Forme::TRIANGLE, Case{9, 9})));
    CHECK_FALSE(Cible::vortex(Case{1, 2}).memeSymbole(Cible::coloree(Couleur::VERT, Forme::TRIANGLE, Case{1, 2})));
}

TEST_CASE("l'ordre des couleurs suit le frontend : rouge, vert, bleu, jaune, noir")
{
    CHECK(static_cast<int>(Couleur::ROUGE) == 0);
    CHECK(static_cast<int>(Couleur::VERT) == 1);
    CHECK(static_cast<int>(Couleur::BLEU) == 2);
    CHECK(static_cast<int>(Couleur::JAUNE) == 3);
    CHECK(static_cast<int>(Couleur::NOIR) == 4);
}
