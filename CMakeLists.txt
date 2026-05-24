cmake_minimum_required(VERSION 3.31)
project(Examtimer)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
        ftxui
        GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
        GIT_TAG v5.0.0
)

FetchContent_MakeAvailable(ftxui)

add_executable(Examtimer main.cpp)

target_link_libraries(Examtimer
    PRIVATE
        ftxui::screen
        ftxui::dom
        ftxui::component
)