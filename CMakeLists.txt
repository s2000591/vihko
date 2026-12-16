cmake_minimum_required(VERSION 3.21)
project(Vihko VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Test)

add_library(vihko_ydin STATIC
    src/sisennys.cpp src/sisennys.h
    src/tiedosto.cpp src/tiedosto.h
    src/editori.cpp src/editori.h
)
target_include_directories(vihko_ydin PUBLIC src)
target_link_libraries(vihko_ydin PUBLIC Qt6::Widgets)

add_executable(Vihko WIN32 src/main.cpp src/paaikkuna.cpp src/paaikkuna.h src/versio.h)
target_link_libraries(Vihko PRIVATE vihko_ydin)

if(MSVC)
    target_compile_options(vihko_ydin PRIVATE /utf-8)
    target_compile_options(Vihko PRIVATE /utf-8)
endif()

enable_testing()
add_executable(testit tests/testit.cpp)
target_link_libraries(testit PRIVATE vihko_ydin Qt6::Test)
if(MSVC)
    target_compile_options(testit PRIVATE /utf-8)
endif()
add_test(NAME testit COMMAND testit)

# Kehitystyökalu: piirtää näytetekstin PNG-kuvaksi rivityksen tarkistamista varten.
add_executable(kuvaa tests/kuvaa.cpp)
target_link_libraries(kuvaa PRIVATE vihko_ydin)
