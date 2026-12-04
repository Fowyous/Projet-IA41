// Assemblage de 4 faces en un plateau 16 × 16 (porté de l'ancien moteur, test_assembleur.cpp).
#include <doctest/doctest.h>

#include <rr/donnees/assembleur.hpp>

#include <algorithm>
#include <array>
#include <string>

using namespace rr::donnees;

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
    poser(f, 7, 5, EST);
    poser(f, 7, 5, SUD);
    poser(f, 7, 6, NORD);
    f.cibles.push_back(CiblePlacee{7, 5, Cible(couleur, forme, false)});
    return f;
}

std::array<Face, 4> quatreFaces()
{
    return {faceDeTest("1A", Couleur::ROUGE, Couleur::ROUGE, Forme::CERCLE),
            faceDeTest("2A", Couleur::VERT, Couleur::VERT, Forme::TRIANGLE),
            faceDeTest("3A", Couleur::BLEU, Couleur::BLEU, Forme::CARRE),
            faceDeTest("4A", Couleur::JAUNE, Couleur::JAUNE, Forme::HEXAGONE)};
}

bool contient(const Plateaux& p, int x, int y, Couleur c, Forme f)
{
    const auto cibles = p.getCibles();
    return std::ranges::find(cibles, CiblePlacee{x, y, Cible(c, f, false)}) != cibles.end();
}

bool aMur(const Plateaux& p, int x, int y, Directions d)
{
    return p.getCase(x, y).aMur(d);
}

} // namespace

TEST_CASE("chaque place fait tourner sa face d'autant de quarts de tour, dans le sens horaire")
{
    // places : 0 haut gauche, 1 haut droite, 2 bas droite, 3 bas gauche
    const auto faces = quatreFaces();
    REQUIRE_FALSE(erreurAssemblage(faces).has_value());
    const Plateaux p = assembler(faces);

    // place 0, 0° : (7,5) reste en (7,5) ; murs E et S
    CHECK(contient(p, 7, 5, Couleur::ROUGE, Forme::CERCLE));
    CHECK(aMur(p, 7, 5, EST));
    CHECK(aMur(p, 7, 5, SUD));
    CHECK_FALSE(aMur(p, 7, 5, NORD));

    // place 1, 90° : (x,y) → (7-y, x) puis +(8,0) : (7,5) → (10,7) ; E → S, S → O
    CHECK(contient(p, 10, 7, Couleur::VERT, Forme::TRIANGLE));
    CHECK(aMur(p, 10, 7, SUD));
    CHECK(aMur(p, 10, 7, OUEST));

    // place 2, 180° : (x,y) → (7-x, 7-y) puis +(8,8) : (7,5) → (8,10) ; E → O, S → N
    CHECK(contient(p, 8, 10, Couleur::BLEU, Forme::CARRE));
    CHECK(aMur(p, 8, 10, OUEST));
    CHECK(aMur(p, 8, 10, NORD));

    // place 3, 270° : (x,y) → (y, 7-x) puis +(0,8) : (7,5) → (5,8) ; E → N, S → E
    CHECK(contient(p, 5, 8, Couleur::JAUNE, Forme::HEXAGONE));
    CHECK(aMur(p, 5, 8, NORD));
    CHECK(aMur(p, 5, 8, EST));

    CHECK(p.getCibles().size() == 4);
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
    poser(faces[1], 2, 2, EST); // sans le mur OUEST de (3,2)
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
        f.diagonales.push_back({2, 1, Diagonale{Pente::MONTANTE, Couleur::VERT}});
    const Plateaux p = assembler(faces);

    CHECK(p.getCase(2, 1).getDiagonale() == Diagonale{Pente::MONTANTE, Couleur::VERT});     // place 0
    CHECK(p.getCase(14, 2).getDiagonale() == Diagonale{Pente::DESCENDANTE, Couleur::VERT}); // 1 : (7-y, x) + (8,0)
    CHECK(p.getCase(13, 14).getDiagonale() == Diagonale{Pente::MONTANTE, Couleur::VERT});   // 2 : (7-x, 7-y) + (8,8)
    CHECK(p.getCase(1, 13).getDiagonale() == Diagonale{Pente::DESCENDANTE, Couleur::VERT}); // 3 : (y, 7-x) + (0,8)
    CHECK_FALSE(p.getCase(1, 2).getDiagonale().has_value());
}
