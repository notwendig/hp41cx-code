cmake_minimum_required(VERSION 3.21)
project(HP41CX VERSION 3.0.0 LANGUAGES CXX)
include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "Der Emulator verwendet Linux timerfd und POSIX-Schnittstellen.")
endif()

option(HP41_ENABLE_SANITIZERS "AddressSanitizer und UndefinedBehaviorSanitizer aktivieren" OFF)
option(HP41_ENABLE_COVERAGE "GCC-Testabdeckung mit gcovr erfassen" OFF)
if(HP41_ENABLE_COVERAGE)
    if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        message(FATAL_ERROR "Die Coverage-Auswertung benoetigt GCC und gcov.")
    endif()
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()
if(HP41_ENABLE_SANITIZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "Sanitizer benoetigen GCC oder Clang.")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

find_package(Threads REQUIRED)
find_package(Qt6 6.11 REQUIRED COMPONENTS Core Gui Widgets DBus)
include(CTest)

add_library(NewT SHARED
    NewT/NewTCore.cpp NewT/NewTDis.cpp NewT/NewTPeriphery.cpp
    NewT/NewTPhineas.cpp NewT/NewTPrinter.cpp NewT/NewTPrinter.h NewT/PrinterFont.h
    NewT/RawProgram.cpp NewT/RawProgram.h
    NewT/NutRegister.cpp NewT/register.cpp NewT/RomModule.cpp)
target_include_directories(NewT PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/NewT")
target_link_libraries(NewT PUBLIC Threads::Threads)
set_target_properties(NewT PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION 3)

add_library(HP41Gui STATIC
    Qtnewt/HP41.cpp Qtnewt/HP41.h Qtnewt/HP41CXLabel.cpp
    Qtnewt/HP41TextDisplay.cpp Qtnewt/HP41TextDisplay.h
    Qtnewt/ModuleConfiguration.cpp Qtnewt/ModuleConfiguration.h
    Qtnewt/Overlay.cpp Qtnewt/Overlay.h
    Qtnewt/ModuleDialog.cpp Qtnewt/ModuleDialog.h
    Qtnewt/PrinterWindow.cpp Qtnewt/PrinterWindow.h
    Qtnewt/ProgramText.cpp Qtnewt/ProgramText.h Qtnewt/ProgramTextTables.h
    Qtnewt/qtio.cpp Qtnewt/qtio.h Qtnewt/qtio.ui)
set_target_properties(HP41Gui PROPERTIES AUTOMOC ON AUTOUIC ON)
target_include_directories(HP41Gui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Qtnewt")
target_link_libraries(HP41Gui PUBLIC NewT Qt6::Widgets)
target_compile_definitions(HP41Gui PRIVATE HP41_VERSION="${PROJECT_VERSION}")

add_executable(qtnewt Qtnewt/main.cpp Qtnewt/main.h resources/resources.qrc)
set_target_properties(qtnewt PROPERTIES AUTOMOC ON AUTORCC ON)
target_link_libraries(qtnewt PRIVATE HP41Gui Qt6::DBus)
target_compile_definitions(qtnewt PRIVATE
    STRVERSION="V${PROJECT_VERSION}"
    COPYRIGHT="Copyright\ 2014\ J.W.Sievers")

add_executable(mkopcmap mkopcmap/main.cpp)
target_link_libraries(mkopcmap PRIVATE NewT)

file(RELATIVE_PATH HP41_LIBRARY_PATH
    "${CMAKE_INSTALL_FULL_BINDIR}" "${CMAKE_INSTALL_FULL_LIBDIR}")
set_target_properties(qtnewt mkopcmap PROPERTIES
    INSTALL_RPATH "$ORIGIN/${HP41_LIBRARY_PATH}")
install(TARGETS qtnewt mkopcmap NewT
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}")
configure_file(resources/qtnewt.desktop.in qtnewt.desktop @ONLY)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/qtnewt.desktop"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
install(FILES resources/H41CX_icon.png
    DESTINATION "${CMAKE_INSTALL_DATADIR}/pixmaps" RENAME hp41cx.png)

foreach(target NewT HP41Gui qtnewt mkopcmap)
    target_compile_definitions(${target} PRIVATE
        DEBUG=$<IF:$<CONFIG:Debug>,1,0>)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wno-unused-parameter)
    endif()
endforeach()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

# Optional API documentation; generated files remain in the build directory.
find_package(Doxygen QUIET)
if(DOXYGEN_FOUND)
    configure_file(doc/Doxyfile.in Doxyfile @ONLY)
    add_custom_target(docs
        COMMAND "${DOXYGEN_EXECUTABLE}" "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        SOURCES doc/Doxyfile.in doc/api.dox
        COMMENT "Generating HP-41CX API documentation"
        VERBATIM)
endif()
