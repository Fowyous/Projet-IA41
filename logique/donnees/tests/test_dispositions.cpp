// Toutes les dispositions des faces livrées (porté de l'ancien moteur, test_dispositions.cpp) : c'est le
// contrôle de fond des données, sur les 384 plateaux de 1999 et les 6 144 de 2013.
#include <doctest/doctest.h>

#include <rr/donnees/assembleur.hpp>
#include <rr/donnees/controleur.hpp>

#include <algorithm>
#include <set>
#include <string>

using namespace rr::donnees;

namespace {

std::string noms(const Disposition& d)
{
    return d.faces[0] + " " + d.faces[1] + " " + d.faces[2] + " " + d.faces[3];
}

int nbDiagonales(const Plateaux& p)
{
    int n = 0;
    for (int y = 0; y < Plateaux::TAILLE; ++y)
        for (int x = 0; x < Plateaux::TAILLE; ++x)
            n += p.getCase(x, y).getDiagonale().has_value() ? 1 : 0;
    return n;
}

} // namespace

TEST_CASE("les faces d'une édition, par quart : A et B en 1999 ; A à D en 2013")
{
    const Quarts q1999 = quartsDe(Edition::E1999);
    const Quarts q2013 = quartsDe(Edition::E2013);
    for (std::size_t i = 0; i < 4; ++i) {
        const std::string n = std::to_string(i + 1);
        REQUIRE(q1999[i].size() == 2);
        CHECK(q1999[i][0].id == n + "A");
        CHECK(q1999[i][1].id == n + "B");
        REQUIRE(q2013[i].size() == 4);
        CHECK(q2013[i][3].id == n + "D");
    }
}

TEST_CASE("dispositions donne les 384 dispositions de 1999, toutes différentes, dans l'ordre fixé")
{
    const auto liste = dispositions(quartsDe(Edition::E1999));
    CHECK(liste.size() == 384); // 4! ordres des quarts × 2^4 choix de faces

    std::set<std::string> differentes;
    for (const auto& d : liste)
        differentes.insert(noms(d));
    CHECK(differentes.size() == 384);
    CHECK(differentes.count("1A 4B 3B 2B") == 1); // une disposition de référence de l'ancien projet
    CHECK(noms(liste[0]) == "1A 2A 3A 4A");        // permutations, puis choix : la place 0 change d'abord
    CHECK(noms(liste[1]) == "1B 2A 3A 4A");
    CHECK(noms(liste[2]) == "1A 2B 3A 4A");
}

TEST_CASE("les 384 dispositions de 1999 passent toutes le contrôle")
{
    int echecs = 0;
    for (const auto& d : dispositions(quartsDe(Edition::E1999))) {
        const auto anomalies = controler(d.plateau);
        if (!anomalies.empty()) {
            ++echecs;
            MESSAGE(noms(d), " : ", anomalies.front());
        }
    }
    CHECK(echecs == 0);
}

TEST_CASE("les 6 144 dispositions de 2013 sont toutes différentes et passent toutes le contrôle")
{
    const auto liste = dispositions(quartsDe(Edition::E2013));
    CHECK(liste.size() == 6144); // 4! ordres des quarts × 4^4 choix de faces
    CHECK(noms(liste[1]) == "1B 2A 3A 4A");
    CHECK(noms(liste[2]) == "1C 2A 3A 4A");

    std::set<std::string> differentes;
    int echecs = 0;
    int mauvaisCompte = 0;
    for (const auto& d : liste) {
        differentes.insert(noms(d));
        const auto anomalies = controler(d.plateau);
        if (!anomalies.empty()) {
            ++echecs;
            MESSAGE(noms(d), " : ", anomalies.front());
        }
        const auto facesD = std::ranges::count_if(d.faces, [](const std::string& f) { return f[1] == 'D'; });
        mauvaisCompte += nbDiagonales(d.plateau) == 2 * facesD ? 0 : 1;
    }
    CHECK(differentes.size() == 6144);
    CHECK(echecs == 0);
    CHECK(mauvaisCompte == 0); // 2 diagonales par face D, aucune ailleurs
}
