find_package(GTest REQUIRED)
include(GoogleTest)

# Unit tests, one executable per file, each registered with CTest: headless, no window or GL context.
if(TARGET ironcast::implot)
    add_executable(implot_series_test implot/series_test.cpp)
    target_link_libraries(implot_series_test PRIVATE ironcast::implot GTest::gtest_main)
    # Windows has no rpath: copy DLLs (SDL3) next to the test. Before gtest_discover_tests, which runs it.
    if(WIN32)
        add_custom_command(
            TARGET implot_series_test POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:implot_series_test> $<TARGET_FILE_DIR:implot_series_test>
            COMMAND_EXPAND_LISTS
        )
    endif()
    gtest_discover_tests(implot_series_test PROPERTIES LABELS unit)
endif()

# GUI tests: one executable, one CTest test (and process) per IRONCAST_TEST. Need ironcast built with
# IRONCAST_TESTING and its OpenGL backend.
# Off with IRONCAST_GUI_TESTS, like the core GUI tests (e.g. in the Emscripten builds).
if(TARGET ironcast::testing AND TARGET ironcast::opengl AND (NOT DEFINED IRONCAST_GUI_TESTS OR IRONCAST_GUI_TESTS))
    add_executable(extras_gui_tests main.cpp)
    target_link_libraries(extras_gui_tests PRIVATE ironcast::testing ironcast::opengl)
    if(TARGET ironcast::inspector)
        target_sources(extras_gui_tests PRIVATE inspector/inspector_test.cpp)
        target_link_libraries(extras_gui_tests PRIVATE ironcast::inspector)
    endif()
    if(TARGET ironcast::background)
        target_sources(extras_gui_tests PRIVATE background/background_test.cpp)
        target_link_libraries(extras_gui_tests PRIVATE ironcast::background)
    endif()
    # Windows has no rpath: copy DLLs (SDL3) next to the executable. Before ironcast_discover_tests, which runs
    # it right after linking.
    if(WIN32)
        add_custom_command(
            TARGET extras_gui_tests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:extras_gui_tests> $<TARGET_FILE_DIR:extras_gui_tests>
            COMMAND_EXPAND_LISTS
        )
    endif()
    ironcast_discover_tests(extras_gui_tests LABELS gui)
endif()
