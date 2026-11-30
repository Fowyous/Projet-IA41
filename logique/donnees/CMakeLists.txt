# Couche 2, donnees : faces des plateaux (sourcées, donnees/faces/SOURCES.md), assemblage, notation.
# Ne dépend que de regles. faces_donnees.cpp est généré par outils/generer_faces.ps1 : ne pas le modifier à la main.
add_library(rr_donnees STATIC
    src/face.cpp
    src/faces_donnees.cpp
    src/assembleur.cpp
    src/controleur.cpp
)
target_include_directories(rr_donnees PUBLIC include)
target_link_libraries(rr_donnees PUBLIC rr::regles)
rr_avertissements(rr_donnees)
add_library(rr::donnees ALIAS rr_donnees)

if(RR_LOGIQUE_TESTS)
    add_executable(test_donnees
        tests/principal.cpp
        tests/test_faces.cpp
        tests/test_assembleur.cpp
        tests/test_controleur.cpp
        tests/test_dispositions.cpp
    )
    target_link_libraries(test_donnees PRIVATE rr::donnees rr::doctest)
    rr_avertissements(test_donnees)
    add_test(NAME donnees COMMAND test_donnees)
endif()
