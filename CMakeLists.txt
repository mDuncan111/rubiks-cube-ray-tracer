cmake_minimum_required(VERSION 3.15)
project(RubiksRayTracer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# default to an optimized build; a plain unoptimized build is several times slower
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)

add_executable(rubiks_raytracer src/main.cpp src/stb_image_impl.cpp)
target_include_directories(rubiks_raytracer PRIVATE include external)
target_link_libraries(rubiks_raytracer PRIVATE Threads::Threads)