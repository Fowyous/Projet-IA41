#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QtQml/qqmlextensionplugin.h>

#include <random>

#include "adaptateurs/logique_reelle/logique_reelle.hpp"
#include "adaptateurs/solveurs/client_solveurs.hpp"
#include "app/sons.hpp"
#include "presentation/bruitages.hpp"
#include "presentation/langue.hpp"
#include "presentation/modele_atelier.hpp"
#include "presentation/modele_parametres.hpp"
#include "presentation/modele_partie.hpp"
#include "presentation/modele_preparation.hpp"

Q_IMPORT_QML_PLUGIN(RasendeRoboterPlugin)

int main(int argc, char* argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("RasendeRoboter"); // dossier de données (bibliothèque de planches)
    QCoreApplication::setApplicationName("Frontend");
    QIcon logo; // barre de titre, barre des tâches, Alt+Tab : la bonne taille est choisie
    for (const int taille : {16, 32, 48, 256})
        logo.addFile(QStringLiteral(":/icone/icone-%1.png").arg(taille), QSize(taille, taille));
    QGuiApplication::setWindowIcon(logo);
    // Langue (décisions 40 et 41) : --langue fr|en, sinon le choix mémorisé dans les Paramètres, sinon celle du
    // système (français ou anglais), sinon le français.
    const QString langueSysteme = langueAuDemarrage({}, QLocale::system().uiLanguages());
    ModeleParametres parametres(langueSysteme);
    if (app.arguments().contains(QStringLiteral("--langue")))
        parametres.imposerLangue(langueAuDemarrage(app.arguments(), QLocale::system().uiLanguages()));
    if (!installerTraduction(app, parametres.langue()))
        qWarning("Traduction « %s » introuvable : textes en français.", qPrintable(parametres.langue()));
    QQuickStyle::setStyle("Basic");

    // La vraie logique (jonction, décision 32), une graine par lancement, et les vrais solveurs (décision 7) :
    // celui choisi dans les Paramètres, lancé à chaque recherche depuis le dossier ia/ du dépôt.
    rr::LogiqueReelle jeu(rr::horlogeSysteme(), std::random_device{}());
    const QString dossierIa = qEnvironmentVariable("RR_DOSSIER_IA", QStringLiteral(RR_DOSSIER_IA));
    rr::ClientSolveurs solveur(
        [&] { return rr::commandeSolveur(dossierIa, parametres.solveur(), parametres.algorithme()); },
        [&jeu](const rr::EtatPartie& p) { return jeu.reference(p); });
    // État du solveur dans les Paramètres : vérifié au lancement et à chaque changement de solveur.
    QString solveurVerifie;
    auto verifierSolveur = [&] {
        const QString choix = parametres.solveur() + '/' + parametres.algorithme();
        if (choix == solveurVerifie)
            return; // setSolveurBranche émet aussi solveurChanged
        solveurVerifie = choix;
        parametres.setSolveurBranche(false);
        solveur.verifier([&parametres, &solveurVerifie, choix](const QString& nom) {
            if (choix == solveurVerifie) // réponse d'un ancien choix : ignorée
                parametres.setSolveurBranche(!nom.isEmpty());
        });
    };
    QObject::connect(&parametres, &ModeleParametres::solveurChanged, &app, verifierSolveur);
    verifierSolveur();
    ModelePartie partie(jeu, solveur);
    ModelePreparation preparation;
    ModeleAtelier atelier(jeu, solveur);

    // Bruitages et musique des menus (décisions 27, 44, 45) : la partie dit quand, Sons joue au volume des Paramètres.
    Sons sons(parametres);
    Bruitages bruitages(partie, [&sons](const QString& son) { sons.jouer(son); });
    MusiqueDesMenus musique(partie, [&sons](bool joue) { sons.musique(joue); });

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    // Changement de langue depuis les Paramètres : les textes QML se réécrivent aussitôt, et les modèles
    // qui fabriquent des phrases (raison d'invalidité, messages) les refont.
    QObject::connect(&parametres, &ModeleParametres::langueChanged, &app, [&] {
        if (!installerTraduction(app, parametres.langue()))
            return;
        engine.retranslate();
        emit preparation.changed();
        emit partie.etatChanged();
        emit atelier.refusChanged();       // le refus et la preuve de l'Atelier se relisent dans la nouvelle langue
        emit atelier.resolutionChanged();
    });
    engine.setInitialProperties({{"partie", QVariant::fromValue(&partie)},
                                 {"preparation", QVariant::fromValue(&preparation)},
                                 {"atelier", QVariant::fromValue(&atelier)},
                                 {"parametres", QVariant::fromValue(&parametres)}});
    engine.loadFromModule("RasendeRoboter", "Main");
    return app.exec();
}
