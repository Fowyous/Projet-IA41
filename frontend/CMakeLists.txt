cmake_minimum_required(VERSION 3.21)
project(RasendeRoboterFrontend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2 Multimedia Test LinguistTools)
# Traduction (décision 40) : textes écrits en français, anglais traduit.
qt_standard_project_setup(REQUIRES 6.8 I18N_SOURCE_LANGUAGE fr I18N_TRANSLATED_LANGUAGES en)
enable_testing()

# Les tests trouvent les DLL de Qt et de MinGW même lancés sans le préréglage CMake.
get_filename_component(RR_DOSSIER_COMPILATEUR "${CMAKE_CXX_COMPILER}" DIRECTORY)
function(rr_ajouter_test nom)
    add_test(NAME ${nom} COMMAND ${nom})
    set_tests_properties(${nom} PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:${QT6_INSTALL_PREFIX}/${QT6_INSTALL_BINS};PATH=path_list_prepend:${RR_DOSSIER_COMPILATEUR};QT_QPA_PLATFORM=set:offscreen")
endfunction()

# Couche 3 : ports (C++ pur, sans Qt)
add_library(rr_ports STATIC src/ports/types.cpp src/ports/partie.cpp)
target_include_directories(rr_ports PUBLIC src)

# Couche 4a : adaptateurs de développement (C++ pur, sans Qt)
add_library(rr_fausse_logique STATIC
    src/adaptateurs/fausse_logique/position_de_test.cpp
    src/adaptateurs/fausse_logique/fausse_logique.cpp
    src/adaptateurs/fausse_logique/faux_solveur.cpp
    src/adaptateurs/fausse_logique/fausse_partie.cpp
    src/adaptateurs/fausse_logique/faux_atelier.cpp
)
target_link_libraries(rr_fausse_logique PUBLIC rr_ports)

# La logique du jeu (modèle rr::model et données rr::donnees), dans le dossier logique/ du dépôt.
# Construite depuis la racine du dépôt, elle est déjà là ; construite depuis frontend/ seul, elle est ajoutée ici.
if(NOT TARGET rr::donnees)
    set(RR_LOGIQUE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../logique" CACHE PATH "Dossier de la logique du jeu")
    if(NOT EXISTS "${RR_LOGIQUE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR "Logique du jeu introuvable : ${RR_LOGIQUE_DIR} (régler RR_LOGIQUE_DIR)")
    endif()
    set(RR_LOGIQUE_TESTS OFF CACHE BOOL "Les tests de la logique se lancent depuis la racine ou son dossier" FORCE)
    add_subdirectory("${RR_LOGIQUE_DIR}" logique)
endif()

# Couche 4b : adaptateur de la vraie logique (C++ pur, sans Qt)
add_library(rr_logique_reelle STATIC src/adaptateurs/logique_reelle/logique_reelle.cpp)
target_link_libraries(rr_logique_reelle PUBLIC rr_ports PRIVATE rr::donnees)

# Couche 4c : client des solveurs de l'IA (Qt Core : QProcess et JSON). Le dossier ia/ du dépôt est retrouvé
# par RR_DOSSIER_IA (variable d'environnement au lancement, sinon celle-ci).
set(RR_DOSSIER_IA "${CMAKE_CURRENT_SOURCE_DIR}/../ia" CACHE PATH "Dossier des solveurs de l'IA")
add_library(rr_client_solveurs STATIC src/adaptateurs/solveurs/client_solveurs.cpp)
target_link_libraries(rr_client_solveurs PUBLIC rr_ports Qt6::Core)
target_compile_definitions(rr_client_solveurs PUBLIC RR_DOSSIER_IA="${RR_DOSSIER_IA}")
qt_add_executable(tst_client_solveurs tests/contrat/tst_client_solveurs.cpp)
target_link_libraries(tst_client_solveurs PRIVATE rr_client_solveurs rr_logique_reelle Qt6::Test)
rr_ajouter_test(tst_client_solveurs)

# Tests de contrat : chacun s'exécute sur la doublure puis sur la vraie logique.
qt_add_executable(tst_port_jeu tests/contrat/tst_port_jeu.cpp)
target_link_libraries(tst_port_jeu PRIVATE rr_fausse_logique rr_logique_reelle Qt6::Test)
rr_ajouter_test(tst_port_jeu)
qt_add_executable(tst_logique_reelle tests/contrat/tst_logique_reelle.cpp)
target_link_libraries(tst_logique_reelle PRIVATE rr_fausse_logique rr_logique_reelle Qt6::Test)
rr_ajouter_test(tst_logique_reelle)
qt_add_executable(tst_port_solveur tests/contrat/tst_port_solveur.cpp)
target_link_libraries(tst_port_solveur PRIVATE rr_fausse_logique Qt6::Test)
rr_ajouter_test(tst_port_solveur)
qt_add_executable(tst_port_atelier tests/contrat/tst_port_atelier.cpp)
target_link_libraries(tst_port_atelier PRIVATE rr_fausse_logique Qt6::Test)
rr_ajouter_test(tst_port_atelier)
qt_add_executable(tst_port_partie tests/contrat/tst_port_partie.cpp)
target_link_libraries(tst_port_partie PRIVATE rr_fausse_logique rr_logique_reelle Qt6::Test)
rr_ajouter_test(tst_port_partie)

# Couche 2 et 1 : modèles de vue (C++) et écrans (QML), dans le module QML RasendeRoboter
qt_add_library(rr_presentation STATIC)
set_source_files_properties(qml/commun/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(rr_presentation
    URI RasendeRoboter
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/commun/Theme.qml
        qml/plan/Planche.qml
        qml/plan/Murs.qml
        qml/plan/Cible.qml
        qml/plan/Robot.qml
        qml/plan/Trace.qml
        qml/plan/Diagonales.qml
        qml/plan/robots/Radar.qml
        qml/plan/robots/Verin.qml
        qml/plan/robots/Boussole.qml
        qml/plan/robots/Jauge.qml
        qml/plan/robots/Nadir.qml
        qml/plan/robots/Oeil.qml
        qml/ecrans/EcranPartie.qml
        qml/ecrans/EcranAccueil.qml
        qml/ecrans/EcranPreparation.qml
        qml/commun/Bouton.qml
        qml/commun/Segments.qml
        qml/commun/CarteReglage.qml
        qml/ecrans/EcranParametres.qml
        qml/cartouche/BandePhases.qml
        qml/cartouche/LigneJoueur.qml
        qml/cartouche/PaveChiffres.qml
        qml/cartouche/Nomenclature.qml
        qml/cartouche/PanneauIA.qml
        qml/cartouche/Escalier.qml
        qml/ecrans/EcranFinPartie.qml
        qml/ecrans/EcranAtelier.qml
        qml/ecrans/Pause.qml
        qml/ecrans/EcranRegles.qml
        qml/regles/Scene.qml
        qml/regles/CarteRegle.qml
    SOURCES
        src/presentation/modele_robots.hpp src/presentation/modele_robots.cpp
        src/presentation/modele_partie.hpp src/presentation/modele_partie.cpp
        src/presentation/modele_ia.hpp src/presentation/modele_ia.cpp
        src/presentation/modele_atelier.hpp src/presentation/modele_atelier.cpp
        src/presentation/conversions.hpp
        src/presentation/langue.hpp src/presentation/langue.cpp
        src/presentation/modele_joueurs.hpp src/presentation/modele_joueurs.cpp
        src/presentation/modele_preparation.hpp src/presentation/modele_preparation.cpp
        src/presentation/bruitages.hpp src/presentation/bruitages.cpp
        src/presentation/modele_parametres.hpp src/presentation/modele_parametres.cpp
)
target_link_libraries(rr_presentation PUBLIC Qt6::Quick Qt6::QuickControls2 rr_ports)
# Le code d'enregistrement QML généré par Qt inclut les en-têtes par leur seul nom.
target_include_directories(rr_presentation PRIVATE src/presentation)

qt_add_executable(tst_modele_partie tests/presentation/tst_modele_partie.cpp)
target_link_libraries(tst_modele_partie PRIVATE rr_presentation rr_fausse_logique Qt6::Test)
rr_ajouter_test(tst_modele_partie)
qt_add_executable(tst_modele_atelier tests/presentation/tst_modele_atelier.cpp)
target_link_libraries(tst_modele_atelier PRIVATE rr_presentation rr_fausse_logique rr_logique_reelle Qt6::Test)
rr_ajouter_test(tst_modele_atelier)
qt_add_executable(tst_modele_ia tests/presentation/tst_modele_ia.cpp)
target_link_libraries(tst_modele_ia PRIVATE rr_presentation rr_fausse_logique Qt6::Test)
rr_ajouter_test(tst_modele_ia)
qt_add_executable(tst_modele_manche tests/presentation/tst_modele_manche.cpp)
target_link_libraries(tst_modele_manche PRIVATE rr_presentation rr_fausse_logique rr_logique_reelle Qt6::Test)
rr_ajouter_test(tst_modele_manche)
qt_add_executable(tst_modele_preparation tests/presentation/tst_modele_preparation.cpp)
target_link_libraries(tst_modele_preparation PRIVATE rr_presentation Qt6::Test)
rr_ajouter_test(tst_modele_preparation)
qt_add_executable(tst_modele_parametres tests/presentation/tst_modele_parametres.cpp)
target_link_libraries(tst_modele_parametres PRIVATE rr_presentation Qt6::Test)
rr_ajouter_test(tst_modele_parametres)
qt_add_executable(tst_traduction tests/presentation/tst_traduction.cpp)
target_link_libraries(tst_traduction PRIVATE rr_presentation Qt6::Test)
target_compile_definitions(tst_traduction PRIVATE RR_DOSSIER_QML="${CMAKE_CURRENT_SOURCE_DIR}/qml"
    RR_FICHIER_TS_EN="${CMAKE_CURRENT_SOURCE_DIR}/traductions/rasende_roboter_en.ts"
    RR_DOSSIER_SRC="${CMAKE_CURRENT_SOURCE_DIR}/src")
rr_ajouter_test(tst_traduction)
qt_add_executable(tst_ecrans tests/qml/tst_ecrans.cpp)
target_link_libraries(tst_ecrans PRIVATE rr_presentation rr_presentationplugin rr_fausse_logique Qt6::Test)
rr_ajouter_test(tst_ecrans)
# Polices de Windows pour la plateforme hors écran : les largeurs de texte mesurées sont les vraies.
set_property(TEST tst_ecrans APPEND PROPERTY ENVIRONMENT_MODIFICATION "QT_QPA_FONTDIR=set:C:/Windows/Fonts")

qt_add_executable(rasende_roboter src/app/main.cpp src/app/sons.hpp src/app/sons.cpp)
target_link_libraries(rasende_roboter PRIVATE rr_presentation rr_presentationplugin rr_fausse_logique rr_logique_reelle
    rr_client_solveurs Qt6::Multimedia)
set_target_properties(rasende_roboter PROPERTIES WIN32_EXECUTABLE ON)
# Logo (ressources/icone.svg, rendu par outils/rendre_icone.cpp) : icône de la fenêtre, et de l'exécutable sous
# Windows (le .rc est écrit avec le chemin absolu de l'icône, que windres ne cherche pas à côté du .rc).
qt_add_resources(rasende_roboter "icone" PREFIX "/icone" BASE ressources
    FILES ressources/icone-16.png ressources/icone-32.png ressources/icone-48.png ressources/icone-256.png)
# Bruitages (décision 27, ressources/sons/SOURCES.md).
qt_add_resources(rasende_roboter "sons" PREFIX "/sons" BASE ressources/sons
    FILES ressources/sons/annonce.ogg ressources/sons/demonstration.ogg ressources/sons/coup.ogg
          ressources/sons/echec.ogg ressources/sons/reussite.ogg ressources/sons/fin.ogg
          ressources/sons/musique-menus.ogg)
if(WIN32)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/rasende_roboter.rc"
        "IDI_ICON1 ICON \"${CMAKE_CURRENT_SOURCE_DIR}/ressources/icone.ico\"\n")
    # Bibliothèque à part : windres (MinGW) échoue sur les chemins d'en-têtes à espaces de l'application.
    add_library(rr_icone OBJECT "${CMAKE_CURRENT_BINARY_DIR}/rasende_roboter.rc")
    set_target_properties(rr_icone PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_sources(rasende_roboter PRIVATE $<TARGET_OBJECTS:rr_icone>)
endif()

# Traductions (décision 40) : update_translations met à jour le .ts (lupdate), release_translations produit
# les .qm, intégrés dans l'application et le test sous :/i18n.
qt_add_translations(TARGETS rasende_roboter tst_traduction tst_modele_ia tst_modele_atelier tst_ecrans
    SOURCE_TARGETS rr_presentation
    TS_FILE_DIR traductions
    TS_FILE_BASE rasende_roboter
    LUPDATE_OPTIONS -no-obsolete)
