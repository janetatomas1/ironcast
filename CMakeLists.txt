cmake_minimum_required(VERSION 3.28)
project(ironcast-extras VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 23)

include(GNUInstallDirs)

find_package(ironcast 0.5 CONFIG REQUIRED)

option(IRONCAST_EXTRAS_CHARTS "Build ironcast::charts (ImPlot / ImPlot3D)" ON)
