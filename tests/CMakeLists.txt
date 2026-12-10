find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml)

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

qt_add_executable(tst_selectionrolebinder
    tst_selectionrolebinder.cpp
    ${PROJECT_SOURCE_DIR}/selectionrolebinder.h ${PROJECT_SOURCE_DIR}/selectionrolebinder.cpp
    ${PROJECT_SOURCE_DIR}/personmodel.h ${PROJECT_SOURCE_DIR}/personmodel.cpp
)
target_include_directories(tst_selectionrolebinder PRIVATE ${PROJECT_SOURCE_DIR})
# Qt6::Qml n'est requis que pour l'en-tête de QML_ELEMENT (qqmlregistration.h)
target_link_libraries(tst_selectionrolebinder PRIVATE Qt6::Core Qt6::Gui Qt6::Qml GTest::gtest)

gtest_discover_tests(tst_selectionrolebinder
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
