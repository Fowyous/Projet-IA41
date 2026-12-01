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
        // Plateau complet de la doublure (décision 38) : coins de murs des 13 autres cibles, posés par un
        // script jetable hors du dépôt (24/11/2026) sans changer les solutions enregistrées ni leur longueur.
        {6, 3, Ouest},  {6, 3, Nord},  {1, 9, Est},    {1, 9, Sud},   {1, 2, Ouest},  {1, 2, Nord},
        {4, 2, Ouest},  {4, 2, Nord},  {5, 7, Est},    {5, 7, Sud},   {9, 14, Est},   {9, 14, Sud},
        {8, 11, Ouest}, {8, 11, Nord}, {13, 9, Sud},   {13, 9, Ouest}, {14, 13, Ouest}, {14, 13, Nord},
        {12, 14, Sud},  {12, 14, Ouest}, {13, 4, Sud}, {13, 4, Ouest},
    };
    for (const auto& m : interieurs)
        poserMur(p, m.colonne, m.ligne, m.cote);
    p.cibles = ciblesDeTest();

    return EtatPartie{
        p,
        {{Couleur::Rouge, {2, 1}}, {Couleur::Vert, {5, 10}}, {Couleur::Bleu, {12, 3}}, {Couleur::Jaune, {13, 13}}},
        {Couleur::Rouge, Forme::Carre, {3, 5}},
    };
}

std::vector<Cible> pileDeTest()
{
    const auto toutes = ciblesDeTest();
    return {toutes.begin(), toutes.begin() + 4}; // celles que le faux solveur sait jouer
}

std::vector<Cible> ciblesDeTest()
{
    using enum Couleur;
    using enum Forme;
    return {{Rouge, Carre, {3, 5}},     {Jaune, Triangle, {12, 6}}, {Vert, Cercle, {11, 12}},
            {Bleu, Hexagone, {9, 3}},   {Rouge, Cercle, {5, 11}},   {Vert, Triangle, {2, 13}},
            {Bleu, Carre, {6, 3}},      {Jaune, Hexagone, {1, 9}},  {Noir, Vortex, {1, 2}},
            {Rouge, Triangle, {4, 2}},  {Vert, Carre, {5, 7}},      {Bleu, Cercle, {9, 14}},
            {Jaune, Cercle, {8, 11}},   {Rouge, Hexagone, {13, 9}}, {Vert, Hexagone, {14, 13}},
            {Bleu, Triangle, {12, 14}}, {Jaune, Carre, {13, 4}}};
}

EtatPartie positionDeTest2013()
{
    using enum Couleur;
    EtatPartie p = positionDeTest();
    p.plateau.diagonales = {{{3, 9}, Rouge, true}, {{10, 4}, Vert, false}, {{6, 13}, Bleu, true}, {{13, 11}, Jaune, false}};
    p.robots.push_back({Noir, {14, 1}});
    return p;
}

// Produites par une recherche en largeur jetable, hors du dépôt, le 24/11/2026 (recalculées sur le plateau
// complet de la tranche 4 : mêmes solutions, tailles de couches mises à jour) ; « explorees » est la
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
            {p1, {{{Rouge, Est}, {Rouge, Sud}, {Rouge, Ouest}}, true}, marches({15, 110, 95})},
            {position({{Rouge, {3, 5}}, {Vert, {5, 10}}, {Bleu, {12, 3}}, {Jaune, {13, 13}}}, 1),
             {{{Jaune, Ouest}, {Jaune, Nord}, {Jaune, Est}}, true},
             marches({13, 84, 366})},
            {position({{Rouge, {3, 5}}, {Vert, {5, 10}}, {Bleu, {12, 3}}, {Jaune, {12, 6}}}, 2),
             {{{Vert, Ouest}, {Vert, Sud}, {Vert, Est}, {Vert, Nord}, {Bleu, Nord}, {Vert, Est}, {Vert, Sud}}, true},
             marches({12, 74, 317, 1071, 3096, 8068, 17445})},
            {position({{Rouge, {3, 5}}, {Vert, {11, 12}}, {Bleu, {12, 0}}, {Jaune, {12, 6}}}, 3),
             {{{Vert, Nord}, {Vert, Ouest}, {Vert, Sud}, {Jaune, Ouest}, {Bleu, Sud}, {Bleu, Ouest}, {Bleu, Nord}}, true},
             marches({9, 46, 185, 632, 1964, 5686, 8880})},
        };
    }();
    return recherches;
}

} // namespace rr
