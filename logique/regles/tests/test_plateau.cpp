// Plateau : murs, bloc central, bords, cibles, diagonales (porté de l'ancien moteur, test_plateau.cpp).
#include <doctest/doctest.h>

#include <rr/regles/plateau.hpp>

using namespace rr::regles;

namespace {
constexpr Directions toutes[] = {Directions::NORD, Directions::EST, Directions::SUD, Directions::OUEST};
}

TEST_CASE("un mur posé est vu des deux côtés (un seul appel, comme dans le code de l'équipe)")
{
    ConstructeurPlateau c;
    c.ajouterMur(Case{3, 5}, Directions::EST);
    c.ajouterMur(Case{6, 9}, Directions::NORD);
    const Plateau p = c.construire();

    CHECK(p.aMur(Case{3, 5}, Directions::EST));
    CHECK(p.aMur(Case{4, 5}, Directions::OUEST));
    CHECK(p.aMur(Case{6, 9}, Directions::NORD));
    CHECK(p.aMur(Case{6, 8}, Directions::SUD));

    // seulement ces côtés-là
    CHECK_FALSE(p.aMur(Case{3, 5}, Directions::NORD));
    CHECK_FALSE(p.aMur(Case{4, 5}, Directions::EST));
    CHECK_FALSE(p.aMur(Case{6, 9}, Directions::SUD));
}

TEST_CASE("les murs d'une case se lisent en 4 bits : N=1, E=2, S=4, O=8 (format du frontend)")
{
    ConstructeurPlateau c;
    c.ajouterMur(Case{3, 5}, Directions::EST).ajouterMur(Case{3, 5}, Directions::SUD);
    const Plateau p = c.construire();
    CHECK(p.murs(Case{3, 5}) == 2 + 4);
    CHECK(p.murs(Case{4, 5}) == 8);
    CHECK(p.murs(Case{0, 0}) == 1 + 8);
    CHECK(p.murs(Case{2, 2}) == 0);
}

TEST_CASE("le bloc central est formé d'exactement 4 cases : (7,7), (8,7), (7,8), (8,8)")
{
    CHECK(Plateau::estBlocCentral(Case{7, 7}));
    CHECK(Plateau::estBlocCentral(Case{8, 7}));
    CHECK(Plateau::estBlocCentral(Case{7, 8}));
    CHECK(Plateau::estBlocCentral(Case{8, 8}));

    int nombre = 0;
    for (int i = 0; i < Case::TAILLE * Case::TAILLE; ++i)
        nombre += Plateau::estBlocCentral(Case::depuisIndex(i)) ? 1 : 0;
    CHECK(nombre == 4);
}

TEST_CASE("le bloc central est fermé sur ses 8 côtés, vu des cases voisines")
{
    const Plateau p = ConstructeurPlateau{}.construire();

    CHECK(p.aMur(Case{7, 6}, Directions::SUD));
    CHECK(p.aMur(Case{8, 6}, Directions::SUD));
    CHECK(p.aMur(Case{7, 9}, Directions::NORD));
    CHECK(p.aMur(Case{8, 9}, Directions::NORD));
    CHECK(p.aMur(Case{6, 7}, Directions::EST));
    CHECK(p.aMur(Case{6, 8}, Directions::EST));
    CHECK(p.aMur(Case{9, 7}, Directions::OUEST));
    CHECK(p.aMur(Case{9, 8}, Directions::OUEST));
}

TEST_CASE("les bords du plateau ont toujours un mur vers l'extérieur")
{
    const Plateau p = ConstructeurPlateau{}.construire();

    CHECK(p.aMur(Case{0, 4}, Directions::OUEST));
    CHECK(p.aMur(Case{15, 4}, Directions::EST));
    CHECK(p.aMur(Case{4, 0}, Directions::NORD));
    CHECK(p.aMur(Case{4, 15}, Directions::SUD));
    CHECK(p.aMur(Case{0, 0}, Directions::NORD));
    CHECK(p.aMur(Case{0, 0}, Directions::OUEST));

    for (Directions d : toutes)
        CHECK_FALSE(p.aMur(Case{3, 3}, d)); // une case intérieure ordinaire n'a aucun mur
}

TEST_CASE("poser deux fois le même mur, ou un mur du bord, ne change rien")
{
    ConstructeurPlateau c;
    c.ajouterMur(Case{3, 5}, Directions::EST).ajouterMur(Case{4, 5}, Directions::OUEST);
    c.ajouterMur(Case{0, 3}, Directions::OUEST); // bord : pas de voisine, pas d'erreur
    const Plateau p = c.construire();
    CHECK(p.murs(Case{3, 5}) == 2);
    CHECK(p.murs(Case{4, 5}) == 8);
    CHECK(p.murs(Case{0, 3}) == 8);
}

TEST_CASE("le plateau rend les cibles ajoutées, dans l'ordre d'ajout, et la cible d'une case")
{
    CHECK(ConstructeurPlateau{}.construire().cibles().empty());

    const Cible rouge = Cible::coloree(Couleur::ROUGE, Forme::CERCLE, Case{1, 2});
    const Cible vortex = Cible::vortex(Case{12, 9});
    ConstructeurPlateau c;
    c.ajouterCible(rouge).ajouterCible(vortex);
    const Plateau p = c.construire();

    REQUIRE(p.cibles().size() == 2);
    CHECK(p.cibles()[0] == rouge);
    CHECK(p.cibles()[1] == vortex);
    CHECK(p.cibleEn(Case{12, 9}) == vortex);
    CHECK_FALSE(p.cibleEn(Case{12, 8}).has_value());
}

TEST_CASE("une diagonale posée est rendue par sa case et compte dans l'égalité de deux plateaux")
{
    const Diagonale d{Pente::DESCENDANTE, Couleur::BLEU};
    ConstructeurPlateau c;
    const Plateau sans = c.construire();
    c.ajouterDiagonale(Case{4, 1}, d);
    const Plateau avec = c.construire();

    CHECK(avec.diagonale(Case{4, 1}) == d);
    CHECK_FALSE(avec.diagonale(Case{5, 1}).has_value());
    CHECK_FALSE(sans.diagonale(Case{4, 1}).has_value());
    CHECK_FALSE(avec == sans);
}
