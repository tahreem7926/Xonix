cmake_minimum_required(VERSION 3.10)
project(xonix VERSION 1.0 LANGUAGES CXX)

find_package(SFML 2.5 COMPONENTS network audio graphics window system REQUIRED)

file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/images" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/")
file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/sounds" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/")

add_executable(xonix main.cpp)

target_link_libraries(xonix PRIVATE sfml-network sfml-audio sfml-graphics sfml-window sfml-system)
