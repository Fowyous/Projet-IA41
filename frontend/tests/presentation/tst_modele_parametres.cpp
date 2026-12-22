// Tests du modèle de vue des paramètres (décision 41).
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "presentation/modele_parametres.hpp"

class TestModeleParametres : public QObject {
    Q_OBJECT

    QTemporaryDir dossier_;

private slots:
    void initTestCase()
    {
        QVERIFY(dossier_.isValid());
        // Les réglages des tests vont dans un dossier temporaire, jamais dans ceux de l'utilisateur.
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dossier_.path());
    }

    void init() { QSettings(QSettings::IniFormat, QSettings::UserScope, "RasendeRoboter", "Frontend").clear(); }

    void valeursParDefaut()
    {
        ModeleParametres m("en");
        QCOMPARE(m.langue(), QString("en"));       // la langue du système, faute de choix
        QVERIFY(!m.sombre());
        QVERIFY(!m.moinsAnimations());
        QCOMPARE(m.solveur(), QString("prolog"));
        QCOMPARE(m.algorithme(), QString("astar"));
        QVERIFY(!m.solveurBranche());
        QCOMPARE(ModeleParametres("fr").langue(), QString("fr")); // rien de mémorisé : chaque système garde sa langue
    }

    void langueDeSystemeInconnueDonneLeFrancais()
    {
        ModeleParametres m("de");
        QCOMPARE(m.langue(), QString("fr"));
    }

    void changementsMemorisesAussitot()
    {
        {
            ModeleParametres m("fr");
            m.setLangue("en");
            m.setSombre(true);
            m.setMoinsAnimations(true);
            m.setSolveur("python");
            m.setAlgorithme("ida");
        }
        ModeleParametres relu("fr");
        QCOMPARE(relu.langue(), QString("en"));
        QVERIFY(relu.sombre());
        QVERIFY(relu.moinsAnimations());
        QCOMPARE(relu.solveur(), QString("python"));
        QCOMPARE(relu.algorithme(), QString("ida"));
    }

    void choixDfsMemorise()
    {
        for (const QString& choix : {QString("iddfs"), QString("dfs")}) {
            ModeleParametres m("fr");
            m.setAlgorithme(choix);
            QCOMPARE(ModeleParametres("fr").algorithme(), choix);
        }
    }

    void valeursInvalidesIgnorees()
    {
        ModeleParametres m("fr");
        QSignalSpy langue(&m, &ModeleParametres::langueChanged);
        QSignalSpy solveur(&m, &ModeleParametres::solveurChanged);
        m.setLangue("klingon");
        m.setSolveur("cobol");
        m.setAlgorithme("glouton");
        QCOMPARE(m.langue(), QString("fr"));
        QCOMPARE(m.solveur(), QString("prolog"));
        QCOMPARE(m.algorithme(), QString("astar"));
        QCOMPARE(langue.count(), 0);
        QCOMPARE(solveur.count(), 0);
    }

    void signauxSeulementSiChangement()
    {
        ModeleParametres m("fr");
        QSignalSpy sombre(&m, &ModeleParametres::sombreChanged);
        m.setSombre(false);
        QCOMPARE(sombre.count(), 0);
        m.setSombre(true);
        m.setSombre(true);
        QCOMPARE(sombre.count(), 1);
    }

    void solveurBrancheSeSignale()
    {
        ModeleParametres m("fr");
        QSignalSpy spy(&m, &ModeleParametres::solveurChanged);
        m.setSolveurBranche(true);
        QVERIFY(m.solveurBranche());
        QCOMPARE(spy.count(), 1);
    }

    void langueImposeeNEstPasMemorisee()
    {
        ModeleParametres m("fr");
        m.imposerLangue("en");
        QCOMPARE(m.langue(), QString("en"));
        ModeleParametres relu("fr");
        QCOMPARE(relu.langue(), QString("fr"));
    }

    void retablirRevientAuxValeursDOrigine()
    {
        ModeleParametres m("fr");
        m.setLangue("en");
        m.setSombre(true);
        m.setMoinsAnimations(true);
        m.setSolveur("python");
        m.setAlgorithme("bfs");
        QSignalSpy langue(&m, &ModeleParametres::langueChanged);
        QSignalSpy sombre(&m, &ModeleParametres::sombreChanged);
        m.retablir();
        QCOMPARE(m.langue(), QString("fr"));
        QVERIFY(!m.sombre());
        QVERIFY(!m.moinsAnimations());
        QCOMPARE(m.solveur(), QString("prolog"));
        QCOMPARE(m.algorithme(), QString("astar"));
        QCOMPARE(langue.count(), 1);
        QCOMPARE(sombre.count(), 1);
        QCOMPARE(ModeleParametres("en").langue(), QString("en")); // plus de langue mémorisée : celle du système revient
        ModeleParametres relu("fr");
        QVERIFY(!relu.sombre());
        QCOMPARE(relu.solveur(), QString("prolog"));
    }

    void son()
    {
        // Décision 25 : volume des effets, volume de la musique des menus, et « couper le son » (tout).
        {
            ModeleParametres m("fr");
            QCOMPARE(m.volumeEffets(), 70);
            QCOMPARE(m.volumeMusique(), 50);
            QVERIFY(!m.sonCoupe());
            QSignalSpy son(&m, &ModeleParametres::sonChanged);
            m.setVolumeEffets(40);
            m.setVolumeMusique(30);
            m.setSonCoupe(true);
            QCOMPARE(son.count(), 3);
            m.setVolumeEffets(150); // borné
            QCOMPARE(m.volumeEffets(), 100);
            m.setVolumeMusique(-5);
            QCOMPARE(m.volumeMusique(), 0);
            m.setVolumeEffets(40);
            m.setVolumeMusique(30);
        }
        ModeleParametres relu("fr");
        QCOMPARE(relu.volumeEffets(), 40);
        QCOMPARE(relu.volumeMusique(), 30);
        QVERIFY(relu.sonCoupe());
        relu.retablir();
        QCOMPARE(relu.volumeEffets(), 70);
        QCOMPARE(relu.volumeMusique(), 50);
        QVERIFY(!relu.sonCoupe());
    }
};

QTEST_MAIN(TestModeleParametres)
#include "tst_modele_parametres.moc"
