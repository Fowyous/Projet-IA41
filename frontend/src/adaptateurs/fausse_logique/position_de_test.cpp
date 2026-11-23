#include "adaptateurs/fausse_logique/position_de_test.hpp"

namespace rr {

namespace {

// Pose un mur sur le côté de la case et sur le côté opposé de la case voisine.
void poserMur(Plateau& p, int colonne, int ligne, Direction cote)
{
    static constexpr int dc[] = {0, 1, 0, -1};
    static constexpr int dl[] = {-1, 0, 1, 0};
    static constexpr std::uint8_t bit[] = {mur::Nord, mur::Est, mur::Sud, mur::Ouest};
    const int i = static_cast<int>(cote);
    const int oppose = (i + 2) % 4;
    p.murs[ligne * 16 + colonne] |= bit[i];
    const int c = colonne + dc[i], l = ligne + dl[i];
    if (c >= 0 && c < 16 && l >= 0 && l < 16)
        p.murs[l * 16 + c] |= bit[oppose];
}

} // namespace

EtatPartie positionDeTest()
{
    using enum Direction;
    Plateau p;
    for (int k = 0; k < 16; ++k) {
        poserMur(p, k, 0, Nord);
        poserMur(p, k, 15, Sud);
        poserMur(p, 0, k, Ouest);
        poserMur(p, 15, k, Est);
    }
    for (int k = 7; k <= 8; ++k) { // pourtour du bloc central
        poserMur(p, k, 7, Nord);
        poserMur(p, k, 8, Sud);
        poserMur(p, 7, k, Ouest);
        poserMur(p, 8, k, Est);
    }
    struct Interieur { int colonne, ligne; Direction cote; };
    static constexpr Interieur interieurs[] = {
        {9, 3, Est},  {9, 3, Nord},  {3, 5, Sud},   {3, 5, Ouest}, {12, 6, Est}, {12, 6, Sud},
        {5, 11, Sud}, {5, 11, Est},  {11, 12, Ouest}, {11, 12, Sud}, {6, 0, Est}, {10, 15, Est},
        {0, 9, Sud},  {15, 5, Sud},  {2, 13, Nord}, {2, 13, Est},
    };
    for (const auto& m : interieurs)
        poserMur(p, m.colonne, m.ligne, m.cote);

    return EtatPartie{
        p,
        {{Couleur::Rouge, {2, 1}}, {Couleur::Vert, {5, 10}}, {Couleur::Bleu, {12, 3}}, {Couleur::Jaune, {13, 13}}},
        {Couleur::Rouge, Forme::Carre, {3, 5}},
    };
}

std::vector<Cible> pileDeTest()
{
    return {{Couleur::Rouge, Forme::Carre, {3, 5}},
            {Couleur::Jaune, Forme::Triangle, {12, 6}},
            {Couleur::Vert, Forme::Cercle, {11, 12}},
            {Couleur::Bleu, Forme::Hexagone, {9, 3}}};
}

} // namespace rr
