# Each example picks its backend in code, so it is built only when that backend is. Entries are
# "path|library|...": the source without .cpp, then what it links. Examples using extras/ need IRONCAST_EXTRAS.
set(IRONCAST_EXAMPLES)
if(TARGET ironcast::vulkan)
    list(APPEND IRONCAST_EXAMPLES "hello|ironcast::vulkan")
endif()
if(TARGET ironcast::opengl)
    list(APPEND IRONCAST_EXAMPLES "table|ironcast::opengl")
endif()
if(TARGET ironcast::implot AND TARGET ironcast::vulkan)
    list(APPEND IRONCAST_EXAMPLES "implot/chart|ironcast::implot|ironcast::vulkan")
endif()
if(TARGET ironcast::implot AND TARGET ironcast::opengl)
    list(APPEND IRONCAST_EXAMPLES "implot/chart3d|ironcast::implot|ironcast::opengl")
endif()
# zion: a system monitor. It reads /proc and /sys, so it only builds on Linux.
if(TARGET ironcast::implot AND TARGET ironcast::inspector AND TARGET ironcast::background AND TARGET ironcast::sdlgpu
   AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    list(APPEND IRONCAST_EXAMPLES
         "zion/zion|ironcast::implot|ironcast::sdlgpu|ironcast::inspector|ironcast::background")
endif()

# Emscripten defaults to .js; .html also generates a page that loads the .js and .wasm.
if(EMSCRIPTEN)
    set(CMAKE_EXECUTABLE_SUFFIX ".html")
endif()

foreach(example ${IRONCAST_EXAMPLES})
    string(REPLACE "|" ";" example "${example}")
    list(GET example 0 path)
    list(SUBLIST example 1 -1 libs)
    string(REPLACE "/" "_" name "${path}")
    add_executable(${name} ${path}.cpp)
    target_link_libraries(${name} PRIVATE ${libs})
    # Examples load their images from the source tree, wherever they are run from.
    get_filename_component(dir ${path} DIRECTORY)
    target_compile_definitions(${name} PRIVATE IRONCAST_EXAMPLES_ASSETS="${CMAKE_CURRENT_SOURCE_DIR}/${dir}/assets")
    # Windows has no rpath: copy DLLs (SDL3) next to the example.
    if(WIN32)
        add_custom_command(
            TARGET ${name} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:${name}> $<TARGET_FILE_DIR:${name}>
            COMMAND_EXPAND_LISTS
        )
    endif()
endforeach()
