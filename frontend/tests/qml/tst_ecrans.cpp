// Tests des écrans QML, hors écran : on charge chaque écran avec de vrais modèles, on envoie de vraies
// touches ou de vrais clics, et tout message d'avertissement QML fait échouer le test.
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlExpression>
#include <cmath>
#include <QQuickItem>
#include <QQuickWindow>
#include <QFont>
#include <QStandardPaths>
#include <QStyleHints>
#include <QSettings>
#include <QTemporaryDir>
#include <QtQml/qqmlextensionplugin.h>
#include <QtTest>

#include "../commun/planificateur_manuel.hpp"
#include "adaptateurs/fausse_logique/fausse_logique.hpp"
#include "adaptateurs/fausse_logique/faux_solveur.hpp"
#include "presentation/langue.hpp"
#include "presentation/modele_atelier.hpp"
#include "presentation/modele_parametres.hpp"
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

// Relève les éléments visibles qui sortent du cadre (coordonnées de la scène). Le contenu d'un élément
// nommé « defilement » peut dépasser verticalement : il est découpé et on le fait défiler.
void horsCadre(QQuickItem* item, const QRectF& cadre, bool vertical, QStringList& fautes)
{
    if (!item->isVisible() || item->opacity() <= 0)
        return;
    const QRectF r = item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
    if (item->width() > 0 && item->height() > 0) {
        const bool horsX = r.left() < cadre.left() - 1 || r.right() > cadre.right() + 1;
        const bool horsY = vertical && (r.top() < cadre.top() - 1 || r.bottom() > cadre.bottom() + 1);
        if (horsX || horsY)
            fautes.append(QString("%1 \"%2\" (%3,%4 %5x%6)")
                              .arg(QString::fromLatin1(item->metaObject()->className()), item->objectName())
                              .arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height()));
    }
    const bool encoreVertical = vertical && item->objectName() != QLatin1String("defilement");
    for (QQuickItem* enfant : item->childItems())
        horsCadre(enfant, cadre, encoreVertical, fautes);
}

void collecter(QtMsgType type, const QMessageLogContext&, const QString& message)
{
    if (type != QtDebugMsg && type != QtInfoMsg)
        avertissements.append(message);
}

// Contraste WCAG 2.x entre deux couleurs opaques.
double contraste(const QColor& a, const QColor& b)
{
    const auto lum = [](const QColor& c) {
        const auto f = [](double v) { return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
        return 0.2126 * f(c.redF()) + 0.7152 * f(c.greenF()) + 0.0722 * f(c.blueF());
    };
    const double x = lum(a), y = lum(b);
    return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
}

// Contraste de l'encre posée avec une opacité donnée, sur le pire des deux fonds (papier ou fond de fenêtre).
double contrasteEncre(const QColor& encre, double opacite, const QColor& papier, const QColor& fond)
{
    const auto sur = [&](const QColor& dessous) {
        const QColor vu = QColor::fromRgbF(opacite * encre.redF() + (1 - opacite) * dessous.redF(),
                                           opacite * encre.greenF() + (1 - opacite) * dessous.greenF(),
                                           opacite * encre.blueF() + (1 - opacite) * dessous.blueF());
        return contraste(vu, dessous);
    };
    return std::min(sur(papier), sur(fond));
}

// Relève les textes visibles et actifs à l'encre dont l'opacité cumulée les rend illisibles (WCAG 1.4.3 : 4,5:1).
// Les éléments désactivés (« bientôt ») en sont exemptés par la norme.
void textesPales(QQuickItem* item, double opacite, const QColor& encre, const QColor& papier, const QColor& fond,
                 QStringList& fautes)
{
    if (!item->isVisible() || !item->isEnabled())
        return;
    opacite *= item->opacity();
    if (item->inherits("QQuickText") && !item->property("text").toString().isEmpty()) {
        const QColor c = item->property("color").value<QColor>();
        const bool aLEncre = c.red() == encre.red() && c.green() == encre.green() && c.blue() == encre.blue();
        const double r = contrasteEncre(encre, opacite * c.alphaF(), papier, fond);
        if (aLEncre && r < 4.5)
            fautes.append(QString("« %1 » : %2:1").arg(item->property("text").toString()).arg(r, 0, 'f', 2));
    }
    for (QQuickItem* enfant : item->childItems())
        textesPales(enfant, opacite, encre, papier, fond, fautes);
}

} // namespace

class TestEcrans : public QObject {
    Q_OBJECT

    QTemporaryDir dossier_;
    std::int64_t t_ = 0;
    std::unique_ptr<rr::FausseLogique> jeu_;
    PlanificateurManuel temps_;
    rr::FauxSolveur solveur_{temps_.planificateur()};
    std::unique_ptr<ModelePartie> partie_;
    std::unique_ptr<ModelePreparation> preparation_;
    std::unique_ptr<ModeleAtelier> atelier_;
    std::unique_ptr<ModeleParametres> parametres_;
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

    // Fait avancer le temps de partie et celui du faux solveur ensemble.
    void avancerA(std::int64_t ms)
    {
        t_ = ms;
        temps_.avancerA(ms);
        partie_->actualiser();
    }

    void partieContreIA()
    {
        partie_->nouvellePartie({"Alice", QString::fromUtf8("IA · moyen")}, {"S", ""}, "classique", 0, {"", "moyen"});
    }

    // Marches de l'escalier visibles à l'écran.
    int marchesVisibles()
    {
        int n = 0;
        for (int i = 0; i < 20; ++i)
            if (QQuickItem* m = trouver(ecran_, QString("marche%1").arg(i)); m && m->isVisible())
                ++n;
        return n;
    }

    void texte(const QString& s)
    {
        for (QChar c : s)
            QTest::keyClick(fenetre_.get(), c.toLatin1());
    }

    // Tout ce que contient une carte de réglage doit rester à l'intérieur de la carte.
    static void cartesFermees(QQuickItem* item, QStringList& fautes, int& cartes, const char* classe = "CarteReglage")
    {
        if (!item->isVisible())
            return;
        if (QByteArray(item->metaObject()->className()).startsWith(classe)) {
            ++cartes;
            horsCadre(item, item->mapRectToScene(QRectF(0, 0, item->width(), item->height())), true, fautes);
            return;
        }
        for (QQuickItem* enfant : item->childItems())
            cartesFermees(enfant, fautes, cartes, classe);
    }

    bool cliquerSur(const char* nom)
    {
        QQuickItem* bouton = trouver(ecran_, nom);
        if (!bouton)
            return false;
        QTest::mouseClick(fenetre_.get(), Qt::LeftButton, Qt::NoModifier,
                          bouton->mapToScene(QPointF(bouton->width() / 2, bouton->height() / 2)).toPoint());
        return true;
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true); // la bibliothèque de planches des tests, pas celle de l'utilisateur
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "fr")); // pluriels français (décision 40)
        QVERIFY(dossier_.isValid());
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dossier_.path());
        qInstallMessageHandler(collecter);
    }

    void init()
    {
        avertissements.clear();
        t_ = 0;
        temps_ = PlanificateurManuel{};
        jeu_ = std::make_unique<rr::FausseLogique>(rr::positionDeTest(), rr::pileDeTest(), [this] { return t_; });
        partie_ = std::make_unique<ModelePartie>(*jeu_, solveur_, false);
        preparation_ = std::make_unique<ModelePreparation>();
        QSettings(QSettings::IniFormat, QSettings::UserScope, "RasendeRoboter", "Frontend").remove("parametres");
        parametres_ = std::make_unique<ModeleParametres>("fr");
        atelier_.reset();
        QFile::remove(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/planches.json");
        atelier_ = std::make_unique<ModeleAtelier>(*jeu_, solveur_);
        moteur_ = std::make_unique<QQmlEngine>();
        fenetre_ = std::make_unique<QQuickWindow>();
        fenetre_->resize(1280, 800);
    }

    void cleanup()
    {
        installerTraduction(*QCoreApplication::instance(), "fr"); // même si un test en anglais a échoué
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

    void editionChoisieSurLesVignettes()
    {
        ecran_ = charger("EcranPreparation", {{"preparation", QVariant::fromValue(preparation_.get())}});
        QVERIFY(ecran_);
        QVERIFY(cliquerSur("edition2013"));
        QCOMPARE(preparation_->edition(), QString("2013"));
        QVERIFY(cliquerSur("edition2013")); // recliquer la vignette choisie la laisse choisie
        QVERIFY(trouver(ecran_, "edition2013")->property("checked").toBool());
        QVERIFY(!trouver(ecran_, "edition1999")->property("checked").toBool());
        QVERIFY(cliquerSur("edition1999"));
        QCOMPARE(preparation_->edition(), QString("1999"));
        QVERIFY(trouver(ecran_, "edition1999")->property("checked").toBool());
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

    void preparationLignesUtilisables_data()
    {
        QTest::addColumn<QSize>("taille");
        QTest::newRow("800x600") << QSize(800, 600);
        QTest::newRow("1280x800") << QSize(1280, 800);
    }

    void preparationLignesUtilisables()
    {
        QFETCH(QSize, taille);
        fenetre_->resize(taille);
        ecran_ = charger("EcranPreparation", {{"preparation", QVariant::fromValue(preparation_.get())}});
        QVERIFY(ecran_);
        QQuickItem* p0 = trouver(ecran_, "prenom0");
        QQuickItem* p1 = trouver(ecran_, "prenom1");
        QVERIFY(p0 && p1);
        QVERIFY2(p0->width() > 100, qPrintable(QString::number(p0->width())));
        QVERIFY(p1->mapToScene({0, 0}).y() > p0->mapToScene({0, 0}).y());
        QStringList fautes;
        horsCadre(ecran_, QRectF(0, 0, taille.width(), taille.height()), true, fautes);
        QVERIFY2(fautes.isEmpty(), qPrintable(fautes.join('\n')));
    }

    void cartoucheResteDansLaFenetre_data()
    {
        QTest::addColumn<QSize>("taille");
        QTest::addColumn<int>("joueurs");
        QTest::addColumn<bool>("demonstration");
        QTest::addColumn<int>("ia");
        for (QSize t : {QSize(800, 600), QSize(1280, 800)}) {
            for (int n : {2, 8})
                for (bool d : {false, true})
                    QTest::addRow("%dx%d, %d joueurs, %s", t.width(), t.height(), n, d ? "demonstration" : "pave")
                        << t << n << d << 0;
            // Avec des IA : après leur annonce, l'escalier est affiché (le cas le plus haut).
            QTest::addRow("%dx%d, 1 humain et 1 IA", t.width(), t.height()) << t << 2 << false << 1;
            QTest::addRow("%dx%d, 2 humains et 6 IA", t.width(), t.height()) << t << 8 << false << 6;
        }
    }

    void cartoucheResteDansLaFenetre()
    {
        QFETCH(QSize, taille);
        QFETCH(int, joueurs);
        QFETCH(bool, demonstration);
        QFETCH(int, ia);
        QStringList prenoms, touches, niveaux;
        for (int i = 0; i < joueurs; ++i) {
            const bool estIA = i >= joueurs - ia;
            prenoms << (estIA ? QString::fromUtf8("IA %1 · difficile").arg(i) : QString("Joueur %1").arg(i + 1));
            touches << (estIA ? QString() : QString(QChar('A' + i)));
            niveaux << (estIA ? QString("difficile") : QString());
        }
        partie_->nouvellePartie(prenoms, touches, "classique", 0, niveaux);
        fenetre_->resize(taille);
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        if (demonstration) {
            partie_->ouvrirSaisie(0);
            partie_->saisirChiffre(0, 9);
            partie_->validerSaisie(0);
            t_ = 61000;
            partie_->actualiser();
            partie_->setRobotSelectionne("R");
            for (int i = 0; i < 8; ++i)
                partie_->deplacer(i % 2 == 0 ? "E" : "O");
            QCOMPARE(partie_->phase(), QString("demonstration"));
        } else if (ia > 0) {
            avancerA(4000);                          // les IA difficiles annoncent : l'escalier s'affiche
            QTRY_VERIFY(marchesVisibles() > 0);
        } else {
            partie_->ouvrirSaisie(0);
            ecran_->setProperty("joueurPave", 0);
        }
        QQuickItem* cartouche = trouver(ecran_, "cartouche");
        QVERIFY(cartouche);
        QStringList fautes;
        const QRectF cadre = cartouche->mapRectToScene(QRectF(0, 0, cartouche->width(), cartouche->height()));
        horsCadre(cartouche, cadre.intersected(QRectF(0, 0, taille.width(), taille.height())), true, fautes);
        QVERIFY2(fautes.isEmpty(), qPrintable(fautes.join('\n')));
    }

    void pauseSeChoisitAuClavier()
    {
        // Constaté au vrai écran : Tab partait vers les boutons cachés sous le voile.
        partie_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        const QVariantMap avant = partie_->cible();
        touche(Qt::Key_Escape);
        QVERIFY(partie_->enPause());
        touche(Qt::Key_Tab);
        touche(Qt::Key_Return);
        QVERIFY(!partie_->enPause());
        QVERIFY(partie_->cible() != avant);
        // Le clavier revient au jeu : la touche d'Alice ouvre sa saisie.
        QTest::keyClick(fenetre_.get(), Qt::Key_S, Qt::NoModifier);
        QCOMPARE(partie_->saisiesOuvertes(), QList<int>{0});
    }

    void contreIAOuvreLaPreparationAvecUneIA()
    {
        QQmlApplicationEngine moteur;
        moteur.setInitialProperties({{"partie", QVariant::fromValue(partie_.get())},
                                     {"atelier", QVariant::fromValue(atelier_.get())},
                                     {"preparation", QVariant::fromValue(preparation_.get())},
                                     {"parametres", QVariant::fromValue(parametres_.get())}});
        moteur.loadFromModule("RasendeRoboter", "Main");
        auto* fenetre = qobject_cast<QQuickWindow*>(moteur.rootObjects().first());
        QVERIFY(fenetre);
        fenetre->requestActivate();
        QVERIFY(QTest::qWaitForWindowExposed(fenetre));
        QTest::keyClick(fenetre, Qt::Key_Tab);
        QTest::keyClick(fenetre, Qt::Key_Return);
        QTRY_VERIFY(trouver(fenetre->contentItem(), "ecranPreparation"));
        QVERIFY(preparation_->niveaux().contains("moyen"));
    }

    void ligneIAReflechit()
    {
        partieContreIA();
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        avancerA(5000);
        QQuickItem* etat = trouver(ecran_, "etatIA1");
        QVERIFY(etat);
        QVERIFY(etat->isVisible());
        QVERIFY2(etat->property("text").toString().startsWith(QString::fromUtf8("réfléchit…")),
                 qPrintable(etat->property("text").toString()));
        QQuickItem* humain = trouver(ecran_, "etatIA0");
        QVERIFY(!humain || !humain->isVisible());
    }

    void escalierCacheAvantAnnonceALEcran()
    {
        partieContreIA();
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        QQuickItem* panneau = trouver(ecran_, "panneauIA");
        QVERIFY(panneau);
        QVERIFY(panneau->isVisible());
        avancerA(5000);
        QCOMPARE(marchesVisibles(), 0);
        avancerA(10000);
        QTRY_COMPARE(marchesVisibles(), 3);
    }

    void panneauIAAbsentSansIA()
    {
        partie_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        QQuickItem* panneau = trouver(ecran_, "panneauIA");
        QVERIFY(!panneau || !panneau->isVisible());
    }

    void demonstrationDeLIASansAbandon()
    {
        partie_->nouvellePartie({"Alice", QString::fromUtf8("IA · difficile")}, {"S", ""}, "classique", 0,
                                {"", "difficile"});
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        avancerA(4000);
        avancerA(64000);
        QCOMPARE(partie_->phase(), QString("demonstration"));
        QQuickItem* abandon = trouver(ecran_, "abandonner");
        QVERIFY(abandon);
        QVERIFY(!abandon->isVisible());
        QQuickItem* consigne = trouver(ecran_, "consigne");
        QVERIFY(consigne);
        QCOMPARE(consigne->property("text").toString(),
                 QString::fromUtf8("IA · difficile démontre sa solution."));
    }

    void pauseContreIAProposeAutreCible()
    {
        partieContreIA();
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        const QVariantMap avant = partie_->cible();
        touche(Qt::Key_Escape);
        QVERIFY(partie_->enPause());
        touche(Qt::Key_Return); // focus initial : « Rejouer avec une autre cible » (décision 28)
        QVERIFY(!partie_->enPause());
        QVERIFY(partie_->cible() != avant);
    }

    void verdictEtTraceAuResultat()
    {
        partie_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        QQuickItem* trace = trouver(ecran_, "traceIA");
        QVERIFY(trace);
        QVERIFY(!trace->isVisible());               // jamais avant le résultat : ce serait la réponse
        touche(Qt::Key_S);
        touche(Qt::Key_3);
        touche(Qt::Key_Return);
        avancerA(60000);
        touche(Qt::Key_R);
        touche(Qt::Key_Right);
        touche(Qt::Key_Down);
        touche(Qt::Key_Left);
        QCOMPARE(partie_->phase(), QString("resultat"));
        QQuickItem* verdict = trouver(ecran_, "verdict");
        QVERIFY(verdict);
        QVERIFY(verdict->isVisible());
        QCOMPARE(verdict->property("text").toString(), QString::fromUtf8("Optimal ✓"));
        QVERIFY(trace->isVisible());
        QCOMPARE(trace->property("dessines").toInt(), 0);
        QTRY_COMPARE(trace->property("dessines").toInt(), 3); // une cote toutes les 300 ms
    }

    // --- Atelier (décisions 24 et 37) ---

    QQuickItem* chargerAtelier()
    {
        QQuickItem* e = charger("EcranAtelier", {{"atelier", QVariant::fromValue(atelier_.get())}});
        QTest::qWait(400); // les robots finissent de glisser à leur place (animation de 200 ms)
        return e;
    }

    // Centre de la case (colonne, ligne) dans la scène, à partir d'un robot connu.
    QPointF centreCase(int colonne, int ligne)
    {
        QQuickItem* r = trouver(ecran_, "robotR");
        const rr::Case c = caseRobot('R');
        const qreal t = r->width();
        return r->mapToScene({(colonne - c.colonne + 0.5) * t, (ligne - c.ligne + 0.5) * t});
    }

    rr::Case caseRobot(char l)
    {
        for (const rr::Robot& r : atelier_->position().robots)
            if (rr::lettre(r.couleur) == l)
                return r.position;
        return {-1, -1};
    }

    void glisser(QQuickItem* depuis, QPointF vers)
    {
        const QPoint a = depuis->mapToScene({depuis->width() / 2, depuis->height() / 2}).toPoint();
        QTest::mousePress(fenetre_.get(), Qt::LeftButton, Qt::NoModifier, a);
        for (int i = 1; i <= 10; ++i)
            QTest::mouseMove(fenetre_.get(), a + (vers.toPoint() - a) * i / 10);
        QTest::mouseRelease(fenetre_.get(), Qt::LeftButton, Qt::NoModifier, vers.toPoint());
    }

    void atelierDepuisLAccueil()
    {
        QQmlApplicationEngine moteur;
        moteur.setInitialProperties({{"partie", QVariant::fromValue(partie_.get())},
                                     {"atelier", QVariant::fromValue(atelier_.get())},
                                     {"preparation", QVariant::fromValue(preparation_.get())},
                                     {"parametres", QVariant::fromValue(parametres_.get())}});
        moteur.loadFromModule("RasendeRoboter", "Main");
        auto* fenetre = qobject_cast<QQuickWindow*>(moteur.rootObjects().first());
        QVERIFY(fenetre);
        fenetre->requestActivate();
        QVERIFY(QTest::qWaitForWindowExposed(fenetre));
        QTest::keyClick(fenetre, Qt::Key_Tab);
        QTest::keyClick(fenetre, Qt::Key_Tab);
        QTest::keyClick(fenetre, Qt::Key_Return);
        QTRY_VERIFY(trouver(fenetre->contentItem(), "ecranAtelier"));
    }

    void cliquerRobotPuisCase()
    {
        ecran_ = chargerAtelier();
        QVERIFY(ecran_);
        QQuickItem* r = trouver(ecran_, "robotR");
        QVERIFY(r);
        const QPointF caseCible = centreCase(0, 0);
        QTest::mouseClick(fenetre_.get(), Qt::LeftButton, Qt::NoModifier,
                          r->mapToScene({r->width() / 2, r->height() / 2}).toPoint());
        QCOMPARE(atelier_->robotSelectionne(), QString("R"));
        QTest::mouseClick(fenetre_.get(), Qt::LeftButton, Qt::NoModifier, caseCible.toPoint());
        QVERIFY(caseRobot('R') == (rr::Case{0, 0}));
    }

    void glisserUnRobot()
    {
        ecran_ = chargerAtelier();
        QVERIFY(ecran_);
        glisser(trouver(ecran_, "robotV"), centreCase(0, 15));
        QTRY_VERIFY(caseRobot('V') == (rr::Case{0, 15}));
    }

    void refusAfficheSurLaCase()
    {
        ecran_ = chargerAtelier();
        QVERIFY(ecran_);
        glisser(trouver(ecran_, "robotV"), centreCase(2, 1));
        QTRY_COMPARE(atelier_->refus(), QString::fromUtf8("Case déjà occupée."));
        QVERIFY(caseRobot('V') == (rr::Case{5, 10}));
        QQuickItem* refus = trouver(ecran_, "refus");
        QVERIFY(refus);
        QVERIFY(refus->isVisible());
        const QRectF r = refus->mapRectToScene(QRectF(0, 0, refus->width(), refus->height()));
        const QPointF c = centreCase(2, 1);
        const qreal t = trouver(ecran_, "robotR")->width();
        QVERIFY2(r.intersects(QRectF(c.x() - t / 2, c.y() - t / 2, t, 2 * t)), "étiquette loin de la case en cause");
    }

    void saisieDansUnChampNeDeplacePas()
    {
        ecran_ = chargerAtelier();
        QVERIFY(ecran_);
        QQuickItem* champ = trouver(ecran_, "nomPlanche");
        QVERIFY(champ);
        champ->forceActiveFocus();
        const std::vector<rr::Robot> avant = atelier_->position().robots;
        texte("rvbj");
        touche(Qt::Key_Left); // (Entrée enregistrerait la planche et viderait le champ : c'est voulu)
        QVERIFY(atelier_->position().robots == avant);
        QCOMPARE(atelier_->robotSelectionne(), QString());
        QCOMPARE(champ->property("text").toString(), QString("rvbj"));
    }

    void resoudreAffiche()
    {
        ecran_ = chargerAtelier();
        QVERIFY(ecran_);
        QQuickItem* trace = trouver(ecran_, "traceIA");
        QVERIFY(trace);
        QVERIFY(!trace->isVisible());
        QQuickItem* bouton = trouver(ecran_, "resoudre");
        QVERIFY(bouton);
        QTest::mouseClick(fenetre_.get(), Qt::LeftButton, Qt::NoModifier,
                          bouton->mapToScene({bouton->width() / 2, bouton->height() / 2}).toPoint());
        QVERIFY(atelier_->enRecherche());
        temps_.avancerA(1000);
        QTRY_VERIFY(marchesVisibles() >= 1); // en direct
        temps_.avancerA(3000);
        QTRY_COMPARE(marchesVisibles(), 3);
        QVERIFY(trace->isVisible());
        QQuickItem* preuve = trouver(ecran_, "preuveAtelier");
        QVERIFY(preuve && preuve->isVisible());
    }

    void atelierDansLaFenetre_data()
    {
        QTest::addColumn<QSize>("taille");
        QTest::addColumn<QString>("edition");
        QTest::newRow("800x600") << QSize(800, 600) << "1999";
        QTest::newRow("1280x800") << QSize(1280, 800) << "1999";
        QTest::newRow("800x600, 2013") << QSize(800, 600) << "2013";
    }

    void atelierDansLaFenetre()
    {
        QFETCH(QSize, taille);
        QFETCH(QString, edition);
        atelier_->tirer(edition);
        for (int i = 0; i < 6; ++i)
            QVERIFY(atelier_->enregistrer(QString("Planche %1").arg(i)));
        fenetre_->resize(taille);
        ecran_ = chargerAtelier();
        QVERIFY(ecran_);
        atelier_->resoudre();
        temps_.avancerA(3000);
        QTRY_VERIFY(!atelier_->enRecherche()); // en 2013, la doublure n'a pas de solution : on attend la fin
        QTest::qWait(100); // la preuve vient d'apparaître : on laisse passer la mise en page de l'image suivante
        QStringList fautes;
        horsCadre(ecran_, QRectF(0, 0, taille.width(), taille.height()), true, fautes);
        QVERIFY2(fautes.isEmpty(), qPrintable(fautes.join('\n')));
    }

    // --- Plan complet et édition 2013 (décisions 16, 31, 38) ---

    QList<QQuickItem*> ciblesDessinees()
    {
        QList<QQuickItem*> l;
        for (int i = 0; i < 17; ++i)
            if (QQuickItem* c = trouver(ecran_, QString("cible%1").arg(i)))
                l.append(c);
        return l;
    }

    void dixSeptCiblesEnPartie()
    {
        partie_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        const auto cibles = ciblesDessinees();
        QCOMPARE(cibles.size(), 17);
        int pleines = 0;
        for (QQuickItem* c : cibles) {
            QVERIFY(c->isVisible());
            if (!c->property("auTrait").toBool())
                ++pleines;
        }
        QCOMPARE(pleines, 1); // seule la cible de la manche est pleine (décision 31)
    }

    void cibleDeLaMancheSurLAplat()
    {
        partie_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        QQuickItem* carre = trouver(ecran_, "cible0");
        QQuickItem* triangle = trouver(ecran_, "cible1");
        QVERIFY(carre && triangle);
        QVERIFY(!carre->property("auTrait").toBool());
        partie_->mettreEnPause();
        partie_->reprendre(false); // autre cible : le triangle jaune, deuxième de la pile
        // La liste des cibles change : les délégués sont recréés, on les cherche de nouveau.
        QTRY_VERIFY(trouver(ecran_, "cible0") && trouver(ecran_, "cible0")->property("auTrait").toBool());
        QVERIFY(!trouver(ecran_, "cible1")->property("auTrait").toBool());
    }

    void ciblesAuTraitAvecLisere()
    {
        // Revue : le jaune au trait n'a que 1,48:1 de contraste sur le papier (WCAG 1.4.11 : 3:1) ;
        // un liseré d'encre souligne toute cible dessinée au trait.
        partie_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        int avecLisere = 0;
        for (QQuickItem* c : ciblesDessinees())
            if (c->property("auTrait").toBool() && c->property("forme").toString() != "vortex") {
                QQuickItem* l = trouver(c, "lisere");
                QVERIFY2(l && l->isVisible(), qPrintable(c->objectName()));
                ++avecLisere;
            }
        QCOMPARE(avecLisere, 15); // 17 cibles, moins celle de la manche et le vortex
    }

    void vortexDessine()
    {
        partie_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        int vortex = 0;
        for (QQuickItem* c : ciblesDessinees())
            if (c->property("forme").toString() == "vortex" && c->isVisible())
                ++vortex;
        QCOMPARE(vortex, 1);
        QQuickItem* spirale = trouver(ecran_, "spirale");
        QVERIFY(spirale && spirale->isVisible());
    }

    void outilBarrieresGriseEn1999()
    {
        // Test à l'écran : l'outil était inactif en 1999 sans que rien ne le montre.
        ecran_ = chargerAtelier();
        QVERIFY(ecran_);
        QQuickItem* outil = trouver(ecran_, "outil_barrieres");
        QVERIFY(outil);
        QVERIFY(!outil->isEnabled());
        QVERIFY(outil->opacity() < 0.6);
        atelier_->tirer("2013");
        QTRY_VERIFY(outil->isEnabled());
        QCOMPARE(outil->opacity(), 1.0);
    }

    void murAuClicDansLAtelier()
    {
        ecran_ = chargerAtelier();
        QVERIFY(ecran_);
        QVERIFY(cliquerSur("outil_murs"));
        QTRY_COMPARE(atelier_->outil(), QString("murs"));
        QQuickItem* c0 = trouver(ecran_, "cible0"); // le carré rouge, en (3,5) : l'échelle et l'origine du plan
        QVERIFY(c0);
        const qreal t = c0->width();
        const QPointF origine = c0->mapToScene(QPointF(0, 0)) - QPointF(3 * t, 5 * t);
        // Près du bord est de la case (4,4) : ce mur-là, des deux côtés.
        QTest::mouseClick(fenetre_.get(), Qt::LeftButton, Qt::NoModifier, (origine + QPointF(4.9 * t, 4.5 * t)).toPoint());
        QTRY_VERIFY(atelier_->position().plateau.murs[4 * 16 + 4] & rr::mur::Est);
        QVERIFY(atelier_->position().plateau.murs[4 * 16 + 5] & rr::mur::Ouest);
        QCOMPARE(atelier_->reference(), QString());
    }

    void diagonales2013DansLAtelier()
    {
        ecran_ = chargerAtelier();
        QVERIFY(ecran_);
        QQuickItem* choix = trouver(ecran_, "edition2013");
        QVERIFY(choix);
        QTest::mouseClick(fenetre_.get(), Qt::LeftButton, Qt::NoModifier,
                          choix->mapToScene({choix->width() / 2, choix->height() / 2}).toPoint());
        QTRY_COMPARE(atelier_->edition(), QString("2013"));
        QTest::qWait(400); // les robots finissent de glisser
        int diagonales = 0;
        for (int i = 0; i < 4; ++i)
            if (QQuickItem* d = trouver(ecran_, QString("diagonale%1").arg(i)); d && d->isVisible())
                ++diagonales;
        QCOMPARE(diagonales, 4);
        QVERIFY(trouver(ecran_, "robotN"));
    }

    void rechoisirLEditionNeTirePas()
    {
        // Revue : recliquer l'édition déjà choisie ne doit pas remplacer la position (robots placés perdus).
        ecran_ = chargerAtelier();
        QVERIFY(ecran_);
        QVERIFY(atelier_->placerRobot("V", 0, 15));
        QQuickItem* choix = trouver(ecran_, "edition1999");
        QVERIFY(choix);
        QTest::mouseClick(fenetre_.get(), Qt::LeftButton, Qt::NoModifier,
                          choix->mapToScene({choix->width() / 2, choix->height() / 2}).toPoint());
        QVERIFY(caseRobot('V') == (rr::Case{0, 15}));
        QCOMPARE(atelier_->edition(), QString("1999"));
    }

    void traceSansSegmentNul()
    {
        // Revue : un coude égal au départ (ou deux coudes identiques) ne crée pas de segment de longueur nulle.
        const QVariantMap coup{{"numero", 1}, {"lettre", "R"}, {"direction", "E"},
                               {"depart", QVariantMap{{"colonne", 0}, {"ligne", 0}}},
                               {"coudes", QVariantList{QVariantMap{{"colonne", 0}, {"ligne", 0}},
                                                       QVariantMap{{"colonne", 4}, {"ligne", 0}},
                                                       QVariantMap{{"colonne", 4}, {"ligne", 0}}}},
                               {"arrivee", QVariantMap{{"colonne", 4}, {"ligne", 3}}}};
        ecran_ = charger("Trace", {{"solution", QVariantList{coup}}, {"tailleCase", 20.0}});
        QVERIFY(ecran_);
        QQuickItem* cote = trouver(ecran_, "cote1");
        QVERIFY(cote);
        QCOMPARE(cote->property("points").toList().size(), 3);
    }

    void traceCoude()
    {
        // Un coup qui rebondit deux fois : départ (0,0), coudes (4,0) et (4,3), arrivée (9,3).
        const QVariantMap coup{{"numero", 1}, {"lettre", "R"}, {"direction", "E"},
                               {"depart", QVariantMap{{"colonne", 0}, {"ligne", 0}}},
                               {"coudes", QVariantList{QVariantMap{{"colonne", 4}, {"ligne", 0}},
                                                       QVariantMap{{"colonne", 4}, {"ligne", 3}}}},
                               {"arrivee", QVariantMap{{"colonne", 9}, {"ligne", 3}}}};
        ecran_ = charger("Trace", {{"solution", QVariantList{coup}}, {"tailleCase", 20.0}});
        QVERIFY(ecran_);
        ecran_->setProperty("dessines", 1);
        QQuickItem* cote = trouver(ecran_, "cote1");
        QVERIFY(cote);
        QCOMPARE(cote->property("points").toList().size(), 4); // 3 segments
        QQuickItem* numero = trouver(ecran_, "numero1");
        QVERIFY(numero);
        const QPointF centre = numero->mapToItem(ecran_, {numero->width() / 2, numero->height() / 2});
        QVERIFY2(qAbs(centre.x() - 50) < 1 && qAbs(centre.y() - 10) < 1, "numéro hors du milieu du premier segment");
    }

    // --- Les 5 robots dessinés (décisions 13, 14, 39) ---

    QQuickItem* partieChargee(QSize taille = QSize(1280, 800))
    {
        partie_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        fenetre_->resize(taille);
        QQuickItem* e = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QTest::qWait(400); // les robots finissent de glisser à leur place
        return e;
    }

    void chaqueRobotSaSilhouette()
    {
        ecran_ = partieChargee();
        QVERIFY(ecran_);
        for (const char* l : {"R", "V", "B", "J"}) {
            QQuickItem* robot = trouver(ecran_, QString("robot") + l);
            QVERIFY(robot);
            for (const char* autre : {"R", "V", "B", "J", "N"}) {
                QQuickItem* s = trouver(robot, QString("silhouette") + autre);
                if (QString(autre) == l)
                    QVERIFY2(s && s->isVisible(), l);
                else
                    QVERIFY2(!s || !s->isVisible(), qPrintable(QString(l) + " dessine " + autre));
            }
        }
    }

    void nadirDessine()
    {
        ecran_ = chargerAtelier();
        QVERIFY(ecran_);
        atelier_->tirer("2013");
        QTRY_VERIFY(trouver(ecran_, "robotN"));
        QQuickItem* s = trouver(trouver(ecran_, "robotN"), "silhouetteN");
        QVERIFY(s && s->isVisible());
        atelier_->tirer("1999");
        QTRY_VERIFY(!trouver(ecran_, "robotN"));
    }

    void oeilDuCoteDuSens()
    {
        ecran_ = partieChargee();
        QVERIFY(ecran_);
        auto centre = [](QQuickItem* i) { return i->mapToScene({i->width() / 2, i->height() / 2}); };
        QQuickItem* robot = trouver(ecran_, "robotR");
        QQuickItem* oeil = trouver(robot, "oeil");
        QVERIFY(oeil);
        const qreal t = robot->width();
        QVERIFY2(centre(oeil).y() < centre(robot).y() - 0.25 * t, "au départ, l'œil regarde vers le haut");
        touche(Qt::Key_S);
        touche(Qt::Key_5);
        touche(Qt::Key_Return);
        avancerA(61000);
        touche(Qt::Key_R);
        touche(Qt::Key_Right);
        QTest::qWait(400);
        robot = trouver(ecran_, "robotR");
        oeil = trouver(robot, "oeil");
        QVERIFY2(centre(oeil).x() > centre(robot).x() + 0.25 * t, "après un coup vers l'est, l'œil est à droite");
        QVERIFY(qAbs(centre(oeil).y() - centre(robot).y()) < 0.1 * t);
    }

    void robotsTiennentDansLaCase()
    {
        ecran_ = partieChargee(QSize(800, 600));
        QVERIFY(ecran_);
        for (const char* l : {"R", "V", "B", "J"}) {
            QQuickItem* robot = trouver(ecran_, QString("robot") + l);
            QVERIFY(robot);
            QStringList fautes;
            const QRectF cadre = robot->mapRectToScene(QRectF(0, 0, robot->width(), robot->height()));
            for (QQuickItem* enfant : robot->childItems())
                horsCadre(enfant, cadre, true, fautes);
            QVERIFY2(fautes.isEmpty(), qPrintable(QString(l) + " : " + fautes.join('\n')));
            QQuickItem* lettre = trouver(robot, "lettreRobot");
            QVERIFY(lettre && lettre->isVisible());
            QVERIFY2(lettre->property("font").value<QFont>().pixelSize() >= 0.36 * robot->width(), l);
        }
    }

    void cadreDuRobotChoisi()
    {
        ecran_ = chargerAtelier();
        QVERIFY(ecran_);
        atelier_->choisirRobot("B");
        QQuickItem* cadre = trouver(trouver(ecran_, "robotB"), "cadre");
        QVERIFY(cadre && cadre->isVisible());
        // Revue : le cadre est dessiné par-dessus la silhouette, sinon les roues le cachent à 800 × 600.
        for (QQuickItem* frere : cadre->parentItem()->childItems())
            if (frere != cadre && frere->isVisible())
                QVERIFY2(frere->z() < cadre->z(), frere->metaObject()->className());
        QQuickItem* autre = trouver(trouver(ecran_, "robotR"), "cadre");
        QVERIFY(autre && !autre->isVisible());
    }

    // --- En anglais (décision 40) ---

    static QQuickItem* trouverTexte(QQuickItem* racine, const QString& texte)
    {
        if (racine->isVisible() && racine->property("text").toString() == texte)
            return racine;
        for (QQuickItem* enfant : racine->childItems())
            if (QQuickItem* r = trouverTexte(enfant, texte))
                return r;
        return nullptr;
    }

    void accueilEnAnglais()
    {
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "en"));
        ecran_ = charger("EcranAccueil", {{"partie", QVariant::fromValue(partie_.get())}});
        const bool joueurs = ecran_ && trouverTexte(ecran_, "Players only");
        const bool ia = ecran_ && trouverTexte(ecran_, "Against the AI");
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "fr"));
        QVERIFY(joueurs);
        QVERIFY(ia);
    }

    void nomenclatureSansChevauchementEnAnglais()
    {
        // Vu sur les captures : « DIRECTION » débordait sur « ARRIVAL » (colonnes de largeur fixe).
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "en"));
        ecran_ = charger("Nomenclature", {{"coups", QVariantList{}}});
        QVERIFY(ecran_);
        QList<QQuickItem*> entetes;
        for (const char* t : {"No.", "ROBOT", "DIRECTION", "ARRIVAL"})
            entetes << trouverTexte(ecran_, t);
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "fr"));
        for (int i = 0; i < entetes.size(); ++i)
            QVERIFY2(entetes[i], qPrintable(QString::number(i)));
        for (int i = 0; i + 1 < entetes.size(); ++i) {
            const qreal fin = entetes[i]->mapToScene({entetes[i]->property("contentWidth").toReal(), 0}).x();
            QVERIFY2(fin <= entetes[i + 1]->mapToScene({0, 0}).x(), qPrintable(entetes[i]->property("text").toString()));
        }
    }

    // Textes tronqués (« … ») ou plus larges que leur boîte : invisibles pour horsCadre.
    static void textesCoupes(QQuickItem* item, QStringList& fautes)
    {
        if (!item->isVisible() || item->opacity() <= 0)
            return;
        if (item->inherits("QQuickText")) {
            const bool coupe = item->property("truncated").toBool();
            const bool sansRetour = item->property("wrapMode").toInt() == 0;
            // Une boîte plus étroite que le texte (le cas « DIRECTION ») ; un glyphe qui dépasse un peu sa propre
            // boîte naturelle (la roue dentée) n'est pas un défaut.
            const bool deborde = sansRetour && item->implicitWidth() > item->width() + 1;
            if (coupe || deborde)
                fautes << QString("texte coupé : \"%1\" (largeur %2, naturelle %3, coupé %4)")
                              .arg(item->property("text").toString())
                              .arg(item->width())
                              .arg(item->implicitWidth())
                              .arg(coupe);
        }
        for (QQuickItem* enfant : item->childItems())
            textesCoupes(enfant, fautes);
    }

    void miseEnPageEnAnglais()
    {
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "en"));
        QStringList fautes;
        const QRectF cadre(0, 0, 800, 600);
        fenetre_->resize(800, 600);
        preparation_->ajouterIA();
        ecran_ = charger("EcranPreparation", {{"preparation", QVariant::fromValue(preparation_.get())}});
        if (ecran_) { horsCadre(ecran_, cadre, true, fautes); textesCoupes(ecran_, fautes); }
        delete ecran_;
        // Les vrais noms anglais des IA (« AI 1 · hard »).
        for (int i = 0; i < 6; ++i)
            preparation_->ajouterIA();
        for (int i = 0; i < preparation_->rowCount(); ++i)
            if (preparation_->niveaux().at(i).isEmpty()) {
                preparation_->setPrenom(i, QString("Player %1").arg(i + 1));
                preparation_->attribuerTouche(i, Qt::Key_A + i, QString(QChar('a' + i)));
            } else {
                preparation_->setNiveau(i, "difficile");
            }
        partie_->nouvellePartie(preparation_->prenoms(), preparation_->touches(), "classique", 0, preparation_->niveaux());
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        avancerA(4000);
        QTRY_VERIFY(marchesVisibles() > 0); // l'escalier est bien affiché
        QTest::qWait(100); // la mise en page de l'image suivante (passages à la ligne, noms)
        if (QQuickItem* c = ecran_ ? trouver(ecran_, "cartouche") : nullptr) {
            horsCadre(c, c->mapRectToScene(QRectF(0, 0, c->width(), c->height())).intersected(cadre), true, fautes);
            textesCoupes(c, fautes);
        }
        delete ecran_;
        ecran_ = chargerAtelier();
        atelier_->resoudre();
        temps_.avancerA(7000);
        QTRY_VERIFY(!atelier_->enRecherche());
        QTest::qWait(100);
        if (ecran_) { horsCadre(ecran_, cadre, true, fautes); textesCoupes(ecran_, fautes); }
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "fr"));
        QVERIFY2(fautes.isEmpty(), qPrintable(fautes.join('\n')));
    }

    void pauseBloqueLesClics()
    {
        partie_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        touche(Qt::Key_Escape);
        QQuickItem* robot = trouver(ecran_, "robotR");
        QVERIFY(robot);
        const QPointF centre = robot->mapToScene({robot->width() / 2, robot->height() / 2});
        QTest::mouseClick(fenetre_.get(), Qt::LeftButton, Qt::NoModifier, centre.toPoint());
        QCOMPARE(partie_->robotSelectionne(), QString());
    }

    void entreeSurLAccueilOuvreLaPreparation()
    {
        QQmlApplicationEngine moteur;
        moteur.setInitialProperties({{"partie", QVariant::fromValue(partie_.get())},
                                     {"atelier", QVariant::fromValue(atelier_.get())},
                                     {"preparation", QVariant::fromValue(preparation_.get())},
                                     {"parametres", QVariant::fromValue(parametres_.get())}});
        moteur.loadFromModule("RasendeRoboter", "Main");
        QCOMPARE(moteur.rootObjects().size(), 1);
        auto* fenetre = qobject_cast<QQuickWindow*>(moteur.rootObjects().first());
        QVERIFY(fenetre);
        fenetre->requestActivate();
        QVERIFY(QTest::qWaitForWindowExposed(fenetre));
        QTest::keyClick(fenetre, Qt::Key_Return);
        QTRY_VERIFY(trouver(fenetre->contentItem(), "ecranPreparation"));
    }

    void paletteClaireMemeEnModeSombre()
    {
        // Windows en mode sombre : les contrôles doivent garder le thème Calque (constaté sur le vrai écran).
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);
        QQmlApplicationEngine moteur;
        moteur.setInitialProperties({{"partie", QVariant::fromValue(partie_.get())},
                                     {"atelier", QVariant::fromValue(atelier_.get())},
                                     {"preparation", QVariant::fromValue(preparation_.get())},
                                     {"parametres", QVariant::fromValue(parametres_.get())}});
        moteur.loadFromModule("RasendeRoboter", "Main");
        auto* fenetre = qobject_cast<QQuickWindow*>(moteur.rootObjects().first());
        QVERIFY(fenetre);
        fenetre->requestActivate();
        QVERIFY(QTest::qWaitForWindowExposed(fenetre));
        QTest::keyClick(fenetre, Qt::Key_Return);
        QQuickItem* champ = nullptr;
        QTRY_VERIFY((champ = trouver(fenetre->contentItem(), "prenom0")));
        auto* palette = champ->property("palette").value<QObject*>();
        QVERIFY(palette);
        QCOMPARE(palette->property("base").value<QColor>(), QColor("#F4F8FB"));
        QCOMPARE(palette->property("text").value<QColor>(), QColor("#12355B"));
        QGuiApplication::styleHints()->unsetColorScheme();
    }

    void parametresSeChargeSansAvertissement()
    {
        ecran_ = charger("EcranParametres", {{"parametres", QVariant::fromValue(parametres_.get())}});
        QVERIFY(ecran_);
    }

    void parametresResteDansLaFenetre_data()
    {
        QTest::addColumn<QSize>("taille");
        QTest::addColumn<QString>("langue");
        for (QSize t : {QSize(800, 600), QSize(1280, 800)})
            for (const char* l : {"fr", "en"})
                QTest::addRow("%dx%d, %s", t.width(), t.height(), l) << t << QString(l);
    }

    void parametresResteDansLaFenetre()
    {
        // « Rien ne déborde » : l'écran tient dans la fenêtre, et chaque carte garde tout son contenu.
        QFETCH(QSize, taille);
        QFETCH(QString, langue);
        QVERIFY(installerTraduction(*QCoreApplication::instance(), langue));
        fenetre_->resize(taille);
        ecran_ = charger("EcranParametres", {{"parametres", QVariant::fromValue(parametres_.get())}});
        QVERIFY(ecran_);
        QStringList fautes;
        horsCadre(ecran_, QRectF(0, 0, taille.width(), taille.height()), true, fautes);
        QVERIFY2(fautes.isEmpty(), qPrintable(fautes.join('\n')));
        int cartes = 0;
        cartesFermees(ecran_, fautes, cartes);
        QCOMPARE(cartes, 4); // langue, affichage, solveur, son
        QVERIFY2(fautes.isEmpty(), qPrintable(fautes.join('\n')));
        QQuickItem* retour = trouver(ecran_, "retour");
        QVERIFY(retour);
        QVERIFY(retour->mapToScene(QPointF(0, retour->height())).y() <= taille.height());
    }

    // --- L'équipe et les règles (décision 25) ---

    void reglesRestentDansLaFenetre_data()
    {
        QTest::addColumn<QSize>("taille");
        QTest::addColumn<QString>("langue");
        for (QSize t : {QSize(800, 600), QSize(1280, 800)})
            for (const char* l : {"fr", "en"})
                QTest::addRow("%dx%d, %s", t.width(), t.height(), l) << t << QString(l);
    }

    void reglesRestentDansLaFenetre()
    {
        // Chaque onglet : rien ne sort de la fenêtre, chaque carte garde son contenu, aucun texte n'est coupé.
        QFETCH(QSize, taille);
        QFETCH(QString, langue);
        const auto remettre = qScopeGuard([] { installerTraduction(*QCoreApplication::instance(), "fr"); });
        QVERIFY(installerTraduction(*QCoreApplication::instance(), langue));
        fenetre_->resize(taille);
        ecran_ = charger("EcranRegles", {});
        QVERIFY(ecran_);
        const QMap<QString, int> attendues{{"1999", 8}, {"2013", 6}, {"equipe", 6}};
        for (const QString& onglet : {QString("1999"), QString("2013"), QString("equipe")}) {
            QVERIFY(cliquerSur(qPrintable("onglet_" + onglet)));
            QTRY_COMPARE(ecran_->property("onglet").toString(), onglet);
            QStringList fautes;
            horsCadre(ecran_, QRectF(0, 0, taille.width(), taille.height()), true, fautes);
            textesCoupes(ecran_, fautes);
            int cartes = 0;
            cartesFermees(ecran_, fautes, cartes, "CarteRegle");
            QCOMPARE(cartes, attendues.value(onglet));
            QVERIFY2(fautes.isEmpty(), qPrintable(onglet + " : " + fautes.join('\n')));
        }
        QVERIFY(trouver(ecran_, "ficheN"));
    }

    void reglesDepuisLAccueilPuisEchap()
    {
        QQmlApplicationEngine moteur;
        moteur.setInitialProperties({{"partie", QVariant::fromValue(partie_.get())},
                                     {"atelier", QVariant::fromValue(atelier_.get())},
                                     {"preparation", QVariant::fromValue(preparation_.get())},
                                     {"parametres", QVariant::fromValue(parametres_.get())}});
        moteur.loadFromModule("RasendeRoboter", "Main");
        auto* fenetre = qobject_cast<QQuickWindow*>(moteur.rootObjects().first());
        QVERIFY(fenetre);
        QVERIFY(QTest::qWaitForWindowExposed(fenetre));
        QQuickItem* bouton = trouver(fenetre->contentItem(), "boutonRegles");
        QVERIFY(bouton && bouton->isEnabled());
        QTest::mouseClick(fenetre, Qt::LeftButton, Qt::NoModifier,
                          bouton->mapToScene(QPointF(bouton->width() / 2, bouton->height() / 2)).toPoint());
        QTRY_VERIFY(trouver(fenetre->contentItem(), "ecranRegles"));
        QTest::keyClick(fenetre, Qt::Key_Escape);
        QTRY_VERIFY(!trouver(fenetre->contentItem(), "ecranRegles"));
    }

    void parametresChangentLeModele()
    {
        ecran_ = charger("EcranParametres", {{"parametres", QVariant::fromValue(parametres_.get())}});
        QVERIFY(ecran_);
        QVERIFY(cliquerSur("theme_cyanotype"));
        QVERIFY(parametres_->sombre());
        QVERIFY(cliquerSur("animations_reduites"));
        QVERIFY(parametres_->moinsAnimations());
        QVERIFY(cliquerSur("solveur_python"));
        QCOMPARE(parametres_->solveur(), QString("python"));
        QVERIFY(cliquerSur("algorithme_ida"));
        QCOMPARE(parametres_->algorithme(), QString("ida"));
        QVERIFY(cliquerSur("son_coupe"));
        QVERIFY(parametres_->sonCoupe());
        QVERIFY(!trouver(ecran_, "volume")->isEnabled()); // son coupé : les volumes ne servent à rien
        QVERIFY(!trouver(ecran_, "volumeMusique")->isEnabled());
        QVERIFY(cliquerSur("langue_en"));
        QCOMPARE(parametres_->langue(), QString("en"));
        QVERIFY(cliquerSur("retablir"));
        QVERIFY(!parametres_->sombre());
        QVERIFY(!parametres_->moinsAnimations());
        QCOMPARE(parametres_->solveur(), QString("prolog"));
        QCOMPARE(parametres_->algorithme(), QString("astar"));
        QCOMPARE(parametres_->langue(), QString("fr"));
        QVERIFY(!parametres_->sonCoupe());
    }

    void parametresDepuisLAccueilPuisEchap()
    {
        QQmlApplicationEngine moteur;
        moteur.setInitialProperties({{"partie", QVariant::fromValue(partie_.get())},
                                     {"atelier", QVariant::fromValue(atelier_.get())},
                                     {"preparation", QVariant::fromValue(preparation_.get())},
                                     {"parametres", QVariant::fromValue(parametres_.get())}});
        moteur.loadFromModule("RasendeRoboter", "Main");
        auto* fenetre = qobject_cast<QQuickWindow*>(moteur.rootObjects().first());
        QVERIFY(fenetre);
        fenetre->requestActivate();
        QVERIFY(QTest::qWaitForWindowExposed(fenetre));
        for (int i = 0; i < 4; ++i) // Contre l'IA, Atelier, L'équipe et les règles, Paramètres (Défis, grisé, sauté)
            QTest::keyClick(fenetre, Qt::Key_Tab);
        QTest::keyClick(fenetre, Qt::Key_Return);
        QTRY_VERIFY(trouver(fenetre->contentItem(), "ecranParametres"));
        QTest::keyClick(fenetre, Qt::Key_Escape);
        QTRY_VERIFY(!trouver(fenetre->contentItem(), "ecranParametres"));
    }

    void animationsReduitesSansGlissementDEcran()
    {
        // « Réduites » (décision 41) : les écrans changent d'un coup, sans le glissement de 400 ms de StackView.
        parametres_->setMoinsAnimations(true);
        QQmlApplicationEngine moteur;
        moteur.setInitialProperties({{"partie", QVariant::fromValue(partie_.get())},
                                     {"atelier", QVariant::fromValue(atelier_.get())},
                                     {"preparation", QVariant::fromValue(preparation_.get())},
                                     {"parametres", QVariant::fromValue(parametres_.get())}});
        moteur.loadFromModule("RasendeRoboter", "Main");
        auto* fenetre = qobject_cast<QQuickWindow*>(moteur.rootObjects().first());
        QVERIFY(fenetre);
        fenetre->requestActivate();
        QVERIFY(QTest::qWaitForWindowExposed(fenetre));
        QQuickItem* pile = trouver(fenetre->contentItem(), "pile");
        QVERIFY(pile);
        for (int i = 0; i < 4; ++i)            // jusqu'au bouton Paramètres (L'équipe et les règles avant lui)
            QTest::keyClick(fenetre, Qt::Key_Tab);
        QTest::keyClick(fenetre, Qt::Key_Return);
        QVERIFY(trouver(fenetre->contentItem(), "ecranParametres"));
        QVERIFY(!pile->property("busy").toBool());     // aucune transition en cours
        QTest::keyClick(fenetre, Qt::Key_Escape);
        QVERIFY(!pile->property("busy").toBool());
    }

    void textesSecondairesLisibles_data()
    {
        QTest::addColumn<bool>("sombre");
        QTest::newRow("Calque") << false;
        QTest::newRow("Cyanotype") << true;
    }

    void textesSecondairesLisibles()
    {
        // Les textes voilés (phases inactives, en-têtes, aides) gardent 4,5:1 dans les deux thèmes (WCAG 1.4.3).
        QFETCH(bool, sombre);
        auto* theme = moteur_->singletonInstance<QObject*>("RasendeRoboter", "Theme");
        QVERIFY(theme);
        theme->setProperty("sombre", sombre);
        const auto remettre = qScopeGuard([theme] { theme->setProperty("sombre", false); });
        const QColor encre = theme->property("encre").value<QColor>();
        const QColor papier = theme->property("papier").value<QColor>();
        const QColor fond = theme->property("fond").value<QColor>();
        QStringList fautes;

        // Partie au résultat : bande des phases, nomenclature, numéro de manche.
        partie_->nouvellePartie({"Alice", "Bruno"}, {"S", "L"}, "classique", 0);
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        QVERIFY(ecran_);
        touche(Qt::Key_S);
        touche(Qt::Key_3);
        touche(Qt::Key_Return);
        avancerA(60000);
        touche(Qt::Key_R);
        touche(Qt::Key_Right);
        touche(Qt::Key_Down);
        touche(Qt::Key_Left);
        QCOMPARE(partie_->phase(), QString("resultat"));
        textesPales(ecran_, 1, encre, papier, fond, fautes);
        delete ecran_;
        // Partie contre l'IA : panneau de recherche de l'IA.
        partieContreIA();
        ecran_ = charger("EcranPartie", {{"partie", QVariant::fromValue(partie_.get())}});
        textesPales(ecran_, 1, encre, papier, fond, fautes);
        delete ecran_;
        for (const auto& [nom, proprietes] : std::initializer_list<std::pair<const char*, QVariantMap>>{
                 {"EcranAtelier", {{"atelier", QVariant::fromValue(atelier_.get())}}},
                 {"EcranParametres", {{"parametres", QVariant::fromValue(parametres_.get())}}},
                 {"EcranPreparation", {{"preparation", QVariant::fromValue(preparation_.get())}}}}) {
            ecran_ = charger(nom, proprietes);
            QVERIFY(ecran_);
            textesPales(ecran_, 1, encre, papier, fond, fautes);
            delete ecran_;
        }
        ecran_ = nullptr;
        QVERIFY2(fautes.isEmpty(), qPrintable(fautes.join('\n')));

        // Le texte d'aide des champs vient de la palette de la fenêtre.
        parametres_->setSombre(sombre);
        QQmlApplicationEngine moteur;
        moteur.setInitialProperties({{"partie", QVariant::fromValue(partie_.get())},
                                     {"atelier", QVariant::fromValue(atelier_.get())},
                                     {"preparation", QVariant::fromValue(preparation_.get())},
                                     {"parametres", QVariant::fromValue(parametres_.get())}});
        moteur.loadFromModule("RasendeRoboter", "Main");
        QObject* fenetre = moteur.rootObjects().first();
        const QColor aide = QQmlExpression(moteur.rootContext(), fenetre, "palette.placeholderText").evaluate().value<QColor>();
        const double r = contrasteEncre(encre, aide.alphaF(), papier, fond);
        QVERIFY2(r >= 4.5, qPrintable(QString("texte d'aide des champs : %1:1").arg(r, 0, 'f', 2)));
    }

    void themeCyanotypeChangeLaFenetre()
    {
        QQmlApplicationEngine moteur;
        moteur.setInitialProperties({{"partie", QVariant::fromValue(partie_.get())},
                                     {"atelier", QVariant::fromValue(atelier_.get())},
                                     {"preparation", QVariant::fromValue(preparation_.get())},
                                     {"parametres", QVariant::fromValue(parametres_.get())}});
        moteur.loadFromModule("RasendeRoboter", "Main");
        auto* fenetre = qobject_cast<QQuickWindow*>(moteur.rootObjects().first());
        QVERIFY(fenetre);
        QCOMPARE(fenetre->color(), QColor("#DCE4EB"));      // Calque par défaut
        parametres_->setSombre(true);
        QCOMPARE(fenetre->color(), QColor("#0A1E34"));      // Cyanotype
        parametres_->setSombre(false);
        QCOMPARE(fenetre->color(), QColor("#DCE4EB"));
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
