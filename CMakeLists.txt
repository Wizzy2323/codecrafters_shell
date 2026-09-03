cmake_minimum_required(VERSION 3.14)
project(myshell VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

file(GLOB SOURCES "src/*.cpp")

add_executable(myshell ${SOURCES})

find_library(READLINE_LIB readline)
if (READLINE_LIB)
    target_link_libraries(myshell PRIVATE ${READLINE_LIB})
else()
    target_link_libraries(myshell PRIVATE readline)
endif()
