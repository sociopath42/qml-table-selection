cmake_minimum_required(VERSION 3.16)
project(TableSelectionDemo VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Quick QuickControls2)
qt_standard_project_setup()
# Qt >= 6.5 : ressources QML sous qrc:/qt/qml/ (supprime l'avertissement QTP0001)
if(QT_KNOWN_POLICY_QTP0001)
    qt_policy(SET QTP0001 NEW)
endif()

qt_add_executable(tableselectiondemo main.cpp)

qt_add_qml_module(tableselectiondemo
    URI SelectionDemo
    VERSION 1.0
    # Donne à qmllint les types de QtQml.Models (QAbstractItemModel, ItemSelectionModel)
    DEPENDENCIES QtQml.Models
    QML_FILES
        Main.qml
    SOURCES
        selectabletablemodel.h selectabletablemodel.cpp
        personmodel.h personmodel.cpp
)

target_link_libraries(tableselectiondemo PRIVATE Qt6::Quick Qt6::QuickControls2)

# --- Tests unitaires (GoogleTest) -------------------------------------------
option(BUILD_TESTING "Construire les tests unitaires" ON)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
