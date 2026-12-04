// Validation d'une position posée (Atelier) : pourquoi elle est refusée, et la case en cause s'il y en a une.
#include <doctest/doctest.h>

#include <rr/donnees/validation.hpp>

#include <utility>
#include <vector>
#include <variant>

using namespace rr::donnees;

namespace {

PositionPosee posee(const Position& p)
{
    auto r = poser(p);
    REQUIRE(std::holds_alternative<PositionPosee>(r));
    return std::get<PositionPosee>(std::move(r));
}

PositionPosee position1999(std::vector<Coordonnees> pions)
{
    return posee(Position{Edition::E1999, {"1A", "2B", "3A", "4B"}, std::move(pions), Symbole{Couleur::BLEU, Forme::TRIANGLE}});
}

// Les cases des pions de la position, celui de cette couleur déplacé.
std::vector<Coordonnees> deplace(std::vector<Coordonnees> pions, Couleur c, Coordonnees ou)
{
    for (std::size_t i = 0; i < pions.size(); ++i)
        if (COULEURS_PIONS[i] == c)
            pions[i] = ou;
    return pions;
}

} // namespace

TEST_CASE("une position correcte n'a pas de refus ; un pion peut être posé sur une cible")
{
    CHECK_FALSE(validerPosition(position1999({{4, 1}, {12, 3}, {0, 15}, {9, 9}})).has_value());
    PositionPosee p = position1999({{4, 1}, {12, 3}, {0, 15}, {9, 9}});
    const CiblePlacee c = p.plateau.getCibles()[0];
    p.pions = deplace(p.pions, Couleur::ROUGE, {c.x, c.y});
    CHECK_FALSE(validerPosition(p).has_value());
}

TEST_CASE("un pion dans le bloc central est refusé, avec sa case")
{
    const auto refus = validerPosition(position1999({{4, 1}, {8, 7}, {0, 15}, {9, 9}}));
    REQUIRE(refus.has_value());
    CHECK(refus->code == CodeRefusPosition::PION_DANS_BLOC_CENTRAL);
    CHECK(refus->caseEnCause == Coordonnees{8, 7});
}

TEST_CASE("un pion hors du plateau est refusé, avec sa case")
{
    const auto refus = validerPosition(position1999({{4, 1}, {16, 3}, {0, 15}, {9, 9}}));
    REQUIRE(refus.has_value());
    CHECK(refus->code == CodeRefusPosition::PION_HORS_PLATEAU);
    CHECK(refus->caseEnCause == Coordonnees{16, 3});
}

TEST_CASE("deux pions sur la même case sont refusés, avec cette case")
{
    const auto refus = validerPosition(position1999({{4, 1}, {12, 3}, {4, 1}, {9, 9}}));
    REQUIRE(refus.has_value());
    CHECK(refus->code == CodeRefusPosition::PIONS_SUPERPOSES);
    CHECK(refus->caseEnCause == Coordonnees{4, 1});
}

TEST_CASE("2013 : un pion sur une case à barrière diagonale est refusé (aucun arrêt possible dessus)")
{
    // 1D porte une barrière en (4,1), place 0 : elle reste en (4,1)
    PositionPosee p = posee(Position{Edition::E2013, {"1D", "2A", "3A", "4A"},
                                     {{0, 0}, {12, 3}, {0, 15}, {9, 9}, {5, 5}},
                                     Symbole{Couleur::MULTICOLORE, Forme::VORTEX}});
    REQUIRE(p.plateau.getCase(4, 1).getDiagonale().has_value());
    CHECK_FALSE(validerPosition(p).has_value());
    p.pions = deplace(p.pions, Couleur::NOIR, {4, 1});
    const auto refus = validerPosition(p);
    REQUIRE(refus.has_value());
    CHECK(refus->code == CodeRefusPosition::PION_SUR_BARRIERE);
    CHECK(refus->caseEnCause == Coordonnees{4, 1});
}

TEST_CASE("le nombre de pions doit être celui de l'édition ; la cible doit être sur le plateau")
{
    PositionPosee p = position1999({{4, 1}, {12, 3}, {0, 15}, {9, 9}});
    p.pions.push_back({5, 5});
    auto refus = validerPosition(p);
    REQUIRE(refus.has_value());
    CHECK(refus->code == CodeRefusPosition::NOMBRE_DE_PIONS);
    CHECK_FALSE(refus->caseEnCause.has_value());

    p = position1999({{4, 1}, {12, 3}, {0, 15}, {9, 9}});
    p.cible = CiblePlacee{2, 2, Cible(Couleur::BLEU, Forme::TRIANGLE, false)}; // pas sur ce plateau à cette case
    refus = validerPosition(p);
    REQUIRE(refus.has_value());
    CHECK(refus->code == CodeRefusPosition::CIBLE_ABSENTE);
}

namespace {

using Barriere = std::pair<Coordonnees, Diagonale>;

// Plateau libre (Atelier) : les cibles et barrières données, sans mur intérieur. La première cible est celle du tour.
PositionPosee libre(std::initializer_list<CiblePlacee> cibles, std::initializer_list<Barriere> barrieres = {})
{
    Plateaux p;
    for (const CiblePlacee& c : cibles)
        p.placerCible(c.x, c.y, c.cible);
    for (const auto& [ou, d] : barrieres)
        p.ajouterDiagonale(ou.x, ou.y, d);
    const Edition e = barrieres.size() ? Edition::E2013 : Edition::E1999;
    std::vector<Coordonnees> pions{{0, 0}, {1, 0}, {2, 0}, {3, 0}};
    if (e == Edition::E2013)
        pions.push_back({4, 0});
    return PositionPosee{Regles::pourEdition(e), {}, p, pions, *cibles.begin()};
}

const CiblePlacee ROUGE_5_5{5, 5, Cible(Couleur::ROUGE, Forme::CERCLE, false)};
const Diagonale BARRIERE{Pente::MONTANTE, Couleur::BLEU};

CiblePlacee vortexEn(int x, int y)
{
    return CiblePlacee{x, y, Cible::vortex(false)};
}

void refuse(const PositionPosee& p, CodeRefusPosition code, Coordonnees c)
{
    const auto refus = validerPosition(p);
    REQUIRE(refus.has_value());
    CHECK(refus->code == code);
    CHECK(refus->caseEnCause == c);
}

} // namespace

TEST_CASE("plateau libre (Atelier) : cibles et barrières déplacées à la main")
{
    CHECK_FALSE(validerPosition(libre({ROUGE_5_5, vortexEn(9, 4)}, {{{10, 10}, BARRIERE}})).has_value());

    refuse(libre({ROUGE_5_5, vortexEn(8, 7)}), CodeRefusPosition::CIBLE_DANS_BLOC_CENTRAL, {8, 7});
    refuse(libre({ROUGE_5_5}, {{{5, 5}, BARRIERE}}), CodeRefusPosition::CIBLE_SUR_BARRIERE, {5, 5});
    refuse(libre({ROUGE_5_5}, {{{7, 8}, BARRIERE}}), CodeRefusPosition::BARRIERE_DANS_BLOC_CENTRAL, {7, 8});
}
