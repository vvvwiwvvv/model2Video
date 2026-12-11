cmake_minimum_required(VERSION 3.20)
project(model2Video LANGUAGES C CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 3 REQUIRED COMPONENTS Window Graphics)
find_package(OpenGL REQUIRED)
find_package(assimp REQUIRED)

add_executable(model2Video
    src/main.cpp
    src/glad.c
)
target_include_directories(model2Video PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(model2Video PRIVATE
    SFML::Window
    OpenGL::GL
    SFML::Graphics 
    assimp::assimp
)
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/src/assets DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
