// Les 16 faces livrées (tables générées depuis donnees/faces/*.json par outils/generer_faces.ps1).
#include <doctest/doctest.h>

#include <rr/donnees/face.hpp>

#include <algorithm>
#include <string>
#include <vector>

using namespace rr::donnees;
using namespace rr::regles;

namespace {

const Face& face(const std::string& id)
{
    const auto& toutes = facesLivrees();
    const auto f = std::ranges::find(toutes, id, &Face::id);
    REQUIRE(f != toutes.end());
    return *f;
}

std::vector<Face> faces1999DansLOrdreDesQuarts()
{
    std::vector<Face> r;
    for (int q = 1; q <= 4; ++q)
        for (const char* cote : {"A", "B"})
            r.push_back(face(std::to_string(q) + cote));
    return r;
}

} // namespace

TEST_CASE("16 faces, 1A à 4D, rangées par quart puis par côté")
{
    const auto& toutes = facesLivrees();
    REQUIRE(toutes.size() == 16);
    int i = 0;
    for (int q = 1; q <= 4; ++q)
        for (const char* cote : {"A", "B", "C", "D"})
            CHECK(toutes[static_cast<std::size_t>(i++)].id == std::to_string(q) + cote);
}

TEST_CASE("les faces A et B servent en 1999 ; C et D seulement en 2013")
{
    for (const Face& f : facesLivrees()) {
        const char cote = f.id.back();
        if (cote == 'A' || cote == 'B')
            CHECK(f.editions == std::vector<Edition>{Edition::E1999});
        else
            CHECK(f.editions == std::vector<Edition>{Edition::E2013});
    }
}

TEST_CASE("chaque quart a sa couleur de marque (vert, bleu, rouge, jaune)")
{
    CHECK(face("1A").marque == Couleur::VERT);
    CHECK(face("2C").marque == Couleur::BLEU);
    CHECK(face("3B").marque == Couleur::ROUGE);
    CHECK(face("4D").marque == Couleur::JAUNE);
}

TEST_CASE("fidélité aux fichiers : empreinte des faces de 1999 identique à celle de l'ancien moteur")
{
    // 0xd9b2cc01fc016c5a : valeur fixée par les tests de l'ancien projet (journaux, banque de défis de 1999).
    CHECK(empreinteFaces(faces1999DansLOrdreDesQuarts()) == 0xd9b2cc01fc016c5aULL);
}

TEST_CASE("fidélité aux fichiers : empreinte des 16 faces (2013, diagonales comprises) identique à l'ancien moteur")
{
    // 0xc1d92d20968818c4 : empreinte de la banque de défis de 2013 de l'ancien projet (donnees/defis/2013/*.json).
    CHECK(empreinteFaces(facesLivrees()) == 0xc1d92d20968818c4ULL);
}

TEST_CASE("contenu lu d'un fichier : face 1A (cibles et un mur)")
{
    const Face f = face("1A"); // copie : GCC 13 croirait à tort la référence liée au texte temporaire
    REQUIRE(f.cibles.size() == 4);
    CHECK(f.cibles[0] == Cible::coloree(Couleur::ROUGE, Forme::CERCLE, Case{4, 1}));
    CHECK(f.cibles[3] == Cible::coloree(Couleur::BLEU, Forme::CARRE, Case{3, 6}));
    CHECK(f.aMur(1, 0, Directions::EST)); // premier mur du fichier : « cotes: E, x: 1, y: 0 »
    CHECK(f.aMur(2, 0, Directions::OUEST));
    CHECK(f.diagonales.empty());
}

TEST_CASE("barrières diagonales : seulement sur les faces D, lues avec couleur et pente")
{
    for (const Face& f : facesLivrees())
        CHECK((f.id.back() == 'D') == !f.diagonales.empty());
    const Face d = face("1D");
    REQUIRE(d.diagonales.size() >= 2);
    CHECK(d.diagonales[0].position == Case{4, 1});
    CHECK(d.diagonales[0].diagonale == Diagonale{Pente::MONTANTE, Couleur::VERT});
    CHECK(d.diagonales[1].position == Case{5, 7});
    CHECK(d.diagonales[1].diagonale == Diagonale{Pente::DESCENDANTE, Couleur::JAUNE});
}

TEST_CASE("cohérence interne de chaque face : coordonnées locales de 0 à 7, murs vus des deux côtés")
{
    for (const Face& f : facesLivrees()) {
        CAPTURE(f.id);
        for (const Cible& c : f.cibles) {
            CHECK(c.position().x() < Face::TAILLE);
            CHECK(c.position().y() < Face::TAILLE);
        }
        for (int y = 0; y < Face::TAILLE; ++y)
            for (int x = 0; x < Face::TAILLE; ++x) {
                if (x + 1 < Face::TAILLE)
                    CHECK(f.aMur(x, y, Directions::EST) == f.aMur(x + 1, y, Directions::OUEST));
                if (y + 1 < Face::TAILLE)
                    CHECK(f.aMur(x, y, Directions::SUD) == f.aMur(x, y + 1, Directions::NORD));
            }
    }
}
