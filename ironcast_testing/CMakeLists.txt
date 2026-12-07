add_library(
    ironcast_testing
    STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ironcast/testing/test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ironcast/testing/runner.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ironcast/testing/input.cpp
)
add_library(ironcast::testing ALIAS ironcast_testing)
set_target_properties(ironcast_testing PROPERTIES EXPORT_NAME testing)

target_link_libraries(ironcast_testing PUBLIC ironcast PRIVATE ironcast::opengl)
target_include_directories(
    ironcast_testing
    PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

# ironcast_discover_tests(), for tests/gui and any test executable in a project that adds ironcast.
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/ironcastTesting.cmake)

# Part of the ironcast CMake package as ironcast::testing; ironcastConfig.cmake includes ironcastTesting.cmake
# when it sits next to it, in the build tree (copied there) and after install.
install(TARGETS ironcast_testing EXPORT ironcastTargets)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
set(IRONCAST_TESTING_CMAKE
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/ironcastTesting.cmake
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/ironcastDiscoverTests.cmake
)
file(COPY ${IRONCAST_TESTING_CMAKE} DESTINATION ${PROJECT_BINARY_DIR})
install(FILES ${IRONCAST_TESTING_CMAKE} DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ironcast)
