#include "presentation/langue.hpp"

#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

namespace {
QTranslator& nosTextes() { static QTranslator t; return t; }   // vivent autant que l'application
QTranslator& textesDeQt() { static QTranslator t; return t; }
bool qtTraduit = false;
} // namespace

QString langueAuDemarrage(const QStringList& arguments, const QStringList& languesInterface)
{
    const qsizetype i = arguments.indexOf(QStringLiteral("--langue"));
    if (i >= 0 && i + 1 < arguments.size()) {
        const QString demandee = arguments[i + 1].toLower();
        if (demandee == QLatin1String("fr") || demandee == QLatin1String("en"))
            return demandee;
    }
    const QLocale affichage(languesInterface.value(0, QStringLiteral("fr")));
    return affichage.language() == QLocale::English ? QStringLiteral("en") : QStringLiteral("fr");
}

bool installerTraduction(QCoreApplication& app, const QString& langue)
{
    const bool anglais = langue == QLatin1String("en");
    // Nos textes ; le français est la langue source, son fichier ne contient que les pluriels (« 1 coup », « 3 coups »).
    QTranslator nouveau;
    if (!nouveau.load(anglais ? QStringLiteral(":/i18n/rasende_roboter_en.qm") : QStringLiteral(":/i18n/rasende_roboter_fr.qm")))
        return false; // rien n'a changé : ni la langue des textes, ni le format des nombres
    app.removeTranslator(&nosTextes());
    app.removeTranslator(&textesDeQt());
    (void)nosTextes().load(anglais ? QStringLiteral(":/i18n/rasende_roboter_en.qm") : QStringLiteral(":/i18n/rasende_roboter_fr.qm"));
    app.installTranslator(&nosTextes());
    // Les textes de Qt lui-même (Couper, Copier, Coller…) : Qt est écrit en anglais, il ne faut traduire que vers le français.
    qtTraduit = anglais || (textesDeQt().load(QStringLiteral("qt_fr"), QLibraryInfo::path(QLibraryInfo::TranslationsPath))
                            && app.installTranslator(&textesDeQt()));
    QLocale::setDefault(QLocale(anglais ? QLocale::English : QLocale::French,
                                anglais ? QLocale::UnitedKingdom : QLocale::France));
    return true;
}

bool traductionQtChargee() { return qtTraduit; }
