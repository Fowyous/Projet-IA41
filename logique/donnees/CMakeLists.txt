# Couche 2, donnees : faces des plateaux (sourcées, donnees/faces/SOURCES.md), assemblage, notation.
# Ne dépend que du modèle (rr::model). faces_donnees.cpp est généré par outils/generer_faces.ps1 : ne pas le modifier à la main.
add_library(rr_donnees STATIC
    src/face.cpp
    src/faces_donnees.cpp
    src/assembleur.cpp
    src/controleur.cpp
    src/notation.cpp
    src/validation.cpp
    src/tirage.cpp
)
target_include_directories(rr_donnees PUBLIC include)
target_link_libraries(rr_donnees PUBLIC rr::model)
rr_avertissements(rr_donnees)
add_library(rr::donnees ALIAS rr_donnees)

if(RR_LOGIQUE_TESTS)
    add_executable(test_donnees
        tests/principal.cpp
        tests/test_faces.cpp
        tests/test_assembleur.cpp
        tests/test_controleur.cpp
        tests/test_dispositions.cpp
        tests/test_notation.cpp
        tests/test_conformite.cpp
        tests/test_validation.cpp
        tests/test_tirage.cpp
        tests/test_reconnaissance.cpp
        tests/conformite/kevin_cox.cpp
    )
    target_include_directories(test_donnees PRIVATE tests)
    # Positions publiées (Kevin Cox, Apache-2.0 ; BGG) : lues par les tests de conformité.
    target_compile_definitions(test_donnees PRIVATE RR_DOSSIER_POSITIONS="${CMAKE_CURRENT_SOURCE_DIR}/tests/positions")
    target_link_libraries(test_donnees PRIVATE rr::donnees rr::doctest)
    rr_avertissements(test_donnees)
    add_test(NAME donnees COMMAND test_donnees)
endif()
