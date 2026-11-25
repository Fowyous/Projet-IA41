// Tests de la traduction (décisions 26, 31, 40) : langue au démarrage, fichier anglais intégré.
#include <QtTest>

#include <QDirIterator>
#include <QRegularExpression>
#include <QSettings>
#include <QTemporaryDir>
#include <QTranslator>

#include "presentation/langue.hpp"
#include "presentation/modele_ia.hpp"
#include "presentation/modele_preparation.hpp"

namespace {

// Traducteur de test : met en majuscules les noms de niveau de l'IA, ne traduit rien d'autre.
class TraducteurNiveaux final : public QTranslator {
public:
    QString translate(const char*, const char* source, const char*, int) const override
    {
        const QString s = QString::fromUtf8(source);
        return (s == "facile" || s == "moyen" || s == "difficile") ? s.toUpper() : QString();
    }
    bool isEmpty() const override { return false; }
};

} // namespace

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

    void aucunTexteQmlNonMarque()
    {
        // Tout texte affiché d'au moins deux lettres passe par qsTr (décision 33), sinon il échappe au .ts.
        // (Chaînes ordinaires : moc ne lit pas bien une chaîne brute qui contient des guillemets.)
        static const QRegularExpression litteral(
            QStringLiteral("(?:\\btext|placeholderText|title|displayText)\\s*:\\s*\"([^\"]*)\""));
        static const QRegularExpression lettres(QStringLiteral("[A-Za-zÀ-ÿ]{2,}"));
        QStringList fautes;
        QDirIterator it(RR_DOSSIER_QML, {"*.qml"}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            QFile f(it.next());
            QVERIFY(f.open(QIODevice::ReadOnly));
            int n = 0;
            for (const QString& ligne : QString::fromUtf8(f.readAll()).split('\n')) {
                ++n;
                const auto m = litteral.match(ligne);
                static const QRegularExpression echappement(QStringLiteral("\\\\u[0-9A-Fa-f]{4}")); // « ︎ »
                if (m.hasMatch() && lettres.match(m.captured(1).remove(echappement)).hasMatch())
                    fautes << QString("%1:%2 %3").arg(QFileInfo(f.fileName()).fileName()).arg(n).arg(ligne.trimmed());
            }
        }
        QVERIFY2(fautes.isEmpty(), qPrintable(fautes.join('\n')));
    }

    void nombresAuFormatDeLaLangue()
    {
        const rr::FinRecherche fin{rr::Solution{{{rr::Couleur::Rouge, rr::Direction::Est}}, true},
                                   {{1, 32957, false}}, 10000, "faux solveur"};
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedKingdom));
        QVERIFY2(ModeleIA::textePreuve(fin).contains("32,957"), qPrintable(ModeleIA::textePreuve(fin)));
        QVERIFY(ModeleIA::textePreuve(fin).contains("10.0"));
        QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
        QVERIFY2(!ModeleIA::textePreuve(fin).contains("32,957"), qPrintable(ModeleIA::textePreuve(fin)));
        QVERIFY(ModeleIA::textePreuve(fin).contains("10,0"));
    }

    void nomDuNiveauTraduisible()
    {
        QTemporaryDir dossier;
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dossier.path());
        TraducteurNiveaux traducteur;
        QCoreApplication::installTranslator(&traducteur);
        ModelePreparation m;
        m.ajouterIA();
        const QString nom = m.prenoms().last();
        QCoreApplication::removeTranslator(&traducteur);
        QVERIFY2(nom.contains("MOYEN"), qPrintable(nom));
        QCOMPARE(m.niveaux().last(), QString("moyen")); // la clé interne ne change pas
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
