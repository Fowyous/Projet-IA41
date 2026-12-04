// Notation d'une position (porté de l'ancien moteur, test_notation.cpp ; décision B9) et pose d'une position
// sur les faces livrées (plateau assemblé, pions, cible).
#include <doctest/doctest.h>

#include <rr/donnees/notation.hpp>

#include <array>
#include <string>
#include <variant>

using namespace rr::donnees;

namespace {

// 1999, 4 pions (rouge, vert, bleu, jaune), cible colorée.
const std::string TEXTE_1999 = "1999 | 1A 2B 3A 4B | R:4,1 V:12,3 B:0,15 J:9,9 | cible:B-triangle";

Position position1999()
{
    return Position{Edition::E1999, {"1A", "2B", "3A", "4B"}, {{4, 1}, {12, 3}, {0, 15}, {9, 9}},
                    Symbole{Couleur::BLEU, Forme::TRIANGLE}};
}

// 2013 : 5 pions (le noir en dernier), cible vortex.
const std::string TEXTE_2013 = "2013 | 1C 2D 3A 4B | R:4,1 V:12,3 B:0,15 J:9,9 N:5,5 | cible:vortex";

Position position2013()
{
    return Position{Edition::E2013, {"1C", "2D", "3A", "4B"}, {{4, 1}, {12, 3}, {0, 15}, {9, 9}, {5, 5}},
                    Symbole{Couleur::MULTICOLORE, Forme::VORTEX}};
}

// TEXTE_1999 avec un seul passage remplacé (présent une fois exactement).
std::string abime(std::string_view avant, std::string_view apres)
{
    std::string texte = TEXTE_1999;
    const auto pos = texte.find(avant);
    REQUIRE(pos != std::string::npos);
    REQUIRE(texte.find(avant, pos + 1) == std::string::npos);
    return texte.replace(pos, avant.size(), apres);
}

void verifierErreur(const std::string& texte, CodeErreur code, std::string_view endroit)
{
    CAPTURE(texte);
    const auto resultat = lireNotation(texte);
    const auto* erreur = std::get_if<ErreurDonnees>(&resultat);
    REQUIRE(erreur != nullptr);
    CHECK(erreur->code == code);
    CHECK_MESSAGE(erreur->detail.find(endroit) != std::string::npos, erreur->detail);
}

} // namespace

TEST_CASE("une position s'écrit au format retenu (décision B9)")
{
    CHECK(ecrireNotation(position1999()) == TEXTE_1999);
    CHECK(ecrireNotation(position2013()) == TEXTE_2013);
}

TEST_CASE("lire puis écrire redonne le même texte, et écrire puis lire la même position")
{
    for (const std::string& texte : {TEXTE_1999, TEXTE_2013}) {
        CAPTURE(texte);
        const auto lue = lireNotation(texte);
        const auto* p = std::get_if<Position>(&lue);
        REQUIRE(p != nullptr);
        CHECK(ecrireNotation(*p) == texte);
    }
    for (const Position& p : {position1999(), position2013()}) {
        const auto relue = lireNotation(ecrireNotation(p));
        REQUIRE(std::holds_alternative<Position>(relue));
        CHECK(std::get<Position>(relue) == p);
    }
}

TEST_CASE("une notation invalide donne une erreur précise, sans planter")
{
    verifierErreur(abime(" | cible:B-triangle", ""), CodeErreur::SYNTAXE, "parties");
    verifierErreur(abime("1999", "2000"), CodeErreur::VALEUR_INCONNUE, "édition");
    verifierErreur(abime("1A 2B", "5A 2B"), CodeErreur::VALEUR_INCONNUE, "face");
    verifierErreur(abime("R:4,1", "R:16,1"), CodeErreur::HORS_PLATEAU, "R");
    verifierErreur(abime("R:4,1", "R:-1,1"), CodeErreur::HORS_PLATEAU, "R");
    verifierErreur(abime("J:9,9", "J:9,9 N:5,5"), CodeErreur::VALEUR_INCONNUE, "pions"); // 5 pions en 1999
    verifierErreur(abime("B-triangle", "B-etoile"), CodeErreur::VALEUR_INCONNUE, "cible");
    verifierErreur(abime("B-triangle", "N-triangle"), CodeErreur::VALEUR_INCONNUE, "cible"); // pas de cible noire
    verifierErreur(abime("V:12,3", "V:12;3"), CodeErreur::SYNTAXE, "V");
    verifierErreur("", CodeErreur::SYNTAXE, "parties");
}

TEST_CASE("poser une position : plateau assemblé avec les faces livrées, pions, cible retrouvée sur le plateau")
{
    const auto posee = poser(position1999());
    const auto* p = std::get_if<PositionPosee>(&posee);
    REQUIRE(p != nullptr);
    CHECK(p->plateau.getCibles().size() == 17);
    CHECK(p->pions == position1999().pions);
    CHECK(p->cible.cible.getCouleur() == Couleur::BLEU);
    CHECK(p->cible.cible.getForme() == Forme::TRIANGLE);
    CHECK(p->plateau.getCase(p->cible.x, p->cible.y).getCible() == p->cible.cible);
    CHECK(p->plateau.getPions().empty());
    const Plateaux depart = plateauDeDepart(*p);
    REQUIRE(depart.trouverPion(Couleur::BLEU) != nullptr);
    CHECK(depart.trouverPion(Couleur::BLEU)->getX() == 0);
    CHECK(depart.trouverPion(Couleur::BLEU)->getY() == 15);
    CHECK(depart.getPions().size() == 4);
    CHECK(p->regles == Regles::pourEdition(Edition::E1999));

    const auto posee2013 = poser(position2013());
    REQUIRE(std::holds_alternative<PositionPosee>(posee2013));
    CHECK(std::get<PositionPosee>(posee2013).cible.cible.estVortex());
    CHECK(plateauDeDepart(std::get<PositionPosee>(posee2013)).trouverPion(Couleur::NOIR) != nullptr);
}

TEST_CASE("poser refuse une face d'une autre édition et deux faces du même quart")
{
    Position face2013En1999 = position1999();
    face2013En1999.faces[0] = "1C";
    const auto r1 = poser(face2013En1999);
    REQUIRE(std::holds_alternative<ErreurDonnees>(r1));
    CHECK(std::get<ErreurDonnees>(r1).code == CodeErreur::VALEUR_INCONNUE);

    Position memeQuart = position1999();
    memeQuart.faces[1] = "1B"; // 1A et 1B : même quart, même marque
    const auto r2 = poser(memeQuart);
    REQUIRE(std::holds_alternative<ErreurDonnees>(r2));
    CHECK(std::get<ErreurDonnees>(r2).code == CodeErreur::DISPOSITION_INVALIDE);
}
