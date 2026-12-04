// Aléa portable du modèle (Alea, porté de l'ancien moteur, test_alea.cpp) et tirage d'une position (Atelier, nouvelle manche).
#include <doctest/doctest.h>

#include <rr/donnees/tirage.hpp>
#include <rr/donnees/validation.hpp>

#include <set>
#include <string>
#include <vector>

using namespace rr::donnees;

TEST_CASE("l'aléa retrouve la valeur de référence de mt19937_64 fixée par la norme")
{
    // [rand.predef] : la 10 000e sortie de mt19937_64 construit avec la graine par défaut (5489).
    Alea a{5489};
    std::uint64_t x = 0;
    for (int i = 0; i < 10'000; ++i)
        x = a.suivant();
    CHECK(x == 9981545732273789042ULL);
}

TEST_CASE("même graine, même suite ; graines différentes, suites différentes")
{
    Alea a{42};
    Alea b{42};
    Alea c{43};
    bool toutesEgales = true;
    for (int i = 0; i < 100; ++i) {
        const std::uint64_t xa = a.suivant();
        CHECK(xa == b.suivant());
        toutesEgales = toutesEgales && xa == c.suivant();
    }
    CHECK_FALSE(toutesEgales);
}

TEST_CASE("un entier tiré reste dans ses bornes et les atteint toutes")
{
    Alea a{7};
    std::set<int> vus;
    for (int i = 0; i < 300; ++i) {
        const int x = a.entier(0, 2);
        CHECK(x >= 0);
        CHECK(x <= 2);
        vus.insert(x);
    }
    CHECK(vus == std::set<int>{0, 1, 2});
    CHECK(a.entier(5, 5) == 5); // intervalle d'un seul entier
}

TEST_CASE("le mélange rend une permutation, la même pour la même graine")
{
    const std::vector<int> depart{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    std::vector<int> v1 = depart;
    std::vector<int> v2 = depart;
    Alea a{2026};
    Alea b{2026};
    a.melanger(v1);
    b.melanger(v2);
    CHECK(v1 == v2);
    CHECK(std::multiset<int>(v1.begin(), v1.end()) == std::multiset<int>(depart.begin(), depart.end()));
    CHECK(v1 != depart);
}

TEST_CASE("une même graine tire la même position ; des graines différentes, des positions différentes")
{
    Alea a{11};
    Alea b{11};
    Alea c{12};
    const Position pa = versPosition(tirerPosition(Edition::E1999, a));
    CHECK(pa == versPosition(tirerPosition(Edition::E1999, b)));
    CHECK_FALSE(pa == versPosition(tirerPosition(Edition::E1999, c)));
}

TEST_CASE("portabilité : la graine 11 donne la même position avec tous les compilateurs")
{
    // Valeur de référence relevée avec MinGW 13.1 (Windows), puis exigée de g++ (Linux) et de MSVC. Faces et pions
    // sont ceux de l'ancien moteur ; la cible diffère car Plateaux::getCibles() range les cibles ligne par ligne.
    Alea a{11};
    CHECK(ecrireNotation(versPosition(tirerPosition(Edition::E1999, a))) ==
          "1999 | 1B 3A 2A 4A | R:15,7 V:11,2 B:5,12 J:15,5 | cible:R-hexagone");
}

TEST_CASE("chaque position tirée est valide et suit les règles de mise en place de son édition")
{
    for (const Edition edition : {Edition::E1999, Edition::E2013}) {
        Alea alea{static_cast<std::uint64_t>(edition) + 1};
        std::set<std::string> facesVues;
        std::set<int> ciblesVues;
        for (int i = 0; i < 300; ++i) {
            const PositionPosee p = tirerPosition(edition, alea);
            CAPTURE(ecrireNotation(versPosition(p)));
            CHECK(p.regles == Regles::pourEdition(edition));
            CHECK_FALSE(validerPosition(p).has_value());
            for (const std::string& f : p.faces) {
                facesVues.insert(f);
                if (edition == Edition::E1999)
                    CHECK((f.back() == 'A' || f.back() == 'B'));
            }
            for (const Coordonnees& pion : p.pions)
                if (edition == Edition::E2013) // 2013 : sur 4 (ou 5) cases sans symbole de cible (livret)
                    CHECK_FALSE(p.plateau.getCase(pion.x, pion.y).getCible().has_value());
            const auto cibles = p.plateau.getCibles();
            for (std::size_t k = 0; k < cibles.size(); ++k)
                if (cibles[k] == p.cible)
                    ciblesVues.insert(static_cast<int>(k));
            // la notation de la position tirée se relit et se repose à l'identique
            const auto relue = lireNotation(ecrireNotation(versPosition(p)));
            REQUIRE(std::holds_alternative<Position>(relue));
            CHECK(std::get<Position>(relue) == versPosition(p));
        }
        CHECK(facesVues.size() == (edition == Edition::E1999 ? 8u : 16u)); // toutes les faces de l'édition sortent
        CHECK(ciblesVues.size() == 17u);                                   // et chacune des 17 cibles
    }
}
