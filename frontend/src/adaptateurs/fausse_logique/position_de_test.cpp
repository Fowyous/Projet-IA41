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

// Produites par une recherche en largeur jetable, hors du dépôt, le 24/11/2026 ; « explorees » est la
// taille de chaque couche (la dernière s'arrête à la solution). Vérifiées par tst_port_solveur.
const std::vector<RechercheEnregistree>& recherchesDeTest()
{
    using enum Couleur;
    using enum Direction;
    static const std::vector<RechercheEnregistree> recherches = [] {
        const EtatPartie p1 = positionDeTest();
        const auto pile = pileDeTest();
        auto position = [&](std::vector<Robot> robots, int cible) { return EtatPartie{p1.plateau, robots, pile[cible]}; };
        auto marches = [](std::vector<std::int64_t> tailles) {
            std::vector<Marche> m;
            for (std::size_t i = 0; i < tailles.size(); ++i)
                m.push_back({static_cast<int>(i + 1), tailles[i], i + 1 < tailles.size()});
            return m;
        };
        return std::vector<RechercheEnregistree>{
            {p1, {{{Rouge, Est}, {Rouge, Sud}, {Rouge, Ouest}}, true}, marches({16, 122, 107})},
            {position({{Rouge, {3, 5}}, {Vert, {5, 10}}, {Bleu, {12, 3}}, {Jaune, {13, 13}}}, 1),
             {{{Jaune, Ouest}, {Jaune, Nord}, {Jaune, Est}}, true},
             marches({14, 94, 410})},
            {position({{Rouge, {3, 5}}, {Vert, {5, 10}}, {Bleu, {12, 3}}, {Jaune, {12, 6}}}, 2),
             {{{Vert, Ouest}, {Vert, Sud}, {Vert, Est}, {Vert, Nord}, {Bleu, Nord}, {Vert, Est}, {Vert, Sud}}, true},
             marches({12, 75, 329, 1140, 3354, 8838, 19209})},
            {position({{Rouge, {3, 5}}, {Vert, {11, 12}}, {Bleu, {12, 0}}, {Jaune, {12, 6}}}, 3),
             {{{Vert, Nord}, {Vert, Ouest}, {Vert, Sud}, {Jaune, Ouest}, {Bleu, Sud}, {Bleu, Ouest}, {Bleu, Nord}}, true},
             marches({9, 46, 185, 633, 1970, 5660, 8898})},
        };
    }();
    return recherches;
}

} // namespace rr
