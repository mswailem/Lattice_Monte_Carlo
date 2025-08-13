cmake_minimum_required(VERSION 3.15)
project(population_dynamics)

# --- Configuration ---
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3")

# --- Dependencies ---
add_library(cxxopts INTERFACE)
target_include_directories(cxxopts INTERFACE lib/cxxopts/)
add_library(spdlog INTERFACE)
target_include_directories(spdlog INTERFACE lib/spdlog/include)
add_library(fmt INTERFACE)
target_include_directories(fmt INTERFACE lib/fmt/include)

# 2. Find OpenMP
# NOTE: Remove OpenMP If I end up not using it
find_package(OpenMP)
if(NOT OpenMP_CXX_FOUND)
    message(SEND_ERROR "OpenMP could not be found. Please ensure it is installed and try again.")
else()
    message(STATUS "Found OpenMP.")
endif()

# --- Source Files ---
add_executable(main)
target_sources(main PRIVATE
    src/main.cpp
    src/Lattice.cpp
    src/Species.cpp
    src/IOHandler.cpp
    src/Reaction.cpp
)

add_executable(debugging)
target_sources(debugging PRIVATE
    src/debugging.cpp
    src/Lattice.cpp
    src/Species.cpp
    src/IOHandler.cpp
    src/Reaction.cpp
)

add_executable(coagulation)
target_sources(coagulation PRIVATE
    examples/coagulation.cpp
    src/Lattice.cpp
    src/Species.cpp
    src/IOHandler.cpp
    src/Reaction.cpp
)

add_executable(correlations)
target_sources(correlations PRIVATE
    scripts/correlations.cpp
)

# --- Linking Libraries ---
# Link the necessary libraries to each target
target_include_directories(main PRIVATE include)
target_include_directories(debugging PRIVATE include)
target_include_directories(coagulation PRIVATE include)
target_include_directories(correlations PRIVATE include)

target_link_libraries(coagulation PRIVATE cxxopts)
target_link_libraries(coagulation PRIVATE spdlog)
target_link_libraries(main PRIVATE spdlog)
target_link_libraries(debugging PRIVATE spdlog)
target_link_libraries(correlations PRIVATE spdlog)

target_link_libraries(coagulation PRIVATE fmt)
target_link_libraries(main PRIVATE fmt)
target_link_libraries(debugging PRIVATE fmt)
target_link_libraries(correlations PRIVATE fmt)


# Link OpenMP if found
# NOTE: Remove OpenMP If I end up not using it
if(OpenMP_CXX_FOUND)
    target_link_libraries(main PRIVATE OpenMP::OpenMP_CXX)
    target_link_libraries(debugging PRIVATE OpenMP::OpenMP_CXX)
endif()

# --- Custom Targets ---
add_custom_target(analyze
    COMMAND python3 ${CMAKE_SOURCE_DIR}/scripts/analyze.py
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Running analysis script"
)
