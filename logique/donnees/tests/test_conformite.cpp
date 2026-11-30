// Conformité aux positions publiées (porté de l'ancien moteur, test_solutions.cpp et test_references.cpp) :
// les solutions de Kevin Cox, de Michael Fogleman et de BoardGameGeek se rejouent case par case avec nos règles,
// et chaque grille publiée est retrouvée parmi nos dispositions, écarts expliqués (NOTICE.md).
#include <doctest/doctest.h>

#include "conformite/kevin_cox.hpp"

#include <rr/donnees/assembleur.hpp>
#include <rr/regles/deplacement.hpp>
#include <rr/regles/verification.hpp>

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace conformite;
using namespace rr::donnees;
using namespace rr::regles;

namespace {

using Murs = std::vector<std::pair<Case, Directions>>;

// Kevin Cox ne donne pas la forme de la cible : verifier ne s'en sert pas.
Cible cibleDe(const PartieKevinCox& p)
{
    return p.pionCible ? Cible::coloree(*p.pionCible, Forme::CERCLE, p.cible) : Cible::vortex(p.cible);
}

std::string nom(const Disposition& d)
{
    return d.faces[0] + " " + d.faces[1] + " " + d.faces[2] + " " + d.faces[3];
}

const Disposition& trouver(const std::vector<Disposition>& liste, const std::string& n)
{
    const auto it = std::ranges::find_if(liste, [&](const Disposition& d) { return nom(d) == n; });
    REQUIRE_MESSAGE(it != liste.end(), n);
    return *it;
}

// Écart (nombre de murs différents) entre une grille et chacune de nos dispositions, croissant.
std::vector<std::pair<std::size_t, std::size_t>> classement(const Plateau& grille, const std::vector<Disposition>& liste)
{
    std::vector<std::pair<std::size_t, std::size_t>> ecarts; // (écart, rang de la disposition)
    for (std::size_t i = 0; i < liste.size(); ++i)
        ecarts.emplace_back(differencesDeMurs(liste[i].plateau, grille).size(), i);
    std::ranges::sort(ecarts);
    return ecarts;
}

const std::vector<Disposition>& dispositions1999()
{
    static const auto d = dispositions(quartsDe(Edition::E1999));
    return d;
}

const std::vector<Disposition>& dispositions2013()
{
    static const auto d = dispositions(quartsDe(Edition::E2013));
    return d;
}

struct Reference {
    const char* fichier;
    const char* disposition;
    Murs differences; // murs présents chez nous et absents de la grille publiée
};

// Écarts expliqués dans NOTICE.md (trouvés par un script indépendant de l'ancien projet) :
//  - michael-fogleman : coin en L du vortex de 4A (Fogleman n'a pas le vortex) ;
//  - grilles de test (8, simple…) : coins en L de cibles, présents dans nos sources et dans 24-dhansel et 25-umexcuseme.
const Murs CIBLES_8{{Case{5, 2}, Directions::EST}, {Case{6, 12}, Directions::SUD}};
const Murs CIBLES_TESTS{{Case{5, 2}, Directions::EST}, {Case{6, 12}, Directions::SUD}, {Case{14, 12}, Directions::SUD}};

const std::vector<Reference> REFERENCES_1999{
    {"kevincox/games/24-dhansel.txt", "1A 4B 3B 2B", {}},
    {"kevincox/games/25-umexcuseme.txt", "4B 3B 2B 1A", {}},
    {"kevincox/games/michael-fogleman.txt", "4A 3B 2B 1A", {{Case{7, 5}, Directions::EST}, {Case{7, 5}, Directions::SUD}}},
    {"kevincox/solutions/8.txt", "3A 2B 4A 1A", CIBLES_8},
    {"kevincox/solutions/simple.txt", "3A 2B 4A 1A", CIBLES_TESTS},
    {"kevincox/solutions/multi-move.txt", "3A 2B 4A 1A", CIBLES_TESTS},
    {"kevincox/solutions/multi-robot.txt", "3A 2B 4A 1A", CIBLES_TESTS},
    {"kevincox/solutions/wrong-color.txt", "3A 2B 4A 1A", CIBLES_TESTS},
};

struct Reference2013 {
    const char* fichier;
    const char* disposition;
    Murs differences;                  // murs à nous absents de sa grille : des coins de cibles
    std::vector<Case> autresBarrieres; // cases où sa barrière diffère de la nôtre
};

// Les deux barrières qui diffèrent sont des erreurs de ses fichiers de test (la photo des faces D et les grilles
// 11-mirrors et 20-mirrors donnent les nôtres) :
//  - 2019-04-10_8_2 et _9 : la barrière bleue de 3D est notée en (4,14) au lieu de (14,4) ;
//  - 2019-04-20_12 et _12_2 : la barrière rouge de 4D en (13,14) est notée « / » au lieu de « \ ».
const Murs COINS_2D3D1D4D{{Case{11, 2}, Directions::SUD}, {Case{9, 10}, Directions::SUD}};
const std::vector<Reference2013> REFERENCES_2013{
    {"kevincox/games/11-mirrors.txt", "3D 1D 4D 2D", {}, {}},
    {"kevincox/games/20-mirrors.txt", "3D 1D 4D 2D", {}, {}},
    {"kevincox/solutions/4-wild-mirror-rebound.txt", "3D 1D 4D 2D", {}, {}},
    {"kevincox/solutions/mirror.txt", "2D 3D 1D 4D", COINS_2D3D1D4D, {}},
    {"kevincox/solutions/2019-04-10_8.txt", "2D 3D 1D 4D", COINS_2D3D1D4D, {}},
    {"kevincox/solutions/2019-04-10_11.txt", "2D 3D 1D 4D", COINS_2D3D1D4D, {}},
    {"kevincox/solutions/2019-04-10_8_2.txt", "2C 3D 1B 4D", {}, {Case{14, 4}, Case{4, 14}}},
    {"kevincox/solutions/2019-04-10_9.txt", "2C 3D 1B 4D", {}, {Case{14, 4}, Case{4, 14}}},
    {"kevincox/solutions/2019-04-20_12.txt", "2D 3D 4D 1D", {}, {Case{13, 14}}},
    {"kevincox/solutions/2019-04-20_12_2.txt", "2D 3D 4D 1D", {}, {Case{13, 14}}},
    {"kevincox/solutions/2019-04-24_7.txt", "1D 3C 4C 2D", {}, {}},
    {"kevincox/solutions/2019-05-03_9.txt", "2C 4C 1D 3C", {{Case{13, 7}, Directions::SUD}}, {}},
    {"kevincox/solutions/10.txt", "1A 3C 4C 2C", {{Case{14, 4}, Directions::EST}}, {}},
    {"kevincox/games/17.txt", "1A 3C 4C 2C", {{Case{14, 4}, Directions::EST}}, {}},
};

} // namespace

TEST_CASE("les 7 solutions de Kevin Cox et Fogleman se rejouent case par case et sont VALIDE au nombre publié")
{
    for (const char* fichier :
         {"kevincox/solutions/simple.txt", "kevincox/solutions/wrong-color.txt", "kevincox/solutions/multi-move.txt",
          "kevincox/solutions/multi-robot.txt", "kevincox/solutions/8.txt", "kevincox/solutions/10.txt",
          "kevincox/games/michael-fogleman.txt"}) {
        CAPTURE(fichier);
        const auto partie = lirePartieKevinCox(lirePosition(fichier));
        REQUIRE_FALSE(partie.solution.empty());
        const auto plateau = plateauKevinCox(partie);

        Etat etat = partie.pions; // case par case : notre moteur doit arriver là où il l'annonce
        for (std::size_t i = 0; i < partie.solution.size(); ++i) {
            CAPTURE(i + 1);
            etat = jouer(plateau, etat, partie.solution[i]);
            CHECK(etat.position(partie.solution[i].pion) == partie.arrivees[i]);
        }
        const int publie = static_cast<int>(partie.solution.size());
        CHECK(verifier(plateau, partie.pions, cibleDe(partie), partie.solution, reglesKevinCox()) ==
              Verdict{CodeVerdict::VALIDE, publie});
    }
}

TEST_CASE("la solution à 24 coups de BGG est VALIDE en 24 coups, avec les règles de 1999")
{
    const auto partie = lirePartieKevinCox(lirePosition("kevincox/games/24-dhansel.txt"));
    REQUIRE(partie.pions.nbPions() == 4);
    REQUIRE(partie.pionCible == Couleur::BLEU);
    const auto coups = coupsBgg(lirePosition("bgg/24-coups.txt"));
    REQUIRE(coups.size() == 24);
    // règles de 1999 : ricochet obligatoire, rebond interdit (la solution n'en contient aucun)
    CHECK(verifier(plateauKevinCox(partie), partie.pions, cibleDe(partie), coups, Regles::pourEdition(Edition::E1999)) ==
          Verdict{CodeVerdict::VALIDE, 24});
}

TEST_CASE("les 15 solutions à barrières de Kevin Cox sont VALIDE au nombre de coups publié")
{
    for (const char* fichier :
         {"kevincox/solutions/2019-04-10_11.txt", "kevincox/solutions/2019-04-10_8.txt",
          "kevincox/solutions/2019-04-10_8_2.txt", "kevincox/solutions/2019-04-10_9.txt",
          "kevincox/solutions/2019-04-20_12.txt", "kevincox/solutions/2019-04-20_12_2.txt",
          "kevincox/solutions/2019-04-24_7.txt", "kevincox/solutions/2019-05-03_9.txt",
          "kevincox/solutions/4-wild-mirror-rebound.txt", "kevincox/solutions/dont-stop-on-other-color-mirror.txt",
          "kevincox/solutions/dont-stop-on-same-color-mirror.txt", "kevincox/solutions/lowercase.txt",
          "kevincox/solutions/many-mirror.txt", "kevincox/solutions/mirror.txt",
          "kevincox/solutions/self-ricochet.txt"}) {
        CAPTURE(fichier);
        const auto partie = lirePartieKevinCox(lirePosition(fichier));
        REQUIRE_FALSE(partie.diagonales.empty());
        const int publie = static_cast<int>(partie.solution.size());
        CHECK(verifier(plateauKevinCox(partie), partie.pions, cibleDe(partie), partie.solution, reglesKevinCox()) ==
              Verdict{CodeVerdict::VALIDE, publie});
    }
}

TEST_CASE("differencesDeMurs donne chaque mur présent d'un seul côté, une fois, par sa face EST ou SUD")
{
    ConstructeurPlateau a;
    a.ajouterMur(Case{3, 3}, Directions::EST);
    a.ajouterMur(Case{5, 0}, Directions::SUD);
    ConstructeurPlateau b;
    b.ajouterMur(Case{3, 4}, Directions::NORD);  // = SUD de (3,3)
    b.ajouterMur(Case{6, 0}, Directions::OUEST); // = EST de (5,0)
    CHECK(differencesDeMurs(a.construire(), b.construire()) ==
          Murs{{Case{5, 0}, Directions::EST}, {Case{5, 0}, Directions::SUD}, {Case{3, 3}, Directions::EST},
               {Case{3, 3}, Directions::SUD}});
    CHECK(differencesDeMurs(a.construire(), a.construire()).empty());
}

TEST_CASE("chaque grille publiée de 1999 est retrouvée parmi nos 384 dispositions, écarts expliqués")
{
    for (const Reference& ref : REFERENCES_1999) {
        CAPTURE(ref.fichier);
        const Plateau grille = plateauKevinCox(lirePartieKevinCox(lirePosition(ref.fichier)));
        // retrouvée : au plus 3 murs d'écart, au moins 8 avec toute autre disposition
        const auto ecarts = classement(grille, dispositions1999());
        const Disposition& meilleure = dispositions1999()[ecarts[0].second];
        CHECK(nom(meilleure) == ref.disposition);
        CHECK(ecarts[0].first <= 3);
        CHECK(ecarts[1].first >= 8);
        const Murs differences = differencesDeMurs(meilleure.plateau, grille);
        CHECK(differences == ref.differences);
        for (const auto& [c, d] : differences)
            CHECK(meilleure.plateau.aMur(c, d));
    }
}

TEST_CASE("les grilles de 2013 (faces C ou D) ne correspondent à aucune disposition de 1999")
{
    for (const char* fichier : {"kevincox/solutions/10.txt", "kevincox/games/14-polymorphicprism-83.txt",
                                "kevincox/games/17.txt", "kevincox/games/17-rotated.txt"}) {
        CAPTURE(fichier);
        CHECK(classement(plateauKevinCox(lirePartieKevinCox(lirePosition(fichier))), dispositions1999())[0].first >= 40);
    }
}

TEST_CASE("chaque grille publiée de 2013 est retrouvée parmi nos 6 144 dispositions, barrières comprises")
{
    for (const Reference2013& ref : REFERENCES_2013) {
        CAPTURE(ref.fichier);
        const Plateau grille = plateauKevinCox(lirePartieKevinCox(lirePosition(ref.fichier)));
        const auto ecarts = classement(grille, dispositions2013());
        const Disposition& meilleure = dispositions2013()[ecarts[0].second];
        CHECK(nom(meilleure) == ref.disposition);
        CHECK(ecarts[0].first <= 3);
        CHECK(ecarts[1].first >= 8);

        const Murs differences = differencesDeMurs(meilleure.plateau, grille);
        CHECK(differences == ref.differences);
        for (const auto& [c, d] : differences) { // chaque mur d'écart est à nous et borde une de nos cibles
            CHECK(meilleure.plateau.aMur(c, d));
            CHECK((meilleure.plateau.cibleEn(c) || meilleure.plateau.cibleEn(*c.voisine(d))));
        }
        std::vector<Case> autres;
        for (int i = 0; i < Case::TAILLE * Case::TAILLE; ++i)
            if (const Case c = Case::depuisIndex(i); meilleure.plateau.diagonale(c) != grille.diagonale(c))
                autres.push_back(c);
        CHECK(autres == ref.autresBarrieres);
    }
}

TEST_CASE("sur nos plateaux, la case visée des positions de référence porte une cible de la bonne couleur")
{
    for (const Reference& ref : {REFERENCES_1999[0], REFERENCES_1999[1], REFERENCES_1999[2]}) {
        CAPTURE(ref.fichier);
        const auto partie = lirePartieKevinCox(lirePosition(ref.fichier));
        const auto cible = trouver(dispositions1999(), ref.disposition).plateau.cibleEn(partie.cible);
        REQUIRE(cible.has_value());
        if (partie.pionCible)
            CHECK(cible->couleur() == partie.pionCible);
        else
            CHECK(cible->estVortex());
    }
}

TEST_CASE("la solution de 8.txt bloque au 6e coup sur notre plateau, contre le coin de cible absent de sa grille")
{
    const auto partie = lirePartieKevinCox(lirePosition("kevincox/solutions/8.txt"));
    const Plateau& p = trouver(dispositions1999(), "3A 2B 4A 1A").plateau;
    Etat etat = partie.pions;
    for (std::size_t i = 0; i < 5; ++i) { // les 5 premiers coups arrivent là où il l'annonce
        etat = jouer(p, etat, partie.solution[i]);
        CHECK(etat.position(partie.solution[i].pion) == partie.arrivees[i]);
    }
    // 6e coup : le bleu, en (5,2), part vers l'EST ; chez nous, le mur EST de (5,2) l'arrête sur place
    REQUIRE(etat.position(partie.solution[5].pion) == Case{5, 2});
    CHECK(partie.solution[5].direction == Directions::EST);
    CHECK(partie.arrivees[5] == Case{14, 2});
    CHECK(arrivee(p, etat, partie.solution[5].pion, partie.solution[5].direction) == Case{5, 2});
}

TEST_CASE("les solutions de Fogleman (22 coups) et de BGG (24 coups) sont VALIDE sur nos plateaux, avec nos cibles")
{
    const auto fogleman = lirePartieKevinCox(lirePosition("kevincox/games/michael-fogleman.txt"));
    const Plateau& p1 = trouver(dispositions1999(), "4A 3B 2B 1A").plateau;
    Etat etat = fogleman.pions;
    for (std::size_t i = 0; i < fogleman.solution.size(); ++i) {
        CAPTURE(i + 1);
        etat = jouer(p1, etat, fogleman.solution[i]);
        CHECK(etat.position(fogleman.solution[i].pion) == fogleman.arrivees[i]); // le vortex ne gêne pas
    }
    const auto c1 = p1.cibleEn(fogleman.cible);
    REQUIRE(c1.has_value());
    CHECK(verifier(p1, fogleman.pions, *c1, fogleman.solution, reglesKevinCox()) == Verdict{CodeVerdict::VALIDE, 22});

    const auto dhansel = lirePartieKevinCox(lirePosition("kevincox/games/24-dhansel.txt"));
    const Plateau& p2 = trouver(dispositions1999(), "1A 4B 3B 2B").plateau;
    const auto c2 = p2.cibleEn(dhansel.cible);
    REQUIRE(c2.has_value());
    CHECK(verifier(p2, dhansel.pions, *c2, coupsBgg(lirePosition("bgg/24-coups.txt")),
                   Regles::pourEdition(Edition::E1999)) == Verdict{CodeVerdict::VALIDE, 24});
}

TEST_CASE("le lecteur refuse un fichier abîmé, avec la ligne en cause")
{
    CHECK_THROWS_WITH_AS(lirePartieKevinCox("board 15 15\n"), doctest::Contains("board 16 16"), std::runtime_error);
    std::string texte = lirePosition("kevincox/solutions/simple.txt");
    texte.replace(texte.find("robots 5"), 8, "robots 4");
    CHECK_THROWS_AS(lirePartieKevinCox(texte), std::runtime_error);
}
