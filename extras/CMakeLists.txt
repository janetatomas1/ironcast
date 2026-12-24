cmake_minimum_required(VERSION 3.28)
# Same version as ironcast.
project(ironcast-extras VERSION 0.6.0)

set(CMAKE_CXX_STANDARD 23)
# Position-independent, so the static libraries link into shared objects (e.g. Python modules)
if(NOT DEFINED CMAKE_POSITION_INDEPENDENT_CODE) # Conan sets it from fPIC
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# Already there when built as part of ironcast (IRONCAST_EXTRAS).
if(NOT TARGET ironcast::ironcast)
    find_package(ironcast 0.6 CONFIG REQUIRED)
endif()

# Add-ons are named after the library they wrap: target, namespace and headers all ironcast::<name>.
set(IRONCAST_EXTRAS_COMPONENTS)

# ironcast::implot: ChartWidget and Chart3DWidget (ImPlot / ImPlot3D).
option(IRONCAST_EXTRAS_IMPLOT "Build ironcast::implot (ImPlot / ImPlot3D)" ON)
if(IRONCAST_EXTRAS_IMPLOT)
    add_library(
        ironcast_implot
        STATIC
        src/implot/charttheme.cpp
        src/implot/series.cpp
        src/implot/chartwidget.cpp
        src/implot/series3d.cpp
        src/implot/chart3dwidget.cpp
    )
    add_library(ironcast::implot ALIAS ironcast_implot)
    set_target_properties(ironcast_implot PROPERTIES EXPORT_NAME implot)
    find_package(implot REQUIRED)
    find_package(implot3d REQUIRED)
    target_link_libraries(ironcast_implot PUBLIC ironcast::ironcast implot::implot implot3d::implot3d)
    target_include_directories(
        ironcast_implot
        PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
    install(TARGETS ironcast_implot EXPORT ironcast-extrasTargets)
    install(DIRECTORY include/ironcast/implot DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ironcast)
    list(APPEND IRONCAST_EXTRAS_COMPONENTS implot)
endif()

# ironcast::inspector: devtools-like widget inspector, a plugin (F12). No dependency beyond ironcast.
option(IRONCAST_EXTRAS_INSPECTOR "Build ironcast::inspector (widget inspector plugin)" ON)
if(IRONCAST_EXTRAS_INSPECTOR)
    add_library(
        ironcast_inspector
        STATIC
        src/inspector/inspector.cpp
        src/inspector/overlay.cpp
    )
    add_library(ironcast::inspector ALIAS ironcast_inspector)
    set_target_properties(ironcast_inspector PROPERTIES EXPORT_NAME inspector)
    target_link_libraries(ironcast_inspector PUBLIC ironcast::ironcast)
    target_include_directories(
        ironcast_inspector
        PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
    install(TARGETS ironcast_inspector EXPORT ironcast-extrasTargets)
    install(DIRECTORY include/ironcast/inspector DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ironcast)
    list(APPEND IRONCAST_EXTRAS_COMPONENTS inspector)
endif()

# ironcast::background: window background images and painters, a plugin. No dependency beyond ironcast.
option(IRONCAST_EXTRAS_BACKGROUND "Build ironcast::background (window background plugin)" ON)
if(IRONCAST_EXTRAS_BACKGROUND)
    add_library(ironcast_background STATIC src/background/background.cpp)
    add_library(ironcast::background ALIAS ironcast_background)
    set_target_properties(ironcast_background PROPERTIES EXPORT_NAME background)
    target_link_libraries(ironcast_background PUBLIC ironcast::ironcast)
    target_include_directories(
        ironcast_background
        PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
    install(TARGETS ironcast_background EXPORT ironcast-extrasTargets)
    install(DIRECTORY include/ironcast/background DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ironcast)
    list(APPEND IRONCAST_EXTRAS_COMPONENTS background)
endif()

# CMake package: find_package(ironcast-extras COMPONENTS implot ...), from the build tree or an install.
install(EXPORT ironcast-extrasTargets NAMESPACE ironcast:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ironcast-extras)
export(EXPORT ironcast-extrasTargets NAMESPACE ironcast:: FILE ${PROJECT_BINARY_DIR}/ironcast-extrasTargets.cmake)
configure_package_config_file(
    ${PROJECT_SOURCE_DIR}/cmake/ironcast-extrasConfig.cmake.in
    ${PROJECT_BINARY_DIR}/ironcast-extrasConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ironcast-extras
)
# 0.x: minor versions may break the API, so only the same minor version matches.
write_basic_package_version_file(
    ${PROJECT_BINARY_DIR}/ironcast-extrasConfigVersion.cmake
    COMPATIBILITY SameMinorVersion
)
install(
    FILES ${PROJECT_BINARY_DIR}/ironcast-extrasConfig.cmake ${PROJECT_BINARY_DIR}/ironcast-extrasConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ironcast-extras
)

option(IRONCAST_EXTRAS_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
if(IRONCAST_EXTRAS_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
