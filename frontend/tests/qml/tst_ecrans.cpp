// Tests des écrans QML, hors écran : on charge chaque écran avec de vrais modèles, on envoie de vraies
// touches ou de vrais clics, et tout message d'avertissement QML fait échouer le test.
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSettings>
#include <QTemporaryDir>
#include <QtQml/qqmlextensionplugin.h>
#include <QtTest>

#include "adaptateurs/fausse_logique/fausse_logique.hpp"
#include "adaptateurs/fausse_logique/faux_solveur.hpp"
#include "presentation/modele_partie.hpp"
#include "presentation/modele_preparation.hpp"

Q_IMPORT_QML_PLUGIN(RasendeRoboterPlugin)

namespace {

QStringList avertissements;

// Cherche un élément par son objectName dans l'arbre visuel (les délégués d'un Repeater n'ont pas
// toujours l'écran pour parent QObject, donc findChild ne suffit pas).
QQuickItem* trouver(QQuickItem* racine, const QString& nom)
{
    if (racine->objectName() == nom)
        return racine;
    for (QQuickItem* enfant : racine->childItems())
        if (QQuickItem* r = trouver(enfant, nom))
            return r;
    return nullptr;
}

void collecter(QtMsgType type, const QMessageLogContext&, const QString& message)
{
    if (type != QtDebugMsg && type != QtInfoMsg && !message.contains("font", Qt::CaseInsensitive))
        avertissements.append(message);
}

} // namespace

class TestEcrans : public QObject {
    Q_OBJECT

    QTemporaryDir dossier_;
    std::int64_t t_ = 0;
    std::unique_ptr<rr::FausseLogique> jeu_;
    rr::FauxSolveur solveur_;
    std::unique_ptr<ModelePartie> partie_;
    std::unique_ptr<ModelePreparation> preparation_;
    std::unique_ptr<QQmlEngine> moteur_;
    std::unique_ptr<QQuickWindow> fenetre_;
    QQuickItem* ecran_ = nullptr;

    // Crée l'écran `nom` du module dans une fenêtre hors écran, avec les modèles en propriétés.
    QQuickItem* charger(const char* nom, const QVariantMap& proprietes)
    {
        QQmlComponent composant(moteur_.get(), "RasendeRoboter", nom);
        QObject* objet = composant.createWithInitialProperties(proprietes);
        if (!objet)
            qWarning() << composant.errorString();
        auto* item = qobject_cast<QQuickItem*>(objet);
        if (!item)
            return nullptr;
        item->setParentItem(fenetre_->contentItem());
        item->setSize(fenetre_->size());
        fenetre_->show();
        fenetre_->requestActivate();
        if (!QTest::qWaitForWindowExposed(fenetre_.get()))
            qWarning() << "fenêtre de test non exposée";
        item->forceActiveFocus();
        return item;
    }

    void touche(Qt::Key code) { QTest::keyClick(fenetre_.get(), code); }

    void texte(const QString& s)
    {
        for (QChar c : s)
            QTest::keyClick(fenetre_.get(), c.toLatin1());
    }

private slots:
    void initTestCase()
    {
        QVERIFY(dossier_.isValid());
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dossier_.path());
        qInstallMessageHandler(collecter);
    }

    void init()
    {
        avertissements.clear();
        t_ = 0;
        jeu_ = std::make_unique<rr::FausseLogique>(rr::positionDeTest(), rr::pileDeTest(), [this] { return t_; });
        partie_ = std::make_unique<ModelePartie>(*jeu_, solveur_, false);
        preparation_ = std::make_unique<ModelePreparation>();
        moteur_ = std::make_unique<QQmlEngine>();
        fenetre_ = std::make_unique<QQuickWindow>();
        fenetre_->resize(1280, 800);
    }

    void cleanup()
    {
        delete ecran_;
        ecran_ = nullptr;
        fenetre_.reset();
        moteur_.reset();
        QVERIFY2(avertissements.isEmpty(), qPrintable(avertissements.join('\n')));
    }

    void accueilSeChargeSansAvertissement()
    {
        ecran_ = charger("EcranAccueil", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
    }

    void preparationCaptureUneTouche()
    {
        ecran_ = charger("EcranPreparation", {{"preparation", QVariant::fromValue(preparation_.get())}});
        QVERIFY(ecran_);
        auto* champ = trouver(ecran_, "touche0");
        QVERIFY(champ);
        champ->forceActiveFocus();
        texte("s");
        QCOMPARE(preparation_->touches().first(), QString("S"));
    }

    void partieAnnonceAuClavier()
    {
        partie_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        texte("s");
        touche(Qt::Key_7);
        touche(Qt::Key_Return);
        QCOMPARE(partie_->phase(), QString("sablier"));
        QCOMPARE(partie_->tempsRestantMs(), 60000);
    }

    void partieEnDemonstrationPuisResultat()
    {
        partie_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        texte("s");
        touche(Qt::Key_3);
        touche(Qt::Key_Return);
        t_ = 61000;
        partie_->actualiser();
        QCOMPARE(partie_->phase(), QString("demonstration"));
        texte("r");
        touche(Qt::Key_Right);
        touche(Qt::Key_Down);
        touche(Qt::Key_Left);
        QCOMPARE(partie_->phase(), QString("resultat"));
        QCOMPARE(partie_->gagnant(), 0);
        touche(Qt::Key_Return);
        QCOMPARE(partie_->numeroManche(), 2);
    }

    void pauseVoileLePlanEtEchapReprend()
    {
        partie_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        QQuickItem* voile = trouver(ecran_, "pause");
        QVERIFY(voile);
        QVERIFY(!voile->isVisible());
        touche(Qt::Key_Escape);
        QVERIFY(partie_->enPause());
        QVERIFY(voile->isVisible());
        touche(Qt::Key_Escape);
        QVERIFY(!partie_->enPause());
        QVERIFY(!voile->isVisible());
    }

    void finDePartieSeCharge()
    {
        partie_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 1);
        ecran_ = charger("EcranFinPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
    }
};

QTEST_MAIN(TestEcrans)
#include "tst_ecrans.moc"
