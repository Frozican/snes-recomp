cmake_minimum_required(VERSION 3.20)
project(snes_recomp VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(snescore
    src/rom_image.cpp
    src/header.cpp
    src/disassembler.cpp
    src/cpp_emitter.cpp
    src/game_profile.cpp
)

if(ANDROID)
    target_sources(snescore PRIVATE src/android_jni.cpp)
    target_link_libraries(snescore PRIVATE log)
endif()

target_include_directories(snescore PUBLIC include)
target_compile_features(snescore PUBLIC cxx_std_20)

if(NOT ANDROID)
    add_executable(snes-inspect src/main.cpp)
    target_link_libraries(snes-inspect PRIVATE snescore)

    include(CTest)
    if(BUILD_TESTING)
        add_executable(snescore-tests tests/rom_tests.cpp)
        target_link_libraries(snescore-tests PRIVATE snescore)
        add_test(NAME snescore-tests COMMAND snescore-tests)
    endif()
endif()
