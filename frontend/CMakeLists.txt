cmake_minimum_required(VERSION 3.21)
project(RasendeRoboterFrontend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2 Test)
qt_standard_project_setup(REQUIRES 6.8)
enable_testing()

# Couche 2 et 1 : modèles de vue (C++) et écrans (QML), dans le module QML RasendeRoboter
qt_add_library(rr_presentation STATIC)
qt_add_qml_module(rr_presentation
    URI RasendeRoboter
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)
target_link_libraries(rr_presentation PUBLIC Qt6::Quick Qt6::QuickControls2)

qt_add_executable(rasende_roboter src/app/main.cpp)
target_link_libraries(rasende_roboter PRIVATE rr_presentation rr_presentationplugin)
set_target_properties(rasende_roboter PROPERTIES WIN32_EXECUTABLE ON)
