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
# Source files - organized by module
# ----------------------------------------------------------------------

# Configuration module
set(CONFIG_SOURCES
        config/config.cpp
        config/yaml_parser.cpp
)

set(CONFIG_HEADERS
        config/config.h
        config/config_types.h
        config/yaml_parser.h
)

# Core module
set(CORE_SOURCES
        core/tsp_instance.cpp
)

set(CORE_HEADERS
        core/tsp_instance.h
        core/result.h
        core/timer.h
)

# I/O module
set(IO_SOURCES
        io/instance_loader.cpp
        io/tsplib_parser.cpp
        io/result_writer.cpp
        io/console_output.cpp
)

set(IO_HEADERS
        io/instance_loader.h
        io/tsplib_parser.h
        io/result_writer.h
        io/console_output.h
)

# Benchmark module
set(BENCHMARK_SOURCES
        benchmark/test_runner.cpp
        benchmark/solver_factory.cpp
)

set(BENCHMARK_HEADERS
        benchmark/test_runner.h
        benchmark/solver_factory.h
)

# Algorithm implementations (your existing solvers)
set(ALGORITHM_SOURCES
        algorithms/brute_force_solver.cpp
        algorithms/branch_and_bound_solver.cpp
        algorithms/nearest_neighbor_solver.cpp
        algorithms/monte_carlo_solver.cpp
        algorithms/tabu_search_solver.cpp
        algorithms/simulated_annealing_solver.cpp
        algorithms/aco_solver.cpp
        benchmark/solver_factory.cpp
        io/console_output.cpp
)

set(ALGORITHM_HEADERS
        algorithms/brute_force_solver.h
        algorithms/branch_and_bound_solver.h
        algorithms/nearest_neighbor_solver.h
        algorithms/monte_carlo_solver.h
        algorithms/tabu_search_solver.h
        algorithms/simulated_annealing_solver.h
        algorithms/aco_solver.h
)

# ----------------------------------------------------------------------
# Executable
# ----------------------------------------------------------------------
add_executable(${PROJECT_NAME}
        main.cpp
        ${CONFIG_SOURCES}
        ${CORE_SOURCES}
        ${IO_SOURCES}
        ${BENCHMARK_SOURCES}
        ${ALGORITHM_SOURCES}
)

# ----------------------------------------------------------------------
# Include directories
# ----------------------------------------------------------------------
target_include_directories(${PROJECT_NAME}
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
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

# ----------------------------------------------------------------------
# Optional: Create source groups for IDEs
# ----------------------------------------------------------------------
source_group("Config" FILES ${CONFIG_SOURCES} ${CONFIG_HEADERS})
source_group("Core" FILES ${CORE_SOURCES} ${CORE_HEADERS})
source_group("I/O" FILES ${IO_SOURCES} ${IO_HEADERS})
source_group("Benchmark" FILES ${BENCHMARK_SOURCES} ${BENCHMARK_HEADERS})
source_group("Algorithms" FILES ${ALGORITHM_SOURCES} ${ALGORITHM_HEADERS})