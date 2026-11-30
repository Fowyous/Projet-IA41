// Assemblage de 4 faces en un plateau 16 × 16 (porté de l'ancien moteur, test_assembleur.cpp).
#include <doctest/doctest.h>

#include <rr/donnees/assembleur.hpp>

#include <algorithm>
#include <array>
#include <string>

using namespace rr::donnees;
using namespace rr::regles;

namespace {

void poser(Face& f, int x, int y, Directions d)
{
    f.murs[static_cast<std::size_t>(y * Face::TAILLE + x)] |= static_cast<std::uint8_t>(1u << static_cast<unsigned>(d));
}

// Face inventée : une cible en (7,5) dans un coin formé par ses murs E et S (S vu des deux côtés).
Face faceDeTest(const std::string& id, Couleur marque, Couleur couleur, Forme forme)
{
    Face f;
    f.id = id;
    f.marque = marque;
    poser(f, 7, 5, Directions::EST);
    poser(f, 7, 5, Directions::SUD);
    poser(f, 7, 6, Directions::NORD);
    f.cibles.push_back(Cible::coloree(couleur, forme, Case{7, 5}));
    return f;
}

std::array<Face, 4> quatreFaces()
{
    return {faceDeTest("1A", Couleur::ROUGE, Couleur::ROUGE, Forme::CERCLE),
            faceDeTest("2A", Couleur::VERT, Couleur::VERT, Forme::TRIANGLE),
            faceDeTest("3A", Couleur::BLEU, Couleur::BLEU, Forme::CARRE),
            faceDeTest("4A", Couleur::JAUNE, Couleur::JAUNE, Forme::HEXAGONE)};
}

bool contient(const Plateau& p, const Cible& c)
{
    return std::ranges::find(p.cibles(), c) != p.cibles().end();
}

} // namespace

TEST_CASE("chaque place fait tourner sa face d'autant de quarts de tour, dans le sens horaire")
{
    // places : 0 haut gauche, 1 haut droite, 2 bas droite, 3 bas gauche
    const auto faces = quatreFaces();
    REQUIRE_FALSE(erreurAssemblage(faces).has_value());
    const Plateau p = assembler(faces);

    // place 0, 0° : (7,5) reste en (7,5) ; murs E et S
    CHECK(contient(p, Cible::coloree(Couleur::ROUGE, Forme::CERCLE, Case{7, 5})));
    CHECK(p.aMur(Case{7, 5}, Directions::EST));
    CHECK(p.aMur(Case{7, 5}, Directions::SUD));
    CHECK_FALSE(p.aMur(Case{7, 5}, Directions::NORD));

    // place 1, 90° : (x,y) → (7-y, x) puis +(8,0) : (7,5) → (10,7) ; E → S, S → O
    CHECK(contient(p, Cible::coloree(Couleur::VERT, Forme::TRIANGLE, Case{10, 7})));
    CHECK(p.aMur(Case{10, 7}, Directions::SUD));
    CHECK(p.aMur(Case{10, 7}, Directions::OUEST));

    // place 2, 180° : (x,y) → (7-x, 7-y) puis +(8,8) : (7,5) → (8,10) ; E → O, S → N
    CHECK(contient(p, Cible::coloree(Couleur::BLEU, Forme::CARRE, Case{8, 10})));
    CHECK(p.aMur(Case{8, 10}, Directions::OUEST));
    CHECK(p.aMur(Case{8, 10}, Directions::NORD));

    // place 3, 270° : (x,y) → (y, 7-x) puis +(0,8) : (7,5) → (5,8) ; E → N, S → E
    CHECK(contient(p, Cible::coloree(Couleur::JAUNE, Forme::HEXAGONE, Case{5, 8})));
    CHECK(p.aMur(Case{5, 8}, Directions::NORD));
    CHECK(p.aMur(Case{5, 8}, Directions::EST));

    CHECK(p.cibles().size() == 4);
}

TEST_CASE("deux faces de même marque : DISPOSITION_INVALIDE, avec leurs noms")
{
    auto faces = quatreFaces();
    faces[3].marque = Couleur::ROUGE; // comme la face 1A
    const auto erreur = erreurAssemblage(faces);
    REQUIRE(erreur.has_value());
    CHECK(erreur->code == CodeErreur::DISPOSITION_INVALIDE);
    CHECK_MESSAGE(erreur->detail.find("1A") != std::string::npos, erreur->detail);
    CHECK_MESSAGE(erreur->detail.find("4A") != std::string::npos, erreur->detail);
}

TEST_CASE("une face dont un mur n'a pas son vis-à-vis : MURS_ASYMETRIQUES, avec la face et la case")
{
    auto faces = quatreFaces();
    poser(faces[1], 2, 2, Directions::EST); // sans le mur OUEST de (3,2)
    const auto erreur = erreurAssemblage(faces);
    REQUIRE(erreur.has_value());
    CHECK(erreur->code == CodeErreur::MURS_ASYMETRIQUES);
    CHECK_MESSAGE(erreur->detail.find("2A") != std::string::npos, erreur->detail);
    CHECK_MESSAGE(erreur->detail.find("(2,2)") != std::string::npos, erreur->detail);
}

TEST_CASE("une diagonale tourne avec sa face et change de sens à chaque quart de tour")
{
    auto faces = quatreFaces();
    for (Face& f : faces)
        f.diagonales.push_back({Case{2, 1}, Diagonale{Pente::MONTANTE, Couleur::VERT}});
    const Plateau p = assembler(faces);

    CHECK(p.diagonale(Case{2, 1}) == Diagonale{Pente::MONTANTE, Couleur::VERT});     // place 0
    CHECK(p.diagonale(Case{14, 2}) == Diagonale{Pente::DESCENDANTE, Couleur::VERT}); // 1 : (7-y, x) + (8,0)
    CHECK(p.diagonale(Case{13, 14}) == Diagonale{Pente::MONTANTE, Couleur::VERT});   // 2 : (7-x, 7-y) + (8,8)
    CHECK(p.diagonale(Case{1, 13}) == Diagonale{Pente::DESCENDANTE, Couleur::VERT}); // 3 : (y, 7-x) + (0,8)
    CHECK_FALSE(p.diagonale(Case{1, 2}).has_value());
}
