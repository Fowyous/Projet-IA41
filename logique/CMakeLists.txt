# Logique du jeu Rasende Roboter : règles, données, déroulement d'une partie (docs/logique/brainstorming.md).
# Autonome : se construit et se teste seule, sans la vue SFML ni le frontend.
cmake_minimum_required(VERSION 3.21)
project(RasendeRoboterLogique VERSION 0.1.0 LANGUAGES CXX)

# C++20 (décision B6) : compris par g++ 10+ (Linux), MinGW 13 (Qt) et MSVC.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(RR_LOGIQUE_TESTS "Construire les tests de la logique" ON)
option(RR_AVERTISSEMENTS_BLOQUANTS "Un avertissement du compilateur fait échouer la construction" ON)

include(cmake/Avertissements.cmake)

if(RR_LOGIQUE_TESTS)
    enable_testing()
    # doctest 2.5.3 (MIT, externe/doctest/LICENSE.txt), un seul en-tête versionné : aucune dépendance à installer.
    add_library(rr_doctest INTERFACE)
    target_include_directories(rr_doctest SYSTEM INTERFACE externe)  # #include <doctest/doctest.h>
    add_library(rr::doctest ALIAS rr_doctest)
endif()

add_subdirectory(model)
if(RR_LOGIQUE_TESTS)
    add_subdirectory(tests)
endif()
add_subdirectory(regles)
add_subdirectory(donnees)
add_subdirectory(partie)
