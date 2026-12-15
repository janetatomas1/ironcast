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
if(TARGET ironcast::testing AND TARGET ironcast::opengl)
    add_executable(gui_tests main.cpp)
    target_link_libraries(gui_tests PRIVATE ironcast::testing ironcast::opengl)
    if(TARGET ironcast::inspector)
        target_sources(gui_tests PRIVATE inspector/inspector_test.cpp)
        target_link_libraries(gui_tests PRIVATE ironcast::inspector)
    endif()
    if(TARGET ironcast::background)
        target_sources(gui_tests PRIVATE background/background_test.cpp)
        target_link_libraries(gui_tests PRIVATE ironcast::background)
    endif()
    # Windows has no rpath: copy DLLs (SDL3) next to the executable. Before ironcast_discover_tests, which runs
    # it right after linking.
    if(WIN32)
        add_custom_command(
            TARGET gui_tests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:gui_tests> $<TARGET_FILE_DIR:gui_tests>
            COMMAND_EXPAND_LISTS
        )
    endif()
    ironcast_discover_tests(gui_tests LABELS gui)
endif()
