// Tests de la traduction (décisions 26, 31, 40) : langue au démarrage, fichier anglais intégré.
#include <QtTest>

#include <QDirIterator>
#include <QXmlStreamReader>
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
        // Revue : c'est la langue d'AFFICHAGE de Windows (uiLanguages) qui compte, pas son format régional.
        const QStringList sansOption{"rasende_roboter"};
        QCOMPARE(::langueAuDemarrage(sansOption, {"fr-FR"}), QString("fr"));
        QCOMPARE(::langueAuDemarrage(sansOption, {"en-US", "fr-FR"}), QString("en"));
        QCOMPARE(::langueAuDemarrage(sansOption, {"en-GB"}), QString("en"));
        QCOMPARE(::langueAuDemarrage(sansOption, {"de-DE"}), QString("fr"));
        QCOMPARE(::langueAuDemarrage(sansOption, {}), QString("fr"));
        QCOMPARE(::langueAuDemarrage({"rasende_roboter", "--langue", "en"}, {"fr-FR"}), QString("en"));
        QCOMPARE(::langueAuDemarrage({"rasende_roboter", "--langue", "fr"}, {"en-US"}), QString("fr"));
        QCOMPARE(::langueAuDemarrage({"rasende_roboter", "--langue", "xx"}, {"en-US"}), QString("en"));
        QCOMPARE(::langueAuDemarrage({"rasende_roboter", "--langue"}, {"fr-FR"}), QString("fr"));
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

    void tsAJour()
    {
        // Revue : un qsTr/tr ajouté sans relancer update_translations s'afficherait en français en anglais.
        QFile f(RR_FICHIER_TS_EN);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QSet<QString> sources;
        QXmlStreamReader xml(&f);
        while (!xml.atEnd())
            if (xml.readNext() == QXmlStreamReader::StartElement && xml.name() == QLatin1String("source"))
                sources.insert(xml.readElementText());
        static const QRegularExpression marque(
            QStringLiteral("(?:\\bqsTr|\\btr|translate\\(\"\\w+\",\\s*)\\(?\"((?:[^\"\\\\]|\\\\.)*)\""));
        QStringList absents;
        for (const char* racine : {RR_DOSSIER_QML, RR_DOSSIER_SRC}) {
            QDirIterator it(racine, {"*.qml", "*.cpp"}, QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                QFile source(it.next());
                QVERIFY(source.open(QIODevice::ReadOnly));
                auto m = marque.globalMatch(QString::fromUtf8(source.readAll()));
                while (m.hasNext()) {
                    QString texte = m.next().captured(1);
                    texte.replace(QStringLiteral("\\\""), QStringLiteral("\"")).replace(QStringLiteral("\\n"), QStringLiteral("\n"));
                    if (!texte.isEmpty() && !sources.contains(texte))
                        absents << QFileInfo(source.fileName()).fileName() + " : " + texte;
                }
            }
        }
        QVERIFY2(absents.isEmpty(), qPrintable("Relancer update_translations :\n" + absents.join('\n')));
    }

    void traductionsDeQtChargees()
    {
        // Revue : les textes de Qt lui-même (menu Couper/Copier/Coller des champs) suivent la langue.
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "fr"));
        QVERIFY(traductionQtChargee());
    }

    void anglaisComplet()
    {
        // Décision 40 : l'anglais est traduit en entier, pluriels compris.
        QFile f(RR_FICHIER_TS_EN);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QXmlStreamReader xml(&f);
        QStringList manquantes;
        QString source;
        bool pluriel = false;
        while (!xml.atEnd()) {
            xml.readNext();
            if (!xml.isStartElement())
                continue;
            if (xml.name() == QLatin1String("message"))
                pluriel = xml.attributes().value("numerus") == QLatin1String("yes");
            else if (xml.name() == QLatin1String("source"))
                source = xml.readElementText();
            else if (xml.name() == QLatin1String("translation")) {
                const bool inachevee = xml.attributes().value("type") == QLatin1String("unfinished");
                if (pluriel) {
                    int formes = 0;
                    bool vide = inachevee;
                    while (!(xml.isEndElement() && xml.name() == QLatin1String("translation"))) {
                        xml.readNext();
                        if (xml.isStartElement() && xml.name() == QLatin1String("numerusform")) {
                            ++formes;
                            vide = vide || xml.readElementText().isEmpty();
                        }
                    }
                    if (vide || formes < 2)
                        manquantes << source;
                } else if (inachevee || xml.readElementText().isEmpty()) {
                    manquantes << source;
                }
            }
        }
        QVERIFY2(!xml.hasError(), qPrintable(xml.errorString()));
        QVERIFY2(manquantes.isEmpty(), qPrintable(manquantes.join('\n')));
    }

    void pluriels()
    {
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "en"));
        QCOMPARE(QCoreApplication::translate("ModelePartie", "Optimum : %n coup(s)", "", 1), QString("Optimum: 1 move"));
        QCOMPARE(QCoreApplication::translate("ModelePartie", "Optimum : %n coup(s)", "", 3), QString("Optimum: 3 moves"));
        QVERIFY(installerTraduction(*QCoreApplication::instance(), "fr"));
        QCOMPARE(QCoreApplication::translate("ModelePartie", "Optimum : %n coup(s)", "", 1), QString("Optimum : 1 coup"));
        QCOMPARE(QCoreApplication::translate("ModelePartie", "Optimum : %n coup(s)", "", 3), QString("Optimum : 3 coups"));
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
