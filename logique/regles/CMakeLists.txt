# Couche 1, regles : le cœur pur (plateau, déplacements, jugement d'une solution). Ne dépend de rien.
add_library(rr_regles STATIC
    src/plateau.cpp
    src/deplacement.cpp
    src/rule_engine.cpp
    src/verification.cpp
)
target_include_directories(rr_regles PUBLIC include)
rr_avertissements(rr_regles)
add_library(rr::regles ALIAS rr_regles)

if(RR_LOGIQUE_TESTS)
    add_executable(test_regles
        tests/principal.cpp
        tests/test_directions.cpp
        tests/test_case.cpp
        tests/test_cible.cpp
        tests/test_plateau.cpp
        tests/test_etat.cpp
        tests/test_deplacement.cpp
        tests/test_diagonales.cpp
        tests/test_rule_engine.cpp
        tests/test_verification.cpp
    )
    target_link_libraries(test_regles PRIVATE rr::regles rr::doctest)
    rr_avertissements(test_regles)
    add_test(NAME regles COMMAND test_regles)
endif()
