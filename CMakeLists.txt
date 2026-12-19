cmake_minimum_required(VERSION 3.16)
project(TinyPin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_definitions(-DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0601)

add_executable(TinyPin WIN32 main.cpp config.cpp)

target_link_libraries(TinyPin PRIVATE user32 shell32 gdi32 dwmapi)
