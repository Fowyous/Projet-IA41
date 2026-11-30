// Tests du modèle de l'Atelier (décisions 24 et 37) : position, modifications, référence.
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QtTest>

#include "presentation/langue.hpp"

#include "../commun/planificateur_manuel.hpp"
#include "adaptateurs/fausse_logique/fausse_logique.hpp"
#include "adaptateurs/fausse_logique/faux_solveur.hpp"
#include "adaptateurs/fausse_logique/position_de_test.hpp"
#include "presentation/modele_atelier.hpp"

using namespace rr;

class TestModeleAtelier : public QObject {
    Q_OBJECT

    PlanificateurManuel temps_;
    std::unique_ptr<FausseLogique> jeu_;
    std::unique_ptr<FauxSolveur> solveur_;
    std::unique_ptr<ModeleAtelier> a_;

    Case caseDe(char lettreRobot)
    {
        for (const Robot& r : a_->position().robots)
            if (lettre(r.couleur) == lettreRobot)
                return r.position;
        return {-1, -1};
    }
    static QVariantMap carte(int c, int l) { return {{"colonne", c}, {"ligne", l}}; }
    static QString fichier()
    {
        return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/planches.json";
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);                 // jamais les fichiers de l'utilisateur
        installerTraduction(*QCoreApplication::instance(), "fr"); // pluriels français
    }

    void init()
    {
        QFile::remove(fichier());
        QFile::remove(fichier() + ".abime");
        QDir(fichier()).removeRecursively();
        temps_ = PlanificateurManuel{};
        a_.reset();
        jeu_ = std::make_unique<FausseLogique>();
        solveur_ = std::make_unique<FauxSolveur>(temps_.planificateur());
        a_ = std::make_unique<ModeleAtelier>(*jeu_, *solveur_);
    }

    void departSurLePremierTirage()
    {
        QVERIFY(a_->position() == recherchesDeTest()[0].depart);
        QCOMPARE(a_->reference(), QString("99-12A53CDD-RK53"));
        QCOMPARE(a_->cibles().size(), 17);
        QCOMPARE(a_->cible().value("forme").toString(), QString("carre"));
    }

    void tirerChangeDePosition()
    {
        QSignalSpy spy(a_.get(), &ModeleAtelier::positionChanged);
        a_->tirer();
        QVERIFY(a_->position() == recherchesDeTest()[1].depart);
        QVERIFY(spy.count() >= 1);
    }

    void collerReference()
    {
        const QString ref = QString::fromStdString(jeu_->reference(recherchesDeTest()[2].depart));
        QVERIFY(a_->collerReference(ref));
        QVERIFY(a_->position() == recherchesDeTest()[2].depart);
        QCOMPARE(a_->refus(), QString());
    }

    void referenceInvalideRefusee()
    {
        QVERIFY(!a_->collerReference("bonjour"));
        QCOMPARE(a_->refus(), QString::fromUtf8("Référence illisible."));
        QVERIFY(a_->position() == recherchesDeTest()[0].depart);
    }

    void refusSuitLaLangue()
    {
        // La langue change dans les Paramètres (décision 41) : le refus déjà affiché suit.
        const auto remettre = qScopeGuard([] { installerTraduction(*QCoreApplication::instance(), "fr"); });
        QVERIFY(!a_->collerReference("bonjour"));
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "en"));
        QCOMPARE(a_->refus(), QString("Unreadable reference."));
    }

    void placerParClic()
    {
        a_->choisirRobot("R");
        QCOMPARE(a_->robotSelectionne(), QString("R"));
        QVERIFY(a_->cliquerCase(0, 0));
        QVERIFY(caseDe('R') == (Case{0, 0}));
        QVERIFY(a_->reference() != QString("99-12A53CDD-RK53"));
        QCOMPARE(a_->robotSelectionne(), QString());
        QVERIFY(!a_->cliquerCase(4, 4)); // plus de robot choisi
    }

    void choisirDeuxFoisDeselectionne()
    {
        a_->choisirRobot("B");
        a_->choisirRobot("B");
        QCOMPARE(a_->robotSelectionne(), QString());
    }

    void placementRefuseGardeLaPosition()
    {
        QVERIFY(!a_->placerRobot("V", 2, 1));
        QCOMPARE(a_->refus(), QString::fromUtf8("Case déjà occupée."));
        QCOMPARE(a_->caseRefus(), carte(2, 1));
        QVERIFY(caseDe('V') == (Case{5, 10}));
        QVERIFY(a_->placerRobot("V", 0, 15)); // une modification acceptée efface le refus
        QCOMPARE(a_->refus(), QString());
        QVERIFY(a_->caseRefus().isEmpty());
    }

    void refusDeLaLogiqueTraduit()
    {
        // La logique refuse par un code (B7) ; le texte suit la langue, la case en cause reste.
        const auto remettre = qScopeGuard([] { installerTraduction(*QCoreApplication::instance(), "fr"); });
        QVERIFY(!a_->placerRobot("V", 2, 1));
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "en"));
        QCOMPARE(a_->refus(), QString("Square already occupied."));
        QCOMPARE(a_->caseRefus(), carte(2, 1));
    }

    void choisirCible()
    {
        a_->choisirCible(1);
        QCOMPARE(a_->cible().value("colonne").toInt(), 12);
        QCOMPARE(a_->cible().value("ligne").toInt(), 6);
        QCOMPARE(a_->cible().value("forme").toString(), QString("triangle"));
        a_->choisirCible(9); // hors liste : ignoré
        QCOMPARE(a_->cible().value("forme").toString(), QString("triangle"));
    }

    void clavierCurseur()
    {
        QVERIFY(a_->toucheAppuyee(Qt::Key_J, "j"));
        QCOMPARE(a_->curseur(), carte(13, 13));
        a_->toucheAppuyee(Qt::Key_Left, "");
        a_->toucheAppuyee(Qt::Key_Left, "");
        a_->toucheAppuyee(Qt::Key_Up, "");
        QCOMPARE(a_->curseur(), carte(11, 12));
        QVERIFY(caseDe('J') == (Case{13, 13})); // rien ne bouge avant Entrée
        QVERIFY(a_->toucheAppuyee(Qt::Key_Return, "\r"));
        QVERIFY(caseDe('J') == (Case{11, 12}));
        QVERIFY(a_->curseur().isEmpty());

        a_->toucheAppuyee(Qt::Key_R, "r");
        a_->toucheAppuyee(Qt::Key_Down, "");
        QVERIFY(a_->toucheAppuyee(Qt::Key_Escape, ""));
        QVERIFY(a_->curseur().isEmpty());
        QCOMPARE(a_->robotSelectionne(), QString());
        QVERIFY(caseDe('R') == (Case{2, 1}));

        a_->toucheAppuyee(Qt::Key_R, "r"); // bord du plateau
        a_->toucheAppuyee(Qt::Key_Up, "");
        a_->toucheAppuyee(Qt::Key_Up, "");
        QCOMPARE(a_->curseur(), carte(2, 0));
    }

    void resoudreMontreLEscalierEnDirect()
    {
        QVERIFY(a_->collerReference(QString::fromStdString(jeu_->reference(recherchesDeTest()[2].depart))));
        a_->resoudre();
        QVERIFY(a_->enRecherche());
        temps_.avancerA(1000);
        QCOMPARE(a_->escalier().size(), 3);
        QVERIFY(a_->explorees() > 0);
        QVERIFY(a_->solution().isEmpty());          // la solution n'apparaît qu'à la fin
        temps_.avancerA(3000);
        QVERIFY(!a_->enRecherche());
        QCOMPARE(a_->escalier().size(), 7);
        QCOMPARE(a_->solution().size(), 7);
        QCOMPARE(a_->solution().last().toMap().value("lettre").toString(), QString("V")); // … V Sud
        QVERIFY2(a_->preuve().startsWith(QString::fromUtf8("Aucune solution en moins de 7 coups")),
                 qPrintable(a_->preuve()));
        QVERIFY(!a_->sansSolution());
    }

    void preuveSuitLaLangue()
    {
        // La langue change dans les Paramètres (décision 41) : la preuve déjà affichée suit, nombres compris.
        const auto remettre = qScopeGuard([] { installerTraduction(*QCoreApplication::instance(), "fr"); });
        QVERIFY(a_->collerReference(QString::fromStdString(jeu_->reference(recherchesDeTest()[2].depart))));
        a_->resoudre();
        temps_.avancerA(4000);
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "en"));
        QVERIFY2(a_->preuve().startsWith("No solution in fewer than 7 moves"), qPrintable(a_->preuve()));
    }

    void modifierArreteLaRecherche()
    {
        a_->resoudre();
        temps_.avancerA(1000);
        QVERIFY(a_->enRecherche());
        QVERIFY(a_->placerRobot("V", 0, 15));
        QVERIFY(!a_->enRecherche());
        QVERIFY(a_->escalier().isEmpty());
        temps_.avancerA(3000);
        QVERIFY(a_->solution().isEmpty());           // jamais la solution d'une autre position
        QVERIFY(a_->escalier().isEmpty());
        QCOMPARE(a_->preuve(), QString());
    }

    void positionInconnue()
    {
        QVERIFY(a_->placerRobot("V", 0, 15));
        a_->resoudre();
        temps_.avancerA(3000);
        QVERIFY(!a_->enRecherche());
        QVERIFY(a_->sansSolution());
        QVERIFY(a_->solution().isEmpty());
    }

    void relancerRemplace()
    {
        a_->resoudre();
        temps_.avancerA(1000);
        a_->resoudre();                               // la première recherche est abandonnée
        temps_.avancerA(3000);
        QVERIFY(a_->enRecherche());
        temps_.avancerA(4000);
        QVERIFY(!a_->enRecherche());
        QCOMPARE(a_->solution().size(), 3);
    }

    void enregistrerPuisOuvrir()
    {
        QVERIFY(a_->enregistrer(QString::fromUtf8("Démo 1")));
        QCOMPARE(a_->planches(), QStringList{QString::fromUtf8("Démo 1")});
        a_->tirer();
        QVERIFY(a_->position() != recherchesDeTest()[0].depart);
        QVERIFY(a_->ouvrir(QString::fromUtf8("Démo 1")));
        QVERIFY(a_->position() == recherchesDeTest()[0].depart);
        QVERIFY(!a_->ouvrir("inconnue"));
    }

    void relueParUnNouveauModele()
    {
        a_->tirer();
        QVERIFY(a_->enregistrer("A"));
        ModeleAtelier autre(*jeu_, *solveur_);
        QCOMPARE(autre.planches(), QStringList{"A"});
        QVERIFY(autre.ouvrir("A"));
        QVERIFY(autre.position() == recherchesDeTest()[1].depart);
    }

    void memeNomRemplace()
    {
        QVERIFY(a_->enregistrer("A"));
        a_->tirer();
        QVERIFY(a_->enregistrer("A"));
        QCOMPARE(a_->planches(), QStringList{"A"});
        a_->tirer();
        QVERIFY(a_->ouvrir("A"));
        QVERIFY(a_->position() == recherchesDeTest()[1].depart);
    }

    void nomVideRefuse()
    {
        QVERIFY(!a_->enregistrer("  "));
        QCOMPARE(a_->refus(), QString::fromUtf8("Donnez un nom à la planche."));
        QVERIFY(a_->planches().isEmpty());
    }

    void supprimer()
    {
        QVERIFY(a_->enregistrer("A"));
        QVERIFY(a_->enregistrer("B"));
        a_->supprimer("A");
        QCOMPARE(a_->planches(), QStringList{"B"});
        ModeleAtelier relu(*jeu_, *solveur_);
        QCOMPARE(relu.planches(), QStringList{"B"});
    }

    void bibliothequeAbimee()
    {
        QDir().mkpath(QFileInfo(fichier()).path());
        QFile f(fichier());
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{pas du json");
        f.close();
        ModeleAtelier abime(*jeu_, *solveur_);
        QVERIFY(abime.planches().isEmpty());
        QVERIFY(abime.enregistrer("Neuve"));
        // Revue : le fichier abîmé est gardé à côté avant d'être réécrit.
        QFile copie(fichier() + ".abime");
        QVERIFY(copie.open(QIODevice::ReadOnly));
        QCOMPARE(copie.readAll(), QByteArray("{pas du json"));
        ModeleAtelier relu(*jeu_, *solveur_);
        QCOMPARE(relu.planches(), QStringList{"Neuve"});
    }

    void triSansCasse()
    {
        for (const char* n : {"b", "A", "c"})
            QVERIFY(a_->enregistrer(n));
        QCOMPARE(a_->planches(), (QStringList{"A", "b", "c"}));
    }

    void modificationSansChangementGardeLeResultat()
    {
        // Revue : reposer un robot sur sa case, ou recliquer la cible choisie, n'efface pas le résultat de l'IA.
        a_->resoudre();
        temps_.avancerA(3000);
        QCOMPARE(a_->solution().size(), 3);
        QVERIFY(a_->placerRobot("R", 2, 1));
        a_->choisirCible(0);
        a_->toucheAppuyee(Qt::Key_J, "j");
        a_->toucheAppuyee(Qt::Key_Return, "\r");
        QCOMPARE(a_->solution().size(), 3);
        QVERIFY(!a_->preuve().isEmpty());
    }

    void cibleAuClavier()
    {
        // Décision 33 : tout au clavier. La touche C passe à la cible suivante du plateau.
        QVERIFY(a_->toucheAppuyee(Qt::Key_C, "c"));
        QCOMPARE(a_->cible().value("forme").toString(), QString("triangle"));
        a_->toucheAppuyee(Qt::Key_C, "c");
        a_->toucheAppuyee(Qt::Key_C, "c");
        QCOMPARE(a_->cible().value("forme").toString(), QString("hexagone"));
        for (int k = 0; k < 14; ++k) // 17 cibles sur le plateau complet
            a_->toucheAppuyee(Qt::Key_C, "c");
        QCOMPARE(a_->cible().value("forme").toString(), QString("carre")); // on revient à la première
        QCOMPARE(a_->cible().value("colonne").toInt(), 3);
    }

    void planchesRefuseesConservees()
    {
        // Revue : une planche refusée par la logique (par exemple après la jonction) n'est jamais effacée.
        QVERIFY(a_->enregistrer("Valide"));
        QFile f(fichier());
        QVERIFY(f.open(QIODevice::ReadOnly));
        QJsonArray tableau = QJsonDocument::fromJson(f.readAll()).array();
        f.close();
        QJsonObject refusee = tableau.at(0).toObject();
        refusee["nom"] = "Refusee";
        QJsonObject position = refusee["position"].toObject();
        QJsonArray robots = position["robots"].toArray();
        QJsonObject r = robots.at(0).toObject();
        r["colonne"] = 7;
        r["ligne"] = 7; // bloc central
        robots.replace(0, r);
        position["robots"] = robots;
        refusee["position"] = position;
        tableau.append(refusee);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QJsonDocument(tableau).toJson());
        f.close();

        ModeleAtelier relu(*jeu_, *solveur_);
        QCOMPARE(relu.planches(), QStringList{"Valide"});
        QVERIFY(relu.enregistrer("Autre"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QJsonArray apres = QJsonDocument::fromJson(f.readAll()).array();
        QCOMPARE(apres.size(), 3);
        bool trouvee = false;
        for (const QJsonValue& v : apres)
            trouvee = trouvee || v.toObject().value("nom").toString() == "Refusee";
        QVERIFY(trouvee);
    }

    void ecritureImpossibleSignalee()
    {
        // Revue : si le fichier ne peut pas être écrit, on le dit au lieu de faire comme si c'était enregistré.
        QVERIFY(QDir().mkpath(fichier())); // un dossier à la place du fichier
        QVERIFY(!a_->enregistrer("A"));
        QCOMPARE(a_->refus(), QString::fromUtf8("Impossible d'enregistrer la bibliothèque."));
        QDir(fichier()).removeRecursively();
    }

    void atelierTire2013()
    {
        QCOMPARE(a_->edition(), QString("1999"));
        a_->tirer("2013");
        QCOMPARE(a_->edition(), QString("2013"));
        QCOMPARE(a_->robots()->rowCount(), 5);
        QCOMPARE(a_->diagonales().size(), 4);
        const QVariantMap d = a_->diagonales().first().toMap();
        QVERIFY(d.contains("colonne") && d.contains("ligne") && d.contains("lettre") && d.contains("montante"));
        a_->tirer();
        QCOMPARE(a_->edition(), QString("2013")); // l'édition courante est gardée
        a_->tirer("1999");
        QCOMPARE(a_->robots()->rowCount(), 4);
        QVERIFY(a_->diagonales().isEmpty());
    }

    void planche2013AllerRetour()
    {
        a_->tirer("2013");
        QVERIFY(a_->enregistrer("Deux mille treize"));
        a_->tirer("1999");
        QVERIFY(a_->ouvrir("Deux mille treize"));
        QVERIFY(a_->position() == positionDeTest2013());
        QCOMPARE(a_->edition(), QString("2013"));
    }

    void solutionPorteLesCoudes()
    {
        a_->resoudre();
        temps_.avancerA(3000);
        QVERIFY(!a_->solution().isEmpty());
        for (const QVariant& c : a_->solution()) {
            QVERIFY(c.toMap().contains("coudes"));
            QVERIFY(c.toMap().value("coudes").toList().isEmpty()); // la doublure ne dévie personne
        }
    }

    void atelierPlacementNeChangePasLeSens()
    {
        ModeleRobots* r = a_->robots();
        QVERIFY(a_->placerRobot("V", 0, 15));
        for (int i = 0; i < r->rowCount(); ++i)
            QCOMPARE(r->data(r->index(i), ModeleRobots::Sens).toString(), QString("N"));
        a_->tirer("2013");
        QCOMPARE(r->rowCount(), 5);
        for (int i = 0; i < r->rowCount(); ++i)
            QCOMPARE(r->data(r->index(i), ModeleRobots::Sens).toString(), QString("N"));
    }

    void toucheIgnoreeSansRobot()
    {
        QVERIFY(!a_->toucheAppuyee(Qt::Key_Left, ""));
        QVERIFY(!a_->toucheAppuyee(Qt::Key_Return, "\r"));
        QVERIFY(!a_->toucheAppuyee(Qt::Key_X, "x"));
    }
};

QTEST_GUILESS_MAIN(TestModeleAtelier)
#include "tst_modele_atelier.moc"
