# Couche 3, partie : le déroulement d'une partie (réflexion, annonces, sablier, démonstration, résultat, fin, pause).
# Pur : chaque action est datée par l'appelant, aucune horloge n'est lue ici. Dépend de regles et donnees.
add_library(rr_partie STATIC
    src/partie.cpp
)
target_include_directories(rr_partie PUBLIC include)
target_link_libraries(rr_partie PUBLIC rr::donnees rr::regles)
rr_avertissements(rr_partie)
add_library(rr::partie ALIAS rr_partie)

if(RR_LOGIQUE_TESTS)
    add_executable(test_partie
        tests/principal.cpp
        tests/test_nouvelle.cpp
        tests/test_reflexion.cpp
        tests/test_demonstration.cpp
        tests/test_fin_pause.cpp
    )
    target_link_libraries(test_partie PRIVATE rr::partie rr::doctest)
    rr_avertissements(test_partie)
    add_test(NAME partie COMMAND test_partie)
endif()
