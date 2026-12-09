find_package(Qt6 6.11 REQUIRED COMPONENTS Test)

foreach(suite register isa timer io)
    add_executable(${suite}_tests ${suite}_tests.cpp)
    set_target_properties(${suite}_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(${suite}_tests PRIVATE NewT Qt6::Test)
    add_test(NAME ${suite}_suite COMMAND ${suite}_tests)
    set_tests_properties(${suite}_suite PROPERTIES TIMEOUT 60 LABELS "unit;${suite}")
endforeach()

add_executable(program_tests program_tests.cpp)
set_target_properties(program_tests PROPERTIES AUTOMOC ON)
target_link_libraries(program_tests PRIVATE HP41Gui Qt6::Test)
add_test(NAME program_suite COMMAND program_tests)
set_tests_properties(program_suite PROPERTIES TIMEOUT 30 LABELS "unit;program")

add_executable(core_tests core_tests.cpp)
target_link_libraries(core_tests PRIVATE NewT)
add_test(NAME core_regressions COMMAND core_tests)

add_executable(gui_tests gui_tests.cpp fixtures/factorial-annotated.hptxt ../resources/resources.qrc)
set_target_properties(gui_tests PROPERTIES AUTOMOC ON AUTORCC ON)
target_link_libraries(gui_tests PRIVATE HP41Gui Qt6::Test)
add_test(NAME gui_regressions COMMAND gui_tests)
set_tests_properties(core_regressions gui_regressions PROPERTIES TIMEOUT 30)
set_tests_properties(gui_regressions PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME opcode_table COMMAND mkopcmap)
set_tests_properties(opcode_table PROPERTIES
    PASS_REGULAR_EXPRESSION "Set 3" TIMEOUT 10)
set_tests_properties(core_regressions PROPERTIES LABELS "unit;regression")
set_tests_properties(gui_regressions PROPERTIES TIMEOUT 120 LABELS "gui;integration")
set_tests_properties(opcode_table PROPERTIES LABELS "cli")

foreach(suite display state module)
    add_executable(${suite}_tests ${suite}_tests.cpp ../resources/resources.qrc)
    set_target_properties(${suite}_tests PROPERTIES AUTOMOC ON AUTORCC ON)
    target_link_libraries(${suite}_tests PRIVATE HP41Gui Qt6::Test)
    add_test(NAME ${suite}_suite COMMAND ${suite}_tests)
    set_tests_properties(${suite}_suite PROPERTIES TIMEOUT 60
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen" LABELS "unit;${suite}")
endforeach()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME integration_config_install COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/config_install_test.py" "${PROJECT_SOURCE_DIR}")
set_tests_properties(integration_config_install PROPERTIES TIMEOUT 20 LABELS "integration;install")
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/tests/install_paths.json" CONTENT
"{\n\"CMAKE_INSTALL_PREFIX\":\"${CMAKE_INSTALL_PREFIX}\",\n\"CMAKE_INSTALL_BINDIR\":\"${CMAKE_INSTALL_BINDIR}\",\n\"CMAKE_INSTALL_LIBDIR\":\"${CMAKE_INSTALL_LIBDIR}\",\n\"CMAKE_INSTALL_DATADIR\":\"${CMAKE_INSTALL_DATADIR}\"\n}\n")
find_program(DBUS_RUN_SESSION_EXECUTABLE dbus-run-session REQUIRED)
find_program(GDBUS_EXECUTABLE gdbus REQUIRED)
find_program(DESKTOP_VALIDATE_EXECUTABLE desktop-file-validate REQUIRED)
add_executable(app_lifecycle_tests app_lifecycle_tests.cpp ../Qtnewt/main.cpp
    ../Qtnewt/main.h ../resources/resources.qrc)
set_target_properties(app_lifecycle_tests PROPERTIES AUTOMOC ON AUTORCC ON)
target_link_libraries(app_lifecycle_tests PRIVATE HP41Gui Qt6::DBus)
target_compile_definitions(app_lifecycle_tests PRIVATE STRVERSION="test" COPYRIGHT="test")
add_test(NAME app_lifecycle COMMAND "${DBUS_RUN_SESSION_EXECUTABLE}" -- "$<TARGET_FILE:app_lifecycle_tests>")
set_tests_properties(app_lifecycle PROPERTIES TIMEOUT 20
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen" LABELS "integration;dbus")
foreach(mode cli install)
    add_test(NAME integration_${mode} COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/integration_tests.py" ${mode}
        --build "${CMAKE_BINARY_DIR}" --source "${PROJECT_SOURCE_DIR}")
    set_tests_properties(integration_${mode} PROPERTIES TIMEOUT 30 LABELS "integration;${mode}")
endforeach()
add_test(NAME integration_startup COMMAND "${DBUS_RUN_SESSION_EXECUTABLE}" --
    "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/integration_tests.py" startup
    --build "${CMAKE_BINARY_DIR}" --source "${PROJECT_SOURCE_DIR}")
set_tests_properties(integration_startup PROPERTIES TIMEOUT 40 LABELS "integration;dbus")

if(HP41_ENABLE_COVERAGE)
    find_program(GCOVR_EXECUTABLE gcovr REQUIRED)
    add_custom_target(coverage
        COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/coverage"
        COMMAND "${GCOVR_EXECUTABLE}" --root "${PROJECT_SOURCE_DIR}"
            --filter "${PROJECT_SOURCE_DIR}/NewT/" --filter "${PROJECT_SOURCE_DIR}/Qtnewt/"
            --filter "${PROJECT_SOURCE_DIR}/mkopcmap/" --filter "${PROJECT_SOURCE_DIR}/dbg.c"
            --fail-under-line 90
            --html-details "${CMAKE_BINARY_DIR}/coverage/index.html"
            --json-summary "${CMAKE_BINARY_DIR}/coverage/summary.json"
            --txt "${CMAKE_BINARY_DIR}/coverage/summary.txt" --print-summary
            "${CMAKE_BINARY_DIR}"
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
        DEPENDS qtnewt mkopcmap core_tests gui_tests register_tests isa_tests timer_tests io_tests program_tests display_tests state_tests module_tests app_lifecycle_tests
        USES_TERMINAL)
endif()
