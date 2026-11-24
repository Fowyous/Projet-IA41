// Tests du modèle de vue de la partie, sur la fausse logique et le faux solveur.
#include <QSignalSpy>
#include <QtTest>

#include "../commun/planificateur_manuel.hpp"
#include "adaptateurs/fausse_logique/fausse_logique.hpp"
#include "adaptateurs/fausse_logique/faux_solveur.hpp"
#include "presentation/modele_partie.hpp"
#include "presentation/modele_robots.hpp"

using namespace rr;

namespace {

// Ligne du modèle de robots pour une lettre : {colonne, ligne}, ou {-1, -1}.
QPair<int, int> caseDe(ModeleRobots* robots, const QString& lettre)
{
    for (int i = 0; i < robots->rowCount(); ++i) {
        const QModelIndex idx = robots->index(i);
        if (robots->data(idx, ModeleRobots::Lettre).toString() == lettre)
            return {robots->data(idx, ModeleRobots::Colonne).toInt(), robots->data(idx, ModeleRobots::Ligne).toInt()};
    }
    return {-1, -1};
}

QPair<int, int> caseDe(const QVariant& c)
{
    const QVariantMap m = c.toMap();
    return {m.value("colonne").toInt(), m.value("ligne").toInt()};
}

// Solveur qui répond plus tard, comme le vrai (asynchrone) : on déclenche les réponses à la main.
class SolveurDiffere final : public PortSolveur {
public:
    void resoudre(const EtatPartie&, Rappel rappel) override { rappels.push_back(std::move(rappel)); }
    void repondre(std::size_t i) { rappels[i](Solution{{{Couleur::Rouge, Direction::Est}}}); }
    int chercher(const EtatPartie&, std::optional<NiveauIA>, Ecouteur) override { return 1; }
    void suspendre(int) override {}
    void reprendre(int) override {}
    void arreter(int) override {}
    std::vector<Rappel> rappels;
};

} // namespace

class TestModelePartie : public QObject {
    Q_OBJECT

    FausseLogique jeu_;
    PlanificateurManuel temps_;
    FauxSolveur solveur_{temps_.planificateur()};

private slots:
    void init() { jeu_.recommencer(); }

    void selectionValideEtInvalide()
    {
        ModelePartie p(jeu_, solveur_);
        p.setRobotSelectionne("R");
        QCOMPARE(p.robotSelectionne(), QString("R"));
        p.setRobotSelectionne("X");
        QCOMPARE(p.robotSelectionne(), QString("R"));
        p.setRobotSelectionne("N"); // le robot noir est absent de la position de test
        QCOMPARE(p.robotSelectionne(), QString("R"));
    }

    void deplacerSansSelectionEstIgnore()
    {
        ModelePartie p(jeu_, solveur_);
        QSignalSpy spy(&p, &ModelePartie::etatChanged);
        p.deplacer("E");
        QCOMPARE(p.nombreCoups(), 0);
        QCOMPARE(spy.count(), 0);
    }

    void directionInconnueEstIgnoree()
    {
        ModelePartie p(jeu_, solveur_);
        p.setRobotSelectionne("R");
        p.deplacer("Z");
        p.deplacer("");
        QCOMPARE(p.nombreCoups(), 0);
    }

    void deplacerMetAJourLeModele()
    {
        ModelePartie p(jeu_, solveur_);
        p.setRobotSelectionne("R");
        QSignalSpy spy(&p, &ModelePartie::etatChanged);
        p.deplacer("E");
        QCOMPARE(caseDe(p.robots(), "R"), qMakePair(15, 1));
        QCOMPARE(p.nombreCoups(), 1);
        QCOMPARE(spy.count(), 1);
    }

    void coupNulNeCompteQue1Coup()
    {
        ModelePartie p(jeu_, solveur_);
        p.setRobotSelectionne("R");
        p.deplacer("N");
        p.deplacer("N");
        QCOMPARE(p.nombreCoups(), 1);
    }

    void coupApresCibleIgnore()
    {
        ModelePartie p(jeu_, solveur_);
        p.setRobotSelectionne("R");
        p.deplacer("E");
        p.deplacer("S");
        p.deplacer("O");
        QVERIFY(p.cibleAtteinte());
        p.setRobotSelectionne("B");
        p.deplacer("O");
        QCOMPARE(p.nombreCoups(), 3);
    }

    void solutionPartDuDepartMemeApresDesCoups()
    {
        ModelePartie p(jeu_, solveur_);
        p.setRobotSelectionne("R");
        p.deplacer("N");
        QSignalSpy spy(&p, &ModelePartie::solutionChanged);
        p.demanderSolution();
        QCOMPARE(spy.count(), 1);
        const QVariantList s = p.solution();
        QCOMPARE(s.size(), 3);
        const QVariantMap premier = s[0].toMap();
        QCOMPARE(premier.value("numero").toInt(), 1);
        QCOMPARE(premier.value("lettre").toString(), QString("R"));
        QCOMPARE(premier.value("direction").toString(), QString("E"));
        QCOMPARE(caseDe(premier.value("depart")), qMakePair(2, 1));
        QCOMPARE(caseDe(premier.value("arrivee")), qMakePair(15, 1));
        QCOMPARE(caseDe(s[2].toMap().value("arrivee")), qMakePair(3, 5));
    }

    void recommencerRemetToutAZero()
    {
        ModelePartie p(jeu_, solveur_);
        p.setRobotSelectionne("R");
        p.deplacer("E");
        p.deplacer("S");
        p.deplacer("O");
        p.demanderSolution();
        p.recommencer();
        QCOMPARE(p.nombreCoups(), 0);
        QCOMPARE(caseDe(p.robots(), "R"), qMakePair(2, 1));
        QVERIFY(!p.cibleAtteinte());
        QVERIFY(p.solution().isEmpty());
    }

    void reponseTardiveApresRecommencerEstIgnoree()
    {
        SolveurDiffere differe;
        ModelePartie p(jeu_, differe);
        p.demanderSolution();
        p.recommencer();
        differe.repondre(0);
        QVERIFY(p.solution().isEmpty());
    }

    void seuleLaDerniereDemandeCompte()
    {
        SolveurDiffere differe;
        ModelePartie p(jeu_, differe);
        p.demanderSolution();
        p.demanderSolution();
        differe.repondre(0); // réponse à la première demande, arrivée en retard
        QVERIFY(p.solution().isEmpty());
        differe.repondre(1);
        QCOMPARE(p.solution().size(), 1);
    }

    void reponseApresDestructionSansPlantage()
    {
        SolveurDiffere differe;
        {
            ModelePartie p(jeu_, differe);
            p.demanderSolution();
        }
        differe.repondre(0); // ne doit pas toucher un modèle détruit
        QVERIFY(true);
    }

    void murEtCibleExposes()
    {
        ModelePartie p(jeu_, solveur_);
        QCOMPARE(p.murs().size(), 256);
        QCOMPARE(p.murs()[3 * 16 + 9] & (mur::Nord | mur::Est), mur::Nord | mur::Est);
        QCOMPARE(p.cible().value("forme").toString(), QString("carre"));
        QCOMPARE(p.cible().value("lettre").toString(), QString("R"));
        QCOMPARE(p.cible().value("colonne").toInt(), 3);
        QCOMPARE(p.cible().value("ligne").toInt(), 5);
    }
};

QTEST_GUILESS_MAIN(TestModelePartie)
#include "tst_modele_partie.moc"
