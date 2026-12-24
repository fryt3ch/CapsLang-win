cmake_minimum_required(VERSION 3.20)
project(CapsLang LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Статический CRT: не нужен Visual C++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(CapsLang WIN32 CapsLang.cpp)
target_link_libraries(CapsLang PRIVATE user32)

if(MSVC)
  target_compile_options(CapsLang PRIVATE /W4 /utf-8)
else()
  target_compile_options(CapsLang PRIVATE -Wall -Wextra)
  target_link_options(CapsLang PRIVATE -municode -static)
endif()
