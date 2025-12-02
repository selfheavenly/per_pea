cmake_minimum_required(VERSION 3.20)
project(pea_tsp_3 LANGUAGES CXX)

# ----------------------------------------------------------------------
# C++ standard
# ----------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ----------------------------------------------------------------------
# yaml-cpp (vcpkg or Homebrew via CONFIG)
# ----------------------------------------------------------------------
find_package(yaml-cpp CONFIG REQUIRED)

# ----------------------------------------------------------------------
# Source files
# ----------------------------------------------------------------------
set(CORE_SOURCES
        src/config.cpp
        src/tsp_instance.cpp
        src/result_writer.cpp
        src/tester.cpp
)

set(CORE_HEADERS
        src/config.h
        src/tsp_instance.h
        src/result_writer.h
        src/tester.h
)

set(ALGORITHM_SOURCES
        src/algorithms/brute_force_solver.cpp
        src/algorithms/branch_and_bound_solver.cpp
        src/algorithms/nearest_neighbor_solver.cpp
        src/algorithms/monte_carlo_solver.cpp
        src/algorithms/tabu_search_solver.cpp
        src/algorithms/simulated_annealing_solver.cpp
        src/algorithms/aco_solver.cpp
        src/algorithms/aco_solver.h
)

set(ALGORITHM_HEADERS
        src/algorithms/brute_force_solver.h
        src/algorithms/branch_and_bound_solver.h
        src/algorithms/nearest_neighbor_solver.h
        src/algorithms/monte_carlo_solver.h
        src/algorithms/tabu_search_solver.h
        src/algorithms/simulated_annealing_solver.h
)

# ----------------------------------------------------------------------
# Executable
# ----------------------------------------------------------------------
add_executable(${PROJECT_NAME}
        main.cpp
        ${CORE_SOURCES}
        ${ALGORITHM_SOURCES}
)

# ----------------------------------------------------------------------
# Include directories
# ----------------------------------------------------------------------
target_include_directories(${PROJECT_NAME}
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/src/algorithms
)

# ----------------------------------------------------------------------
# Link libraries
# ----------------------------------------------------------------------
target_link_libraries(${PROJECT_NAME}
        PRIVATE
        yaml-cpp::yaml-cpp
)

# ----------------------------------------------------------------------
# Compiler warnings (optional but recommended)
# ----------------------------------------------------------------------
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -pedantic)
endif()