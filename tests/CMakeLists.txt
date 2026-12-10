find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Test)

# GoogleTest : version installée sur le système, sinon téléchargée.
find_package(GTest QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/releases/download/v1.15.2/googletest-1.15.2.tar.gz)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()
include(GoogleTest)

qt_add_executable(tst_selectabletablemodel
    tst_selectabletablemodel.cpp
    ${PROJECT_SOURCE_DIR}/selectabletablemodel.h ${PROJECT_SOURCE_DIR}/selectabletablemodel.cpp
    ${PROJECT_SOURCE_DIR}/personmodel.h ${PROJECT_SOURCE_DIR}/personmodel.cpp
)
target_include_directories(tst_selectabletablemodel PRIVATE ${PROJECT_SOURCE_DIR})
# Qt6::Qml : uniquement pour l'en-tête des macros QML_* (qqmlregistration.h)
# Qt6::Test : QAbstractItemModelTester (vérifie le respect du contrat des modèles)
target_link_libraries(tst_selectabletablemodel PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Test GTest::gtest)

gtest_discover_tests(tst_selectabletablemodel
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
