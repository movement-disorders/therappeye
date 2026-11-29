cmake_minimum_required(VERSION 3.16)
project(therappeye LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The sources use the SFML 2 API. SFML 3 is not source compatible and is rejected here.
find_package(SFML 2.5 REQUIRED COMPONENTS graphics window system)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

# Slides are kept apart from the window handling so they can be tested without a display.
add_library(therappeye_slides STATIC src/slide.cpp)
target_include_directories(therappeye_slides PUBLIC src)
target_link_libraries(therappeye_slides PUBLIC sfml-graphics)

add_executable(therappeye src/main.cpp src/engine.cpp)
target_link_libraries(therappeye PRIVATE therappeye_slides sfml-graphics sfml-window sfml-system)

option(BUILD_TESTING "Build the tests" ON)
if(BUILD_TESTING)
    enable_testing()
    add_executable(slide_tests tests/slide_tests.cpp)
    target_link_libraries(slide_tests PRIVATE therappeye_slides)
    add_test(NAME slide_tests COMMAND slide_tests)
endif()
