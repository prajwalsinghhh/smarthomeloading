cmake_minimum_required(VERSION 3.16)
project(GridwiseSmartHomeSimulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(gridwise-server
    src/main.cpp
    src/SmartHome.cpp
    src/HtmlRenderer.cpp
    src/HttpServer.cpp
)
target_include_directories(gridwise-server PRIVATE include)
find_package(Threads REQUIRED)
target_link_libraries(gridwise-server PRIVATE Threads::Threads)
