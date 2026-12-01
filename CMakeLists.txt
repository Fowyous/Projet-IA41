# Rasende Roboter (AI41, UTBM) : le projet entier.
#   logique/   règles, plateaux et déroulement d'une partie (C++20, sans dépendance), avec ses tests ;
#   frontend/  l'application Qt 6 (QML), qui joue sur la logique ;
#   ia/        les solveurs (Python, Prolog), programmes séparés lancés par l'application.
# Chaque dossier C++ se construit aussi seul (voir son README).
cmake_minimum_required(VERSION 3.21)
project(RasendeRoboter LANGUAGES CXX)

option(RR_FRONTEND "Construire l'application Qt (frontend/), qui demande Qt 6.8 ou plus récent" ON)

enable_testing()
add_subdirectory(logique)
if(RR_FRONTEND)
    add_subdirectory(frontend)
endif()
