# GUI tests, built with IRONCAST_GUI_TESTS: one executable, one CTest test (and process) per IRONCAST_TEST.
add_executable(gui_tests
    main.cpp
    button_test.cpp
    checkbox_test.cpp
    coloredit_test.cpp
    colorpicker_test.cpp
    drag_test.cpp
    dropdown_test.cpp
    input_test.cpp
    layout_test.cpp
    menu_test.cpp
    ownership_test.cpp
    radio_test.cpp
    selectable_test.cpp
    slider_test.cpp
    text_test.cpp
    textinput_test.cpp
    window_test.cpp
    runner_test.cpp
)
target_link_libraries(gui_tests PRIVATE ironcast::testing ironcast::opengl)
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
