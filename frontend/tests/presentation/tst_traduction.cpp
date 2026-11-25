// Tests de la traduction (décisions 26, 31, 40) : langue au démarrage, fichier anglais intégré.
#include <QtTest>

#include "presentation/langue.hpp"

class TestTraduction : public QObject {
    Q_OBJECT

private slots:
    void langueAuDemarrage()
    {
        const QStringList sansOption{"rasende_roboter"};
        QCOMPARE(::langueAuDemarrage(sansOption, QLocale(QLocale::French, QLocale::France)), QString("fr"));
        QCOMPARE(::langueAuDemarrage(sansOption, QLocale(QLocale::English, QLocale::UnitedStates)), QString("en"));
        QCOMPARE(::langueAuDemarrage(sansOption, QLocale(QLocale::German, QLocale::Germany)), QString("fr"));
        QCOMPARE(::langueAuDemarrage({"rasende_roboter", "--langue", "en"}, QLocale(QLocale::French)), QString("en"));
        QCOMPARE(::langueAuDemarrage({"rasende_roboter", "--langue", "fr"}, QLocale(QLocale::English)), QString("fr"));
        QCOMPARE(::langueAuDemarrage({"rasende_roboter", "--langue", "xx"}, QLocale(QLocale::English)), QString("en"));
        QCOMPARE(::langueAuDemarrage({"rasende_roboter", "--langue"}, QLocale(QLocale::French)), QString("fr"));
    }

    void fichierAnglaisCharge()
    {
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "en"));
        QCOMPARE(QLocale().language(), QLocale::English);
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "fr"));
        QCOMPARE(QLocale().language(), QLocale::French);
    }
};

QTEST_GUILESS_MAIN(TestTraduction)
#include "tst_traduction.moc"
