// Tests du modèle de l'IA (tranche 2) : relais des recherches vers les annonces, escalier, preuve.
#include <QSignalSpy>
#include <QtTest>

#include "presentation/langue.hpp"

#include "../commun/planificateur_manuel.hpp"
#include "adaptateurs/fausse_logique/fausse_logique.hpp"
#include "adaptateurs/fausse_logique/faux_solveur.hpp"
#include "adaptateurs/fausse_logique/position_de_test.hpp"
#include "presentation/modele_ia.hpp"
#include "presentation/modele_joueurs.hpp"
#include "presentation/modele_partie.hpp"
#include "presentation/modele_robots.hpp"

using namespace rr;

namespace {

// Solveur dont on déclenche la fin à la main (pour une IA qui trouve trop tard).
class SolveurManuel final : public PortSolveur {
public:
    void resoudre(const EtatPartie&, Rappel rappel) override { rappels.push_back(std::move(rappel)); }
    std::vector<Rappel> rappels;
    int chercher(const EtatPartie&, std::optional<NiveauIA>, Ecouteur e) override
    {
        ecouteurs.push_back(std::move(e));
        return static_cast<int>(ecouteurs.size());
    }
    void suspendre(int) override {}
    void reprendre(int) override {}
    void arreter(int) override {}
    void terminer(std::size_t i, Solution s) { ecouteurs.at(i).fin(FinRecherche{s, {}, 1000, "manuel"}); }
    std::vector<Ecouteur> ecouteurs;
};

} // namespace

class TestModeleIA : public QObject {
    Q_OBJECT

    std::int64_t t_ = 0;
    PlanificateurManuel temps_;
    std::unique_ptr<FauxSolveur> solveur_;
    std::unique_ptr<FausseLogique> jeu_;
    std::unique_ptr<ModelePartie> p_;

    void demarrer(EtatPartie depart = positionDeTest(), PortSolveur* solveur = nullptr,
                  std::vector<Cible> pile = pileDeTest())
    {
        jeu_ = std::make_unique<FausseLogique>(depart, pile, [this] { return t_; });
        p_ = std::make_unique<ModelePartie>(*jeu_, solveur ? *solveur : *solveur_, false);
        p_->nouvellePartie({"Alice", QString::fromUtf8("IA · moyen")}, {"S", ""}, "classique", 0, {"", "moyen"});
    }
    void avancerA(std::int64_t ms)
    {
        t_ = ms;
        temps_.avancerA(ms);
        p_->actualiser();
    }
    void annonce(const QString& chiffres)
    {
        p_->toucheAppuyee(Qt::Key_S, "s");
        for (QChar c : chiffres)
            p_->toucheAppuyee(Qt::Key_0 + c.digitValue(), QString(c));
        p_->toucheAppuyee(Qt::Key_Return, "\r");
    }
    QVariantMap etatIA() { return p_->ia()->etats().at(1).toMap(); }
    const std::vector<Annonce>& annonces() { return annoncesCopie_ = jeu_->manche().annonces; }
    std::vector<Annonce> annoncesCopie_;

private slots:
    void initTestCase() { installerTraduction(*QCoreApplication::instance(), "fr"); } // pluriels français

    void init()
    {
        t_ = 0;
        temps_ = PlanificateurManuel{};
        p_.reset();
        solveur_ = std::make_unique<FauxSolveur>(temps_.planificateur());
    }

    void iaAnnonceApresSonDelai()
    {
        demarrer();
        QVERIFY(p_->ia()->actif());
        avancerA(9900);
        QVERIFY(annonces().empty());
        avancerA(10000);
        QCOMPARE(annonces().size(), std::size_t{1});
        QCOMPARE(annonces()[0].joueur, 1);
        QCOMPARE(annonces()[0].coups, 3);
        QCOMPARE(p_->phase(), QString("sablier"));
        QCOMPARE(p_->joueurs()->data(p_->joueurs()->index(1), ModeleJoueurs::Annonce).toInt(), 3);
    }

    void escalierCacheAvantLAnnonce()
    {
        demarrer();
        avancerA(5000);
        QVERIFY(!p_->ia()->escalierVisible());
        QVERIFY(p_->ia()->escalier().isEmpty());
        QVERIFY(etatIA().value("estIA").toBool());
        QVERIFY(etatIA().value("cherche").toBool());
        QVERIFY(etatIA().value("explorees").toLongLong() > 0);
        QVERIFY(!p_->ia()->etats().at(0).toMap().value("estIA").toBool());
        avancerA(10000);
        QVERIFY(p_->ia()->escalierVisible());
        const QVariantList escalier = p_->ia()->escalier();
        QCOMPARE(escalier.size(), 3);
        QCOMPARE(escalier[0].toMap().value("profondeur").toInt(), 1);
        QCOMPARE(escalier[0].toMap().value("explorees").toLongLong(), 15);
        QVERIFY(escalier[0].toMap().value("terminee").toBool());
        QVERIFY(!escalier[2].toMap().value("terminee").toBool());
        QVERIFY(!etatIA().value("cherche").toBool());
    }

    void pauseSuspendLaRecherche()
    {
        demarrer();
        avancerA(5000);
        p_->mettreEnPause();
        avancerA(65000);
        QVERIFY(annonces().empty());
        p_->reprendre(true);
        avancerA(69999);
        QVERIFY(annonces().empty());
        avancerA(70000);
        QCOMPARE(annonces().size(), std::size_t{1});
    }

    void reponsePerimeeIgnoree()
    {
        demarrer();
        avancerA(5000);
        p_->mettreEnPause();
        p_->reprendre(false); // autre cible : la recherche du carré rouge ne vaut plus
        QCOMPARE(p_->cible().value("forme").toString(), QString("triangle"));
        avancerA(10000);
        QVERIFY(annonces().empty());
        QVERIFY(etatIA().value("cherche").toBool()); // nouvelle recherche, pour le triangle
        avancerA(15000);
        QVERIFY(annonces().empty());                 // position inconnue du faux solveur
        QVERIFY(etatIA().value("sansSolution").toBool());
    }

    void annonceTardiveIgnoree()
    {
        SolveurManuel manuel;
        demarrer(positionDeTest(), &manuel);
        QCOMPARE(manuel.ecouteurs.size(), std::size_t{1});
        annonce("9");
        avancerA(60000);
        QCOMPARE(p_->phase(), QString("demonstration"));
        manuel.terminer(0, Solution{recherchesDeTest()[0].solution.coups, true});
        QCOMPARE(annonces().size(), std::size_t{1});
        QCOMPARE(annonces()[0].joueur, 0);
        QCOMPARE(p_->message(), QString());
        QCOMPARE(p_->demonstrateur(), 0);
        p_.reset(); // avant le solveur local
    }

    void finPendantLaPauseAnnonceeALaReprise()
    {
        // Revue : une réponse déjà en route quand la pause commence ne doit pas être perdue.
        SolveurManuel manuel;
        demarrer(positionDeTest(), &manuel);
        avancerA(5000);
        p_->mettreEnPause();
        manuel.terminer(0, Solution{recherchesDeTest()[0].solution.coups, true});
        QVERIFY(annonces().empty());
        avancerA(8000);
        p_->reprendre(true);
        QCOMPARE(annonces().size(), std::size_t{1});
        QCOMPARE(annonces()[0].joueur, 1);
        QCOMPARE(annonces()[0].coups, 3);
        p_.reset();
    }

    void autreCibleIdentiqueRelanceLaRecherche()
    {
        // Revue : pile vide, « autre cible » rend la même cible ; l'IA doit chercher et annoncer de nouveau.
        demarrer(positionDeTest(), nullptr, {pileDeTest()[0]});
        avancerA(10000);
        QCOMPARE(annonces().size(), std::size_t{1});
        p_->mettreEnPause();
        p_->reprendre(false);
        QCOMPARE(p_->phase(), QString("reflexion"));
        QVERIFY(annonces().empty());
        avancerA(19999);
        QVERIFY(annonces().empty());
        avancerA(20000);
        QCOMPARE(annonces().size(), std::size_t{1});
        QCOMPARE(annonces()[0].joueur, 1);
    }

    void iaPasFinieATemps()
    {
        // Décision 20 : « Pas de solution trouvée à temps ».
        SolveurManuel manuel;
        demarrer(positionDeTest(), &manuel);
        QVERIFY(!p_->ia()->horsTemps());
        annonce("9");
        avancerA(60000);
        QCOMPARE(p_->phase(), QString("demonstration"));
        QVERIFY(etatIA().value("horsTemps").toBool());
        QVERIFY(p_->ia()->horsTemps());
        QVERIFY(!etatIA().value("sansSolution").toBool());
        p_.reset();
    }

    void verdictApresReponseTardiveDuSolveur()
    {
        // Revue : un vrai solveur peut répondre après le début du résultat ; le verdict doit être signalé.
        SolveurManuel manuel;
        demarrer(positionDeTest(), &manuel);
        annonce("3");
        avancerA(60000);
        p_->setRobotSelectionne("R");
        p_->deplacer("E");
        p_->deplacer("S");
        p_->deplacer("O");
        QCOMPARE(p_->phase(), QString("resultat"));
        QCOMPARE(p_->verdict(), QString());
        QSignalSpy spy(p_.get(), &ModelePartie::etatChanged);
        QVERIFY(!manuel.rappels.empty());
        manuel.rappels.back()(Solution{recherchesDeTest()[0].solution.coups, true});
        QCOMPARE(p_->verdict(), QString::fromUtf8("Optimal ✓"));
        QVERIFY(spy.count() >= 1);
        p_.reset();
    }

    void iaSansSolution()
    {
        EtatPartie depart = positionDeTest();
        depart.robots[3].position = Case{14, 13}; // inconnue du faux solveur
        demarrer(depart);
        avancerA(10000);
        QVERIFY(etatIA().value("sansSolution").toBool());
        QVERIFY(!etatIA().value("cherche").toBool());
        QVERIFY(annonces().empty());
        annonce("7");
        QCOMPARE(annonces().size(), std::size_t{1});
        QCOMPARE(p_->phase(), QString("sablier"));
    }

    void preuveAuResultat()
    {
        demarrer();
        annonce("3");
        avancerA(10000);                             // l'IA annonce 3 aussi, après Alice
        QCOMPARE(annonces().size(), std::size_t{2});
        QCOMPARE(p_->ia()->preuve(), QString());     // pas avant le résultat
        avancerA(60000);
        QCOMPARE(p_->demonstrateur(), 0);
        p_->setRobotSelectionne("R");
        p_->deplacer("E");
        p_->deplacer("S");
        p_->deplacer("O");
        QCOMPARE(p_->phase(), QString("resultat"));
        QCOMPARE(p_->ia()->preuve(),
                 QString::fromUtf8("Aucune solution en moins de 3 coups · 220 positions · 10,0 s · faux solveur"));
    }

    void iaDemontreSaSolution()
    {
        demarrer();
        avancerA(10000);                             // l'IA seule annonce 3
        avancerA(70000);                             // fin du sablier
        QCOMPARE(p_->phase(), QString("demonstration"));
        QCOMPARE(p_->demonstrateur(), 1);
        avancerA(70699);
        QCOMPARE(p_->nomenclature().size(), 0);
        avancerA(70700);
        QCOMPARE(p_->nomenclature().size(), 1);
        avancerA(71400);
        QCOMPARE(p_->nomenclature().size(), 2);
        avancerA(72100);
        QCOMPARE(p_->phase(), QString("resultat"));
        QCOMPARE(p_->gagnant(), 1);
        QCOMPARE(p_->nomenclature().size(), 3);
    }

    void iaOrienteSesRobots()
    {
        demarrer();
        avancerA(10000);
        avancerA(70000);
        avancerA(70700); // premier coup de l'IA : R Est
        ModeleRobots* r = p_->robots();
        QCOMPARE(r->data(r->index(0), ModeleRobots::Lettre).toString(), QString("R"));
        QCOMPARE(r->data(r->index(0), ModeleRobots::Sens).toString(), QString("E"));
    }

    void clavierInactifPendantDemoIA()
    {
        demarrer();
        avancerA(10000);
        avancerA(70000);                             // début de la démonstration
        avancerA(70700);                             // premier coup de l'IA joué
        QCOMPARE(p_->nomenclature().size(), 1);
        const QString avant = p_->robotSelectionne();
        QVERIFY(!p_->toucheAppuyee(Qt::Key_V, "v"));
        QVERIFY(!p_->toucheAppuyee(Qt::Key_Left, ""));
        QCOMPARE(p_->robotSelectionne(), avant);
        p_->setRobotSelectionne("V");                // un clic sur un robot ne joue pas non plus
        p_->deplacer("N");
        QCOMPARE(p_->nomenclature().size(), 1);
        QVERIFY(p_->toucheAppuyee(Qt::Key_Escape, ""));
        QVERIFY(p_->enPause());
        avancerA(75700);
        QCOMPARE(p_->nomenclature().size(), 1);
        QVERIFY(p_->toucheAppuyee(Qt::Key_Escape, ""));
        avancerA(76399);
        QCOMPARE(p_->nomenclature().size(), 1);
        avancerA(76400);
        QCOMPARE(p_->nomenclature().size(), 2);
    }

    void abandonIgnorePendantDemoIA()
    {
        // Vu sur les captures : « Abandonner » restait offert aux humains pendant la démonstration de l'IA.
        demarrer();
        avancerA(10000);
        avancerA(70000);
        QVERIFY(p_->demonstrationParIA());
        p_->abandonner();
        QCOMPARE(p_->phase(), QString("demonstration"));
        QCOMPARE(p_->demonstrateur(), 1);
    }

    void verdictOptimal()
    {
        demarrer();
        annonce("3");
        avancerA(60000);
        p_->setRobotSelectionne("R");
        p_->deplacer("E");
        p_->deplacer("S");
        QCOMPARE(p_->verdict(), QString());          // pas avant le résultat
        p_->deplacer("O");
        QCOMPARE(p_->phase(), QString("resultat"));
        QCOMPARE(p_->verdict(), QString::fromUtf8("Optimal ✓"));
    }

    void verdictPasOptimal()
    {
        // Sans IA : sinon elle annoncerait 3 et démontrerait avant Alice.
        jeu_ = std::make_unique<FausseLogique>(positionDeTest(), pileDeTest(), [this] { return t_; });
        p_ = std::make_unique<ModelePartie>(*jeu_, *solveur_, false);
        p_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        annonce("5");
        avancerA(60000);
        QCOMPARE(p_->phase(), QString("demonstration"));
        p_->setRobotSelectionne("V");                // deux coups du vert qui ne gênent pas le rouge
        p_->deplacer("N");
        p_->deplacer("S");
        p_->setRobotSelectionne("R");
        p_->deplacer("E");
        p_->deplacer("S");
        p_->deplacer("O");
        QCOMPARE(p_->phase(), QString("resultat"));
        QCOMPARE(p_->verdict(), QString("Optimum : 3 coups"));
    }

    void quitterArreteLesRecherches()
    {
        demarrer();
        avancerA(5000);
        p_->quitterPartie();
        avancerA(30000);
        QVERIFY(annonces().empty());
    }
};

QTEST_GUILESS_MAIN(TestModeleIA)
#include "tst_modele_ia.moc"
