cmake_minimum_required(VERSION 3.16)

project(states_demo 
    VERSION 1.0.0
    DESCRIPTION "State Machine for File-based Process Control"
    LANGUAGES CXX
)

# Set C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find packages
find_package(Threads REQUIRED)

# Include FetchContent for downloading CLI11
include(FetchContent)

# Fetch CLI11
FetchContent_Declare(
    CLI11
    GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
    GIT_TAG        v2.3.2
)
FetchContent_MakeAvailable(CLI11)

# Include directories
include_directories(include)

# Create StateEngine library
add_library(statemachine
    lib/StateEngine.cpp
)

target_include_directories(statemachine 
    PUBLIC 
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Link libraries to statemachine
target_link_libraries(statemachine 
    PUBLIC 
    Threads::Threads
)

# Compiler-specific options for library
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(statemachine PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Create executable
add_executable(${PROJECT_NAME}
    src/main.cpp
)

# Link libraries
target_link_libraries(${PROJECT_NAME} 
    PRIVATE 
    statemachine
    CLI11::CLI11
)

# Compiler-specific options
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Set output directory
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)