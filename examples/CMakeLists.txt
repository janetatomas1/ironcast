# Each example picks its backend in code, so it is built only when ironcast has that backend.
set(IRONCAST_EXTRAS_EXAMPLES)
if(TARGET ironcast::implot AND TARGET ironcast::vulkan)
    list(APPEND IRONCAST_EXTRAS_EXAMPLES "implot/chart|ironcast::vulkan")
endif()
if(TARGET ironcast::implot AND TARGET ironcast::opengl)
    list(APPEND IRONCAST_EXTRAS_EXAMPLES "implot/chart3d|ironcast::opengl")
endif()

# Emscripten defaults to .js; .html also generates a page that loads the .js and .wasm.
if(EMSCRIPTEN)
    set(CMAKE_EXECUTABLE_SUFFIX ".html")
endif()

foreach(example ${IRONCAST_EXTRAS_EXAMPLES})
    string(REPLACE "|" ";" example "${example}")
    list(GET example 0 path)
    list(GET example 1 backend)
    string(REPLACE "/" "_" name "${path}")
    add_executable(${name} ${path}.cpp)
    target_link_libraries(${name} PRIVATE ironcast::implot ${backend})
    # Windows has no rpath: copy DLLs (SDL3) next to the example.
    if(WIN32)
        add_custom_command(
            TARGET ${name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:${name}> $<TARGET_FILE_DIR:${name}>
            COMMAND_EXPAND_LISTS
        )
    endif()
endforeach()
