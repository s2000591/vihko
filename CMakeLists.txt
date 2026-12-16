cmake_minimum_required(VERSION 3.21)
project(Vihko VERSION 0.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Test)

add_library(vihko_ydin STATIC
    src/sisennys.cpp src/sisennys.h
    src/tiedosto.cpp src/tiedosto.h
    src/editori.cpp src/editori.h
    src/korostin.cpp src/korostin.h src/teema.cpp src/teema.h
    src/teemat.cpp src/teemat.h
    src/taulukko.cpp src/taulukko.h
    src/varmuus.cpp src/varmuus.h
)
target_include_directories(vihko_ydin PUBLIC src)
target_link_libraries(vihko_ydin PUBLIC Qt6::Widgets)

add_library(vihko_ikkuna STATIC
    src/paaikkuna.cpp src/paaikkuna.h src/versio.h
    src/sivupalkki.cpp src/sivupalkki.h src/hakupalkki.cpp src/hakupalkki.h src/yksiinstanssi.cpp src/yksiinstanssi.h src/opas.h src/asiakirja.h src/hehkukehys.cpp src/hehkukehys.h)
target_link_libraries(vihko_ikkuna PUBLIC vihko_ydin Qt6::Network)
# Muutosloki ja pikanäppäimet ohjelman sisään (Ohje-valikko, v0.4.0).
qt_add_resources(vihko_ikkuna dokumentit PREFIX "/" FILES docs/historia.md docs/pikanappaimet.md)

add_executable(Vihko WIN32 src/main.cpp)
target_link_libraries(Vihko PRIVATE vihko_ikkuna)

if(MSVC)
    target_compile_options(vihko_ydin PRIVATE /utf-8)
    target_compile_options(vihko_ikkuna PRIVATE /utf-8)
    target_compile_options(Vihko PRIVATE /utf-8)
endif()

enable_testing()
add_executable(testit tests/testit.cpp)
target_link_libraries(testit PRIVATE vihko_ydin Qt6::Test)
if(MSVC)
    target_compile_options(testit PRIVATE /utf-8)
endif()
add_test(NAME testit COMMAND testit)
add_executable(ikkunatestit tests/ikkunatestit.cpp)
target_link_libraries(ikkunatestit PRIVATE vihko_ikkuna Qt6::Test)
if(MSVC)
    target_compile_options(ikkunatestit PRIVATE /utf-8)
endif()
add_test(NAME ikkunatestit COMMAND ikkunatestit)

# Kehitystyökalu: piirtää näytetekstin PNG-kuvaksi rivityksen tarkistamista varten.
add_executable(kuvaa tests/kuvaa.cpp)
target_link_libraries(kuvaa PRIVATE vihko_ydin)
add_executable(kuvaa_ikkuna tests/kuvaa_ikkuna.cpp)
target_link_libraries(kuvaa_ikkuna PRIVATE vihko_ikkuna)
