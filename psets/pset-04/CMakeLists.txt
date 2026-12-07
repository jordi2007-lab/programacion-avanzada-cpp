cmake_minimum_required(VERSION 3.14)
project(Invasores LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CON_SANITIZERS "AddressSanitizer + UBSan" OFF)
option(CON_TSAN "ThreadSanitizer" OFF)

if(CON_SANITIZERS AND CON_TSAN)
  message(FATAL_ERROR "CON_SANITIZERS y CON_TSAN no se pueden usar juntos")
endif()

add_compile_options(-Wall -Wextra)

if(CON_SANITIZERS)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()
if(CON_TSAN)
  add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
  add_link_options(-fsanitize=thread)
endif()

find_package(Threads REQUIRED)

add_executable(invasores src/main.cpp)
target_include_directories(invasores PRIVATE src)
target_link_libraries(invasores PRIVATE Threads::Threads)

add_executable(simulacion src/simulacion.cpp)
target_include_directories(simulacion PRIVATE src)
target_link_libraries(simulacion PRIVATE Threads::Threads)

find_package(GTest QUIET)
if(NOT GTest_FOUND)
  include(FetchContent)
  FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
endif()

enable_testing()
include(GoogleTest)

file(GLOB ARCHIVOS_DE_PRUEBAS CONFIGURE_DEPENDS tests/*.cpp)
add_executable(pruebas ${ARCHIVOS_DE_PRUEBAS})
target_include_directories(pruebas PRIVATE src)
target_link_libraries(pruebas PRIVATE GTest::gtest_main Threads::Threads)
gtest_discover_tests(pruebas)