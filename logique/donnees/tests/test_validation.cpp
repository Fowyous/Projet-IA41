// Validation d'une position posée (Atelier) : pourquoi elle est refusée, et la case en cause s'il y en a une.
#include <doctest/doctest.h>

#include <rr/donnees/validation.hpp>

#include <array>
#include <variant>

using namespace rr::donnees;
using namespace rr::regles;

namespace {

PositionPosee posee(const Position& p)
{
    auto r = poser(p);
    REQUIRE(std::holds_alternative<PositionPosee>(r));
    return std::get<PositionPosee>(std::move(r));
}

PositionPosee position1999(std::array<Case, 4> pions)
{
    return posee(Position{Edition::E1999, {"1A", "2B", "3A", "4B"}, Etat{pions}, Symbole{Couleur::BLEU, Forme::TRIANGLE}});
}

} // namespace

TEST_CASE("une position correcte n'a pas de refus ; un pion peut être posé sur une cible")
{
    CHECK_FALSE(validerPosition(position1999({Case{4, 1}, Case{12, 3}, Case{0, 15}, Case{9, 9}})).has_value());
    PositionPosee p = position1999({Case{4, 1}, Case{12, 3}, Case{0, 15}, Case{9, 9}});
    p.pions = p.pions.deplace(Couleur::ROUGE, p.plateau.cibles()[0].position());
    CHECK_FALSE(validerPosition(p).has_value());
}

TEST_CASE("un pion dans le bloc central est refusé, avec sa case")
{
    const auto refus = validerPosition(position1999({Case{4, 1}, Case{8, 7}, Case{0, 15}, Case{9, 9}}));
    REQUIRE(refus.has_value());
    CHECK(refus->code == CodeRefusPosition::PION_DANS_BLOC_CENTRAL);
    CHECK(refus->caseEnCause == Case{8, 7});
}

TEST_CASE("deux pions sur la même case sont refusés, avec cette case")
{
    const auto refus = validerPosition(position1999({Case{4, 1}, Case{12, 3}, Case{4, 1}, Case{9, 9}}));
    REQUIRE(refus.has_value());
    CHECK(refus->code == CodeRefusPosition::PIONS_SUPERPOSES);
    CHECK(refus->caseEnCause == Case{4, 1});
}

TEST_CASE("2013 : un pion sur une case à barrière diagonale est refusé (aucun arrêt possible dessus)")
{
    // 1D porte une barrière en (4,1), place 0 : elle reste en (4,1)
    PositionPosee p = posee(Position{Edition::E2013, {"1D", "2A", "3A", "4A"},
                                     Etat{std::array{Case{0, 0}, Case{12, 3}, Case{0, 15}, Case{9, 9}, Case{5, 5}}},
                                     Symbole{std::nullopt, Forme::VORTEX}});
    REQUIRE(p.plateau.diagonale(Case{4, 1}).has_value());
    CHECK_FALSE(validerPosition(p).has_value());
    p.pions = p.pions.deplace(Couleur::NOIR, Case{4, 1});
    const auto refus = validerPosition(p);
    REQUIRE(refus.has_value());
    CHECK(refus->code == CodeRefusPosition::PION_SUR_BARRIERE);
    CHECK(refus->caseEnCause == Case{4, 1});
}

TEST_CASE("le nombre de pions doit être celui de l'édition ; la cible doit être sur le plateau")
{
    PositionPosee p = position1999({Case{4, 1}, Case{12, 3}, Case{0, 15}, Case{9, 9}});
    p.pions = Etat{std::array{Case{4, 1}, Case{12, 3}, Case{0, 15}, Case{9, 9}, Case{5, 5}}};
    auto refus = validerPosition(p);
    REQUIRE(refus.has_value());
    CHECK(refus->code == CodeRefusPosition::NOMBRE_DE_PIONS);
    CHECK_FALSE(refus->caseEnCause.has_value());

    p = position1999({Case{4, 1}, Case{12, 3}, Case{0, 15}, Case{9, 9}});
    p.cible = Cible::coloree(Couleur::BLEU, Forme::TRIANGLE, Case{2, 2}); // pas sur ce plateau à cette case
    refus = validerPosition(p);
    REQUIRE(refus.has_value());
    CHECK(refus->code == CodeRefusPosition::CIBLE_ABSENTE);
}

namespace {

// Plateau libre (Atelier) : les cibles et barrières données, sans mur intérieur.
PositionPosee libre(std::initializer_list<Cible> cibles, std::initializer_list<std::pair<Case, Diagonale>> barrieres = {})
{
    ConstructeurPlateau c;
    for (const Cible& x : cibles)
        c.ajouterCible(x);
    for (const auto& [position, d] : barrieres)
        c.ajouterDiagonale(position, d);
    const Edition e = barrieres.size() ? Edition::E2013 : Edition::E1999;
    const Etat pions = e == Edition::E2013 ? Etat{std::array{Case{0, 0}, Case{1, 0}, Case{2, 0}, Case{3, 0}, Case{4, 0}}}
                                           : Etat{std::array{Case{0, 0}, Case{1, 0}, Case{2, 0}, Case{3, 0}}};
    return PositionPosee{Regles::pourEdition(e), {}, c.construire(), pions, *cibles.begin()};
}

const Cible ROUGE_5_5 = Cible::coloree(Couleur::ROUGE, Forme::CERCLE, Case{5, 5});
constexpr Diagonale BARRIERE{Pente::MONTANTE, Couleur::BLEU};

void refuse(const PositionPosee& p, CodeRefusPosition code, Case c)
{
    const auto refus = validerPosition(p);
    REQUIRE(refus.has_value());
    CHECK(refus->code == code);
    CHECK(refus->caseEnCause == c);
}

} // namespace

TEST_CASE("plateau libre (Atelier) : cibles et barrières déplacées à la main")
{
    CHECK_FALSE(validerPosition(libre({ROUGE_5_5, Cible::vortex(Case{9, 4})}, {{Case{10, 10}, BARRIERE}})).has_value());

    refuse(libre({ROUGE_5_5, Cible::vortex(Case{5, 5})}), CodeRefusPosition::CIBLES_SUPERPOSEES, Case{5, 5});
    refuse(libre({ROUGE_5_5, Cible::vortex(Case{8, 7})}), CodeRefusPosition::CIBLE_DANS_BLOC_CENTRAL, Case{8, 7});
    refuse(libre({ROUGE_5_5}, {{Case{5, 5}, BARRIERE}}), CodeRefusPosition::CIBLE_SUR_BARRIERE, Case{5, 5});
    refuse(libre({ROUGE_5_5}, {{Case{7, 8}, BARRIERE}}), CodeRefusPosition::BARRIERE_DANS_BLOC_CENTRAL, Case{7, 8});
}
