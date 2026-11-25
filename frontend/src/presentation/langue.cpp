#include "presentation/langue.hpp"

#include <QTranslator>

QString langueAuDemarrage(const QStringList& arguments, const QLocale& systeme)
{
    const qsizetype i = arguments.indexOf(QStringLiteral("--langue"));
    if (i >= 0 && i + 1 < arguments.size()) {
        const QString demandee = arguments[i + 1].toLower();
        if (demandee == QLatin1String("fr") || demandee == QLatin1String("en"))
            return demandee;
    }
    return systeme.language() == QLocale::English ? QStringLiteral("en") : QStringLiteral("fr");
}

bool installerTraduction(QCoreApplication& app, const QString& langue)
{
    static QTranslator traducteur; // vit autant que l'application
    app.removeTranslator(&traducteur);
    const bool anglais = langue == QLatin1String("en");
    QLocale::setDefault(QLocale(anglais ? QLocale::English : QLocale::French,
                                anglais ? QLocale::UnitedKingdom : QLocale::France));
    if (!anglais)
        return true; // le français est la langue source : rien à charger
    if (!traducteur.load(QStringLiteral(":/i18n/rasende_roboter_en.qm")))
        return false;
    return app.installTranslator(&traducteur);
}
