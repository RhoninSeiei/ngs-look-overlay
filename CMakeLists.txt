cmake_minimum_required(VERSION 3.16)
project(ngs_est_overlay LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(ngs-est WIN32
    src/main.cpp
)

target_compile_definitions(ngs-est PRIVATE
    UNICODE
    _UNICODE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

target_link_libraries(ngs-est PRIVATE
    gdiplus
    comdlg32
    comctl32
)
