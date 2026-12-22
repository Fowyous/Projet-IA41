// Tests du client des solveurs : il lance les vrais programmes du dossier ia/ (Python et SWI-Prolog dans le PATH).
#include <QElapsedTimer>
#include <QtTest>

#include "adaptateurs/logique_reelle/logique_reelle.hpp"
#include "adaptateurs/solveurs/client_solveurs.hpp"

using namespace rr;

namespace {

// Diagonales de 2013, solution la plus courte en 4 coups (même position que ia/python/test_solveurs.py).
const char* const notation = "2013 | 1D 2C 3A 4C | R:8,2 V:7,9 B:13,6 J:5,4 N:9,9 | cible:V-triangle";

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

class TestClientSolveurs : public QObject {
    Q_OBJECT

    LogiqueReelle logique_{horlogeSysteme(), 1};

    ClientSolveurs client(const QString& langage, const QString& algorithme)
    {
        return ClientSolveurs([=] { return commandeSolveur(RR_DOSSIER_IA, langage, algorithme); },
                              [this](const EtatPartie& p) { return logique_.reference(p); });
    }

private slots:
    void commandes()
    {
        const CommandeSolveur py = commandeSolveur("ia", "python", "astar");
        QCOMPARE(py.programme, QString("python"));
        QCOMPARE(py.arguments, QStringList({"-u", "astar/astar.py"}));
        QCOMPARE(py.dossier, QString("ia/python"));
        QCOMPARE(py.nom, QString("A* (Python)"));
        const CommandeSolveur pl = commandeSolveur("ia", "prolog", "ida");
        QCOMPARE(pl.programme, QString("swipl"));
        QCOMPARE(pl.arguments, QStringList({"-q", "-g", "main", "-t", "halt", "ida/IDARicochet.pl"}));
        QCOMPARE(pl.dossier, QString("ia/prolog"));
        QCOMPARE(commandeSolveur("ia", "python", "inconnu").nom, QString("A* (Python)"));
    }

    void chaqueSolveurTrouveLaSolution_data()
    {
        QTest::addColumn<QString>("langage");
        QTest::addColumn<QString>("algorithme");
        for (const char* langage : {"python", "prolog"})
            for (const char* algorithme : {"bfs", "iddfs", "ida", "astar"})
                QTest::addRow("%s-%s", langage, algorithme) << QString(langage) << QString(algorithme);
    }

    void chaqueSolveurTrouveLaSolution()
    {
        QFETCH(QString, langage);
        QFETCH(QString, algorithme);
        const auto depart = logique_.lireReference(notation);
        QVERIFY(depart.has_value());
        ClientSolveurs solveur = client(langage, algorithme);
        Suivi suivi;
        QVERIFY(solveur.chercher(*depart, std::nullopt, suivi.ecouteur()) > 0);
        QVERIFY(suivi.fins.empty()); // jamais dans chercher
        QTRY_COMPARE_WITH_TIMEOUT(suivi.fins.size(), std::size_t{1}, 120000);
        const FinRecherche& fin = suivi.fins[0];
        QVERIFY(fin.solution.has_value());
        QVERIFY(fin.solution->optimale);
        QCOMPARE(fin.solution->coups.size(), std::size_t{4});
        QCOMPARE(fin.solveur, commandeSolveur("", langage, algorithme).nom.toStdString());
        // La vraie logique rejoue la solution : le robot vert finit sur la cible.
        const auto deplacements = logique_.simulerDepuis(*depart, fin.solution->coups);
        QCOMPARE(deplacements.size(), std::size_t{4});
        QVERIFY(deplacements.back().robot == Couleur::Vert);
        QVERIFY(deplacements.back().arrivee == depart->cible.position);
        // L'escalier : des profondeurs terminées sans solution, puis celle de la solution.
        QVERIFY(!fin.marches.empty());
        QCOMPARE(fin.marches.back().profondeur, 4);
        QVERIFY(!fin.marches.back().terminee);
        for (std::size_t i = 0; i + 1 < fin.marches.size(); ++i)
            QVERIFY(fin.marches[i].terminee && fin.marches[i].profondeur < 4);
    }

    void dfsFixeAtteintLaCible()
    {
        const auto depart = logique_.lireReference(notation);
        QVERIFY(depart.has_value());
        for (const QString& langage : {QString("python"), QString("prolog")}) {
            ClientSolveurs solveur = client(langage, "dfs");
            Suivi suivi;
            QVERIFY(solveur.chercher(*depart, std::nullopt, suivi.ecouteur()) > 0);
            QTRY_COMPARE_WITH_TIMEOUT(suivi.fins.size(), std::size_t{1}, 120000);
            const auto& solution = suivi.fins.front().solution;
            QVERIFY(solution.has_value());
            QVERIFY(!solution->optimale);
            QVERIFY(!solution->coups.empty());
            const auto deplacements = logique_.simulerDepuis(*depart, solution->coups);
            QCOMPARE(deplacements.size(), solution->coups.size());
            QVERIFY(deplacements.back().robot == Couleur::Vert);
            QVERIFY(deplacements.back().arrivee == depart->cible.position);
        }
    }

    void resoudreRendLaSolution()
    {
        ClientSolveurs solveur = client("python", "astar");
        std::optional<Solution> recu;
        int appels = 0;
        solveur.resoudre(*logique_.lireReference(notation), [&](std::optional<Solution> s) {
            recu = std::move(s);
            ++appels;
        });
        QTRY_COMPARE_WITH_TIMEOUT(appels, 1, 30000);
        QVERIFY(recu.has_value());
        QCOMPARE(recu->coups.size(), std::size_t{4});
    }

    void programmeIntrouvableDonneUneFinSansSolution()
    {
        ClientSolveurs solveur([] { return CommandeSolveur{"programme-qui-n-existe-pas", {}, ".", "absent"}; },
                               [this](const EtatPartie& p) { return logique_.reference(p); });
        Suivi suivi;
        solveur.chercher(*logique_.lireReference(notation), std::nullopt, suivi.ecouteur());
        QTRY_COMPARE_WITH_TIMEOUT(suivi.fins.size(), std::size_t{1}, 30000);
        QVERIFY(!suivi.fins[0].solution.has_value());
    }

    void positionSansNotationEnvoieLePlateau_data()
    {
        QTest::addColumn<QString>("langage");
        QTest::addRow("python") << QString("python");
        QTest::addRow("prolog") << QString("prolog");
    }

    void positionSansNotationEnvoieLePlateau()
    {
        // Même position, mais sans notation (comme un plateau modifié dans l'Atelier) et robots dans le désordre :
        // le plateau part en entier, et la solution la plus courte reste en 4 coups.
        QFETCH(QString, langage);
        ClientSolveurs solveur([=] { return commandeSolveur(RR_DOSSIER_IA, langage, "astar"); },
                               [](const EtatPartie&) { return std::string(); });
        EtatPartie depart = *logique_.lireReference(notation);
        std::ranges::reverse(depart.robots);
        Suivi suivi;
        solveur.chercher(depart, std::nullopt, suivi.ecouteur());
        QTRY_COMPARE_WITH_TIMEOUT(suivi.fins.size(), std::size_t{1}, 30000);
        QVERIFY(suivi.fins[0].solution.has_value());
        QCOMPARE(suivi.fins[0].solution->coups.size(), std::size_t{4});
        const auto deplacements = logique_.simulerDepuis(depart, suivi.fins[0].solution->coups);
        QVERIFY(deplacements.back().robot == Couleur::Vert);
        QVERIFY(deplacements.back().arrivee == depart.cible.position);
    }

    void plateauModifieResolu()
    {
        // Cible déplacée sur une case libre : la notation n'existe plus, le solveur résout quand même.
        EtatPartie depart = *logique_.lireReference(notation);
        for (Cible& c : depart.plateau.cibles) // comme l'Atelier : la cible bouge sur le plateau aussi
            if (c == depart.cible)
                c.position = Case{0, 0};
        depart.cible.position = Case{0, 0};
        QVERIFY(logique_.reference(depart).empty());
        ClientSolveurs solveur = client("python", "astar");
        Suivi suivi;
        solveur.chercher(depart, std::nullopt, suivi.ecouteur());
        QTRY_COMPARE_WITH_TIMEOUT(suivi.fins.size(), std::size_t{1}, 30000);
        QVERIFY(suivi.fins[0].solution.has_value());
        const auto deplacements = logique_.simulerDepuis(depart, suivi.fins[0].solution->coups);
        QCOMPARE(deplacements.size(), suivi.fins[0].solution->coups.size());
        QVERIFY(deplacements.back().robot == Couleur::Vert);
        QVERIFY(deplacements.back().arrivee == (Case{0, 0}));
    }

    void arreterCoupeLesRappels()
    {
        ClientSolveurs solveur = client("python", "bfs");
        Suivi suivi;
        const int id = solveur.chercher(*logique_.lireReference(notation), std::nullopt, suivi.ecouteur());
        solveur.arreter(id);
        solveur.arreter(id + 100); // inconnue : sans effet
        QTest::qWait(3000);
        QVERIFY(suivi.fins.empty());
        QVERIFY(suivi.progres.empty());
    }

    void lIaAdversaireAttendSonTempsDeReflexion()
    {
        ClientSolveurs solveur = client("python", "astar");
        Suivi suivi;
        QElapsedTimer chrono;
        chrono.start();
        const int id = solveur.chercher(*logique_.lireReference(notation), NiveauIA::Difficile, suivi.ecouteur());
        QTest::qWait(1000);
        solveur.suspendre(id); // la pause gèle le temps de réflexion
        QTest::qWait(2000);
        solveur.reprendre(id);
        QTRY_COMPARE_WITH_TIMEOUT(suivi.fins.size(), std::size_t{1}, 30000);
        QVERIFY2(chrono.elapsed() >= 6000, qPrintable(QString::number(chrono.elapsed())));
        QVERIFY(suivi.fins[0].solution.has_value());
    }

    void verifierDonneLeNomDuSolveur()
    {
        ClientSolveurs present = client("prolog", "astar");
        QString nom = "?";
        present.verifier([&](const QString& n) { nom = n; });
        QTRY_COMPARE_WITH_TIMEOUT(nom, QString("A* (Prolog)"), 30000);
        ClientSolveurs absent([] { return CommandeSolveur{"programme-qui-n-existe-pas", {}, ".", "absent"}; }, {});
        nom = "?";
        absent.verifier([&](const QString& n) { nom = n; });
        QTRY_COMPARE_WITH_TIMEOUT(nom, QString(), 30000);
    }
};

QTEST_GUILESS_MAIN(TestClientSolveurs)
#include "tst_client_solveurs.moc"
