// Tests de contrat du port Solveur, sur le faux solveur.
#include <QtTest>

#include "adaptateurs/fausse_logique/fausse_logique.hpp"
#include "adaptateurs/fausse_logique/faux_solveur.hpp"
#include "adaptateurs/fausse_logique/position_de_test.hpp"

using namespace rr;

namespace {

// Appelle resoudre() et renvoie ce que le rappel a reçu, avec le nombre d'appels.
std::pair<std::optional<Solution>, int> resoudre(PortSolveur& solveur, const EtatPartie& depart)
{
    std::optional<Solution> recu;
    int appels = 0;
    solveur.resoudre(depart, [&](std::optional<Solution> s) {
        recu = std::move(s);
        ++appels;
    });
    return {recu, appels};
}

} // namespace

class TestPortSolveur : public QObject {
    Q_OBJECT
private slots:
    void solutionDeLaPositionDeTest()
    {
        FauxSolveur solveur;
        const auto [solution, appels] = resoudre(solveur, positionDeTest());
        QCOMPARE(appels, 1);
        QVERIFY(solution.has_value());
        QCOMPARE(solution->coups.size(), std::size_t{3});
        QVERIFY(solution->coups[0] == (Coup{Couleur::Rouge, Direction::Est}));
    }

    void laSolutionAtteintVraimentLaCible()
    {
        FauxSolveur solveur;
        const auto solution = resoudre(solveur, positionDeTest()).first;
        QVERIFY(solution.has_value());
        const auto deplacements = FausseLogique().simuler(solution->coups);
        QCOMPARE(deplacements.size(), std::size_t{3});
        QVERIFY(deplacements.back().robot == Couleur::Rouge);
        QVERIFY(deplacements.back().arrivee == (Case{3, 5}));
    }

    void positionInconnueDonneRien()
    {
        EtatPartie depart = positionDeTest();
        depart.robots[0].position = Case{2, 0};
        FauxSolveur solveur;
        const auto [solution, appels] = resoudre(solveur, depart);
        QCOMPARE(appels, 1);
        QVERIFY(!solution.has_value());
    }
};

QTEST_GUILESS_MAIN(TestPortSolveur)
#include "tst_port_solveur.moc"
