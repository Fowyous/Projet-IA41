#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QTimer>
#include <QtQml/qqmlextensionplugin.h>

#include "adaptateurs/fausse_logique/fausse_logique.hpp"
#include "adaptateurs/fausse_logique/faux_solveur.hpp"
#include "presentation/langue.hpp"
#include "presentation/modele_atelier.hpp"
#include "presentation/modele_partie.hpp"
#include "presentation/modele_preparation.hpp"

Q_IMPORT_QML_PLUGIN(RasendeRoboterPlugin)

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("RasendeRoboter"); // dossier de données (bibliothèque de planches)
    QCoreApplication::setApplicationName("Frontend");
    // Langue (décision 40) : --langue fr|en, sinon celle du système (français ou anglais), sinon le français.
    const QString langue = langueAuDemarrage(app.arguments(), QLocale::system().uiLanguages());
    if (!installerTraduction(app, langue))
        qWarning("Traduction « %s » introuvable : textes en français.", qPrintable(langue));
    QQuickStyle::setStyle("Basic");

    // Adaptateurs de développement (décision 32) ; la jonction réelle les remplacera.
    rr::FausseLogique jeu;
    rr::FauxSolveur solveur([&app](std::int64_t delaiMs, std::function<void()> action) {
        QTimer::singleShot(std::chrono::milliseconds(delaiMs), &app, std::move(action));
    });
    ModelePartie partie(jeu, solveur);
    ModelePreparation preparation;
    ModeleAtelier atelier(jeu, solveur);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.setInitialProperties({{"partie", QVariant::fromValue(&partie)},
                                 {"preparation", QVariant::fromValue(&preparation)},
                                 {"atelier", QVariant::fromValue(&atelier)}});
    engine.loadFromModule("RasendeRoboter", "Main");
    return app.exec();
}
