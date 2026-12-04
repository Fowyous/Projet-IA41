// Plateaux : glissade d'un pion, murs, bloc central, barrières diagonales de 2013 (livrets 1999 et 2013).

#include <doctest/doctest.h>

#include "Plateaux.h"

#include <algorithm>
#include <array>
#include <vector>

namespace {

const Pion ROUGE(Couleur::ROUGE);
const Pion VERT(Couleur::VERT);
const Diagonale MONTANTE_BLEUE{Pente::MONTANTE, Couleur::BLEU};      // « / »
const Diagonale DESCENDANTE_BLEUE{Pente::DESCENDANTE, Couleur::BLEU}; // « \ »

// Pose le rouge en (rx, ry), le vert en (vx, vy) ; bleu et jaune dans un coin, loin des trajets testés.
void poser(Plateaux& p, int rx, int ry, int vx = 14, int vy = 14)
{
    REQUIRE(p.placerPion(rx, ry, ROUGE));
    REQUIRE(p.placerPion(vx, vy, VERT));
    REQUIRE(p.placerPion(13, 13, Pion(Couleur::BLEU)));
    REQUIRE(p.placerPion(14, 13, Pion(Couleur::JAUNE)));
}

// Case d'arrivée du pion s'il partait dans cette direction (sa case actuelle si le coup est nul).
std::array<int, 2> arrivee(const Plateaux& p, const Pion& pion, Directions d)
{
    const std::vector<Segment> s = p.trajet(pion, d);
    if (s.empty()) {
        const Case* c = p.trouverPion(pion.getCouleur());
        return {c->getX(), c->getY()};
    }
    return {s.back().arriveeX, s.back().arriveeY};
}

using XY = std::array<int, 2>;

} // namespace

TEST_CASE("sans obstacle, le pion glisse jusqu'au bord du plateau")
{
    Plateaux p;
    poser(p, 3, 5);
    CHECK(arrivee(p, ROUGE, NORD) == XY{3, 0});
    CHECK(arrivee(p, ROUGE, SUD) == XY{3, 15});
    CHECK(arrivee(p, ROUGE, EST) == XY{15, 5});
    CHECK(arrivee(p, ROUGE, OUEST) == XY{0, 5});
}

TEST_CASE("un mur arrête le pion sur la case devant le mur ; un seul appel le pose des deux côtés")
{
    Plateaux p;
    p.ajouterMur(3, 5, EST);
    p.ajouterMur(3, 9, SUD);
    p.ajouterMur(0, 5, EST); // vu de (1,5), c'est un mur OUEST
    poser(p, 3, 5);
    CHECK(p.getCase(4, 5).aMur(OUEST));
    CHECK(arrivee(p, ROUGE, EST) == XY{3, 5}); // déplacement nul
    CHECK(p.trajet(ROUGE, EST).empty());
    CHECK(arrivee(p, ROUGE, SUD) == XY{3, 9});
    CHECK(arrivee(p, ROUGE, OUEST) == XY{1, 5});
}

TEST_CASE("un autre pion arrête le pion juste avant lui ; il traverse les cibles")
{
    Plateaux p;
    p.placerCible(3, 7, Cible(Couleur::ROUGE, Forme::CERCLE));
    poser(p, 3, 5, 3, 10);
    CHECK(arrivee(p, ROUGE, SUD) == XY{3, 9});
    CHECK(arrivee(p, VERT, NORD) == XY{3, 6});
}

TEST_CASE("le bloc central est fermé : il arrête le pion dans les 4 directions et refuse les pions")
{
    for (const auto& [x, y, d, ax, ay] : {std::array{7, 0, int{SUD}, 7, 6}, std::array{8, 15, int{NORD}, 8, 9},
                                          std::array{0, 7, int{EST}, 6, 7}, std::array{15, 8, int{OUEST}, 9, 8}}) {
        Plateaux p;
        REQUIRE(p.placerPion(x, y, ROUGE));
        CHECK(arrivee(p, ROUGE, static_cast<Directions>(d)) == XY{ax, ay});
    }
    Plateaux p;
    CHECK_FALSE(p.placerPion(7, 8, ROUGE));
    CHECK(p.getCase(7, 7).getMurs() == 0b1111);
}

TEST_CASE("les murs d'une case se lisent en 4 bits : NORD=1, EST=2, SUD=4, OUEST=8")
{
    Plateaux p;
    CHECK(p.getCase(0, 0).getMurs() == (1 | 8));
    CHECK(p.getCase(15, 15).getMurs() == (2 | 4));
    p.ajouterMur(4, 4, SUD);
    CHECK(p.getCase(4, 4).getMurs() == 4);
    CHECK(p.getCase(4, 5).getMurs() == 1);
}

TEST_CASE("deplacer bouge seulement le pion demandé ; false si le coup est nul ou le pion absent")
{
    Plateaux p;
    poser(p, 3, 5, 3, 10);
    CHECK(p.deplacer(ROUGE, SUD));
    CHECK(p.getCase(3, 9).getPion() == ROUGE);
    CHECK_FALSE(p.getCase(3, 5).contientPion());
    CHECK(p.getCase(3, 10).getPion() == VERT);
    CHECK_FALSE(p.deplacer(ROUGE, SUD)); // collé au vert
    CHECK_FALSE(p.deplacer(Pion(Couleur::NOIR), NORD));
}

TEST_CASE("placerPion refuse une case occupée, une couleur déjà posée et une case à barrière")
{
    Plateaux p;
    p.ajouterDiagonale(2, 2, MONTANTE_BLEUE);
    CHECK(p.placerPion(1, 1, ROUGE));
    CHECK_FALSE(p.placerPion(1, 1, VERT));
    CHECK_FALSE(p.placerPion(5, 5, ROUGE));
    CHECK_FALSE(p.placerPion(2, 2, VERT));
    CHECK(p.retirerPion(Couleur::ROUGE));
    CHECK_FALSE(p.retirerPion(Couleur::ROUGE));
    CHECK(p.placerPion(5, 5, ROUGE));
    CHECK(p.getPions() == std::vector<Pion>{ROUGE});
}

TEST_CASE("getCibles rend les cibles ligne par ligne")
{
    Plateaux p;
    p.placerCible(9, 2, Cible::vortex(false));
    p.placerCible(4, 2, Cible(Couleur::BLEU, Forme::CARRE, false));
    p.placerCible(1, 6, Cible(Couleur::VERT, Forme::HEXAGONE, false));
    const std::vector<CiblePlacee> c = p.getCibles();
    REQUIRE(c.size() == 3);
    CHECK(c[0].x == 4);
    CHECK(c[1].cible.estVortex());
    CHECK(c[2].y == 6);
    p.retirerCible(9, 2);
    CHECK(p.getCibles().size() == 2);
}

TEST_CASE("destinationsPossibles : une arrivée par direction non nulle")
{
    Plateaux p;
    poser(p, 3, 5);
    const std::vector<Destination> d = p.destinationsPossibles(ROUGE, 3, 5);
    CHECK(d == std::vector<Destination>{{NORD, 3, 0}, {SUD, 3, 15}, {OUEST, 0, 5}, {EST, 15, 5}});
    CHECK(p.destinationsPossibles(ROUGE, 0, 5).size() == 3); // contre le bord
}

TEST_CASE("le pion de la couleur de la barrière la traverse tout droit")
{
    Plateaux p;
    p.ajouterDiagonale(3, 3, Diagonale{Pente::MONTANTE, Couleur::ROUGE});
    poser(p, 3, 5);
    CHECK(p.trajet(ROUGE, NORD) == std::vector<Segment>{{3, 5, 3, 0, NORD}});
}

TEST_CASE("un autre pion tourne d'un quart de tour, dans le sens fixé par la pente")
{
    struct Cas {
        Diagonale diagonale;
        int x, y;
        Directions direction;
        XY attendue;
    };
    const std::array<Cas, 8> cas{{
        {MONTANTE_BLEUE, 4, 10, NORD, {15, 4}},    // « / » : NORD → EST
        {MONTANTE_BLEUE, 1, 4, EST, {4, 0}},       //         EST → NORD
        {MONTANTE_BLEUE, 4, 1, SUD, {0, 4}},       //         SUD → OUEST
        {MONTANTE_BLEUE, 6, 4, OUEST, {4, 15}},    //         OUEST → SUD
        {DESCENDANTE_BLEUE, 4, 10, NORD, {0, 4}},  // « \ » : NORD → OUEST
        {DESCENDANTE_BLEUE, 6, 4, OUEST, {4, 0}},  //         OUEST → NORD
        {DESCENDANTE_BLEUE, 4, 1, SUD, {15, 4}},   //         SUD → EST
        {DESCENDANTE_BLEUE, 1, 4, EST, {4, 15}},   //         EST → SUD
    }};
    for (const Cas& k : cas) {
        CAPTURE(k.x);
        CAPTURE(k.y);
        Plateaux p;
        p.ajouterDiagonale(4, 4, k.diagonale);
        poser(p, k.x, k.y);
        CHECK(arrivee(p, ROUGE, k.direction) == k.attendue);
    }
}

TEST_CASE("le trajet d'un coup dévié est fait de ses segments ; deplacer suit le trajet")
{
    Plateaux p;
    p.ajouterDiagonale(3, 3, MONTANTE_BLEUE); // NORD → EST
    p.ajouterDiagonale(6, 3, MONTANTE_BLEUE); // EST → NORD
    poser(p, 3, 5);
    CHECK(p.trajet(ROUGE, NORD) == std::vector<Segment>{{3, 5, 3, 3, NORD}, {3, 3, 6, 3, EST}, {6, 3, 6, 0, NORD}});
    CHECK(p.deplacer(ROUGE, NORD));
    CHECK(p.getCase(6, 0).getPion() == ROUGE);
}

TEST_CASE("un coup qui finirait sur une case à barrière est nul (livret 2013)")
{
    SUBCASE("dévié contre un mur juste après la barrière")
    {
        Plateaux p;
        p.ajouterDiagonale(3, 3, MONTANTE_BLEUE);
        p.ajouterMur(3, 3, EST);
        poser(p, 3, 5);
        CHECK(p.trajet(ROUGE, NORD).empty());
        CHECK_FALSE(p.deplacer(ROUGE, NORD));
    }
    SUBCASE("dévié contre un pion juste après la barrière")
    {
        Plateaux p;
        p.ajouterDiagonale(3, 3, MONTANTE_BLEUE);
        poser(p, 3, 5, 4, 3);
        CHECK(p.trajet(ROUGE, NORD).empty());
    }
    SUBCASE("le pion de sa couleur arrêté sur sa propre barrière")
    {
        Plateaux p;
        p.ajouterDiagonale(3, 0, Diagonale{Pente::MONTANTE, Couleur::ROUGE});
        poser(p, 3, 5);
        CHECK(p.trajet(ROUGE, NORD).empty());
    }
}

TEST_CASE("la case de départ du pion ne l'arrête pas quand son trajet dévié y repasse")
{
    Plateaux p;
    p.ajouterDiagonale(3, 2, DESCENDANTE_BLEUE);
    p.ajouterDiagonale(1, 2, MONTANTE_BLEUE);
    p.ajouterDiagonale(1, 5, DESCENDANTE_BLEUE);
    poser(p, 3, 5, 6, 5);
    CHECK(arrivee(p, ROUGE, NORD) == XY{5, 5});
}

TEST_CASE("un trajet qui tourne en rond entre barrières est nul au lieu de boucler sans fin")
{
    Plateaux p;
    p.ajouterDiagonale(6, 5, MONTANTE_BLEUE);
    p.ajouterDiagonale(6, 2, DESCENDANTE_BLEUE);
    p.ajouterDiagonale(1, 2, MONTANTE_BLEUE);
    p.ajouterDiagonale(1, 5, DESCENDANTE_BLEUE);
    poser(p, 3, 5);
    CHECK(p.trajet(ROUGE, EST).empty());
}

TEST_CASE("deux plateaux sont égaux s'ils ont les mêmes murs, cibles, barrières et pions")
{
    Plateaux a;
    Plateaux b;
    CHECK(a == b);
    a.ajouterMur(2, 2, NORD);
    CHECK_FALSE(a == b);
    b.ajouterMur(2, 1, SUD); // le même mur, posé de l'autre côté
    CHECK(a == b);
}
