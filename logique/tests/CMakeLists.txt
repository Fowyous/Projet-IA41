# Tests du modèle (doctest) : un fichier par classe ou par sujet.
add_executable(test_model
    principal.cpp
    test_defauts.cpp
    test_surete.cpp
    test_plateaux.cpp
    test_reflexion.cpp
    test_demonstration.cpp
    test_fin_pause.cpp
    test_verification.cpp
    test_types.cpp
)
target_link_libraries(test_model PRIVATE rr::model rr::doctest)
add_test(NAME model COMMAND test_model)
rr_avertissements(test_model)
