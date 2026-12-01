// Tests de contrat du port Solveur, sur le faux solveur.
#include <QtTest>

#include "../commun/planificateur_manuel.hpp"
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

// Ce qu'une recherche suivie a envoyé.
struct Suivi {
    std::vector<Progres> progres;
    std::vector<FinRecherche> fins;
    Ecouteur ecouteur()
    {
        return {[this](const Progres& p) { progres.push_back(p); },
                [this](const FinRecherche& f) { fins.push_back(f); }};
    }
};

} // namespace

class TestPortSolveur : public QObject {
    Q_OBJECT

    PlanificateurManuel temps_;

private slots:
    void init() { temps_ = PlanificateurManuel{}; }

    void solutionDeLaPositionDeTest()
    {
        FauxSolveur solveur(temps_.planificateur());
        const auto [solution, appels] = resoudre(solveur, positionDeTest());
        QCOMPARE(appels, 1);
        QVERIFY(solution.has_value());
        QCOMPARE(solution->coups.size(), std::size_t{3});
        QVERIFY(solution->coups[0] == (Coup{Couleur::Rouge, Direction::Est}));
        QVERIFY(solution->optimale);
    }

    void laSolutionAtteintVraimentLaCible()
    {
        FauxSolveur solveur(temps_.planificateur());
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
        FauxSolveur solveur(temps_.planificateur());
        const auto [solution, appels] = resoudre(solveur, depart);
        QCOMPARE(appels, 1);
        QVERIFY(!solution.has_value());
    }

    void solutionsEnregistreesAtteignentLaCible()
    {
        const auto& recherches = recherchesDeTest();
        QCOMPARE(recherches.size(), pileDeTest().size()); // une recherche par cible de la pile de jeu
        for (std::size_t k = 0; k < recherches.size(); ++k) {
            const RechercheEnregistree& r = recherches[k];
            QVERIFY(r.depart.cible == pileDeTest()[k]);
            QVERIFY(r.solution.optimale);
            QVERIFY(!r.marches.empty());
            QCOMPARE(r.marches.size(), r.solution.coups.size());
            QVERIFY(!r.marches.back().terminee);
            const auto deplacements = FausseLogique(r.depart).simuler(r.solution.coups);
            QCOMPARE(deplacements.size(), r.solution.coups.size());
            QVERIFY(deplacements.back().robot == r.depart.cible.couleur);
            QVERIFY(deplacements.back().arrivee == r.depart.cible.position);
            // La position suivante est celle où cette solution laisse les robots.
            if (k + 1 < recherches.size()) {
                std::vector<Robot> apres = r.depart.robots;
                for (const Deplacement& d : deplacements)
                    for (Robot& robot : apres)
                        if (robot.couleur == d.robot)
                            robot.position = d.arrivee;
                QVERIFY(recherches[k + 1].depart.robots == apres);
                QVERIFY(recherches[k + 1].depart.plateau == r.depart.plateau);
            }
        }
    }

    void finApresLeDelaiDuNiveau()
    {
        FauxSolveur solveur(temps_.planificateur());
        Suivi suivi;
        QVERIFY(solveur.chercher(recherchesDeTest()[0].depart, NiveauIA::Moyen, suivi.ecouteur()) > 0);
        temps_.avancerA(9999);
        QVERIFY(suivi.fins.empty());
        temps_.avancerA(10000);
        QCOMPARE(suivi.fins.size(), std::size_t{1});
        QVERIFY(suivi.fins[0].solution.has_value());
        QCOMPARE(suivi.fins[0].solution->coups.size(), std::size_t{3});
        QCOMPARE(suivi.fins[0].solveur, std::string("faux solveur"));
        QCOMPARE(suivi.fins[0].dureeMs, std::int64_t{10000});
        temps_.avancerA(60000);
        QCOMPARE(suivi.fins.size(), std::size_t{1}); // une seule fin
    }

    void delaisDesNiveaux()
    {
        QCOMPARE(delaiFauxSolveur(NiveauIA::Facile), std::int64_t{20000});
        QCOMPARE(delaiFauxSolveur(NiveauIA::Moyen), std::int64_t{10000});
        QCOMPARE(delaiFauxSolveur(NiveauIA::Difficile), std::int64_t{4000});
    }

    void progresSansMarcheAvantLaFin()
    {
        FauxSolveur solveur(temps_.planificateur());
        Suivi suivi;
        solveur.chercher(recherchesDeTest()[0].depart, NiveauIA::Moyen, suivi.ecouteur());
        temps_.avancerA(9999);
        QVERIFY(suivi.progres.size() >= 5);
        for (std::size_t i = 0; i < suivi.progres.size(); ++i) {
            QVERIFY(suivi.progres[i].marches.empty());
            QVERIFY(suivi.progres[i].explorees > 0);
            if (i > 0)
                QVERIFY(suivi.progres[i].explorees > suivi.progres[i - 1].explorees);
        }
        temps_.avancerA(10000);
        QVERIFY(suivi.fins.at(0).solution.has_value());
    }

    void suspendreGeleLeDelai()
    {
        FauxSolveur solveur(temps_.planificateur());
        Suivi suivi;
        const int id = solveur.chercher(recherchesDeTest()[0].depart, NiveauIA::Moyen, suivi.ecouteur());
        temps_.avancerA(5000);
        solveur.suspendre(id);
        temps_.avancerA(65000);
        QVERIFY(suivi.fins.empty());
        solveur.reprendre(id);
        temps_.avancerA(69999);
        QVERIFY(suivi.fins.empty());
        temps_.avancerA(70000);
        QCOMPARE(suivi.fins.size(), std::size_t{1});
    }

    void arreterCoupeLesRappels()
    {
        FauxSolveur solveur(temps_.planificateur());
        Suivi suivi;
        const int id = solveur.chercher(recherchesDeTest()[0].depart, NiveauIA::Difficile, suivi.ecouteur());
        temps_.avancerA(1000);
        const std::size_t avant = suivi.progres.size();
        solveur.arreter(id);
        solveur.arreter(id + 100); // inconnue : sans effet
        temps_.avancerA(60000);
        QCOMPARE(suivi.progres.size(), avant);
        QVERIFY(suivi.fins.empty());
    }

    void sansNiveauDevoileLEscalierEnDirect()
    {
        // Atelier (décision 24) : escalier en direct, réponse en 3 s.
        FauxSolveur solveur(temps_.planificateur());
        Suivi suivi;
        solveur.chercher(recherchesDeTest()[2].depart, std::nullopt, suivi.ecouteur());
        temps_.avancerA(1000);
        QCOMPARE(suivi.progres.back().marches.size(), std::size_t{3});
        temps_.avancerA(2000);
        QCOMPARE(suivi.progres.back().marches.size(), std::size_t{5});
        QVERIFY(suivi.fins.empty());
        temps_.avancerA(3000);
        QCOMPARE(suivi.fins.size(), std::size_t{1});
        QCOMPARE(suivi.fins[0].marches.size(), std::size_t{7});
        QCOMPARE(delaiFauxSolveur(std::nullopt), std::int64_t{3000});
    }

    void rappelsJamaisDansChercher()
    {
        FauxSolveur solveur(temps_.planificateur());
        Suivi suivi;
        for (std::optional<NiveauIA> n : {std::optional<NiveauIA>{}, std::optional(NiveauIA::Difficile)})
            solveur.chercher(positionDeTest(), n, suivi.ecouteur());
        QVERIFY(suivi.progres.empty());
        QVERIFY(suivi.fins.empty());
    }

    void positionInconnueSansSolution()
    {
        EtatPartie depart = positionDeTest();
        depart.robots[0].position = Case{2, 0};
        FauxSolveur solveur(temps_.planificateur());
        Suivi suivi;
        solveur.chercher(depart, NiveauIA::Difficile, suivi.ecouteur());
        temps_.avancerA(4000);
        QCOMPARE(suivi.fins.size(), std::size_t{1});
        QVERIFY(!suivi.fins[0].solution.has_value());
    }
};

QTEST_GUILESS_MAIN(TestPortSolveur)
#include "tst_port_solveur.moc"
