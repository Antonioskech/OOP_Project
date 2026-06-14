cmake_minimum_required(VERSION 3.20)

project(ImageLab VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(ImageLab
    src/main.cpp
    src/core/String.cpp
    src/core/PathUtils.cpp
    src/image/Image.cpp
    src/image/NetpbmIO.cpp
    src/filters/Filters.cpp
    src/app/ImageDocument.cpp
    src/app/ImageLabApp.cpp
)

target_include_directories(ImageLab PRIVATE include)

if(MINGW)
    target_compile_options(ImageLab PRIVATE -Wall -Wextra -pedantic)
else()
    target_compile_options(ImageLab PRIVATE /W4)
endif()
