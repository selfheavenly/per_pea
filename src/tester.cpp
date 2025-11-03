//
// Created by Kamil Sobierajski on 02/11/2025.
//

#include "tester.h"
#include "algorithms/brute_force_solver.h"
#include "algorithms/branch_and_bound_solver.h"
#include "algorithms/nearest_neighbor_solver.h"
#include "algorithms/monte_carlo_solver.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <filesystem>
#include <sstream>
#include <ctime>
#include <set>
#include <cmath>

namespace tsp {

Tester::Tester(const Config& config) : config_(config) {
    // Ensure output directory exists
    std::filesystem::create_directories(config_.output_dir);
}

std::string Tester::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&time_t);

    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y%m%d_%H%M%S");
    return oss.str();
}

std::string Tester::generateOutputFilename() const {
    std::string timestamp = getCurrentTimestamp();

    // Count unique datasets
    std::set<std::string> unique_datasets;
    for (const auto& test : config_.tests) {
        for (const auto& ds : test.datasets) {
            unique_datasets.insert(ds);
        }
    }

    // Create descriptive filename
    std::ostringstream oss;
    oss << config_.output_dir << "/"
        << "results_"
        << config_.tests.size() << "tests_"
        << unique_datasets.size() << "datasets_"
        << timestamp
        << ".csv";

    return oss.str();
}

void Tester::runAll() {
    std::cout << "\n🚀 Starting TSP Benchmark Suite\n";
    std::cout << "================================\n";
    std::cout << "Tests: " << config_.tests.size()
              << " | Datasets: " << config_.dataset_map.size() << "\n\n";

    int test_num = 0;
    int total_tests = config_.tests.size();

    for (const auto& test : config_.tests) {
        test_num++;

        if (config_.show_progress) {
            std::cout << "\n[" << test_num << "/" << total_tests << "] Running test: "
                      << test.name << "\n";
            std::cout << std::string(60, '-') << "\n";
        }

        for (const auto& dataset_name : test.datasets) {
            auto it = config_.dataset_map.find(dataset_name);
            if (it == config_.dataset_map.end()) {
                std::cerr << "⚠️  Warning: Dataset '" << dataset_name << "' not found\n";
                continue;
            }

            const Dataset& dataset = it->second;
            runTest(test, dataset);
        }
    }

    // Write all results to single file
    std::string output_file = generateOutputFilename();
    ResultWriter::writeToCSV(output_file, all_results_);

    std::cout << "\n✅ All tests completed!\n";
    std::cout << "Results saved to: " << output_file << "\n";
    std::cout << "Total results: " << all_results_.size() << "\n\n";
}

void Tester::runTest(const Test& test, const Dataset& dataset) {
    // Load instance
    TSPInstance instance;
    if (!loadInstance(dataset.path, instance)) {
        std::cerr << "❌ Failed to load: " << dataset.path << "\n";
        return;
    }

    if (config_.show_progress) {
        std::cout << "  Dataset: " << dataset.name
                  << " (n=" << instance.size << ")\n";
    }

    // Check if we need snapshots
    bool use_snapshots = !config_.snapshots.times.empty();

    if (use_snapshots) {
        runTestWithSnapshots(test, dataset, instance);
    } else {
        // Run multiple times if count > 1
        for (int run = 0; run < dataset.count; ++run) {
            if (config_.show_progress && dataset.count > 1) {
                std::cout << "    Run " << (run + 1) << "/" << dataset.count << "... ";
                std::cout.flush();
            }

            // Create memory tracker
            MemoryTracker mem_tracker;

            Result result = executeSolver(test, instance);

            // Get peak memory after execution
            result.peak_memory_kb = mem_tracker.getPeakMemoryKB();

            result.instance_name = dataset.name;
            result.instance_size = instance.size;
            result.method_name = test.solver + "::" + test.variant;

            if (dataset.optimal) {
                result.optimal_value = *dataset.optimal;
            } else if (instance.optimal_length) {
                result.optimal_value = *instance.optimal_length;
            }

            if (instance.optimal_tour) {
                result.optimal_tour = *instance.optimal_tour;
            }

            calculateErrors(result);

            // Add run number if multiple runs
            if (dataset.count > 1) {
                result.method_parameters["run"] = std::to_string(run + 1);
            }

            all_results_.push_back(result);

            if (config_.show_progress && dataset.count > 1) {
                std::cout << result.execution_time << " ms\n";
            }
        }

        if (!config_.show_progress || dataset.count == 1) {
            displayResult(all_results_.back(), dataset, test, instance);
        } else {
            // Calculate average for multiple runs
            double avg_time = 0.0;
            for (size_t i = all_results_.size() - dataset.count; i < all_results_.size(); ++i) {
                avg_time += all_results_[i].execution_time;
            }
            avg_time /= dataset.count;
            std::cout << "    Average time: " << std::fixed << std::setprecision(3)
                      << avg_time << " ms\n";
        }
    }
}

void Tester::runTestWithSnapshots(const Test& test, const Dataset& dataset, const TSPInstance& instance) {
    if (config_.show_progress) {
        std::cout << "  Running with " << config_.snapshots.times.size()
                  << " snapshots...\n";
    }

    MemoryTracker mem_tracker;
    std::vector<Result> snapshots;
    Result final_result = executeSolverWithSnapshots(test, instance, snapshots);
    final_result.peak_memory_kb = mem_tracker.getPeakMemoryKB();

    final_result.instance_name = dataset.name;
    final_result.instance_size = instance.size;
    final_result.method_name = test.solver + "::" + test.variant;

    if (dataset.optimal) {
        final_result.optimal_value = *dataset.optimal;
    } else if (instance.optimal_length) {
        final_result.optimal_value = *instance.optimal_length;
    }

    if (instance.optimal_tour) {
        final_result.optimal_tour = *instance.optimal_tour;
    }

    calculateErrors(final_result);
    final_result.method_parameters["snapshot"] = "final";

    // Set optimal values for snapshots
    for (auto& snap : snapshots) {
        snap.instance_name = dataset.name;
        snap.instance_size = instance.size;
        snap.method_name = test.solver + "::" + test.variant;
        snap.optimal_value = final_result.optimal_value;
        snap.optimal_tour = final_result.optimal_tour;
        calculateErrors(snap);
    }

    displayResult(final_result, dataset, test, instance);

    // Add final result
    all_results_.push_back(final_result);

    // Add snapshots
    for (const auto& snap : snapshots) {
        all_results_.push_back(snap);
    }

    if (config_.show_progress && !snapshots.empty()) {
        std::cout << "  Recorded " << snapshots.size() << " snapshot(s)\n";
    }
}

Result Tester::executeSolverWithSnapshots(const Test& test,
                                         const TSPInstance& instance,
                                         std::vector<Result>& snapshots) {
    // For now, just run normally
    // Full snapshot support requires modifying each solver
    Result result = executeSolver(test, instance);

    // Note: Full snapshot implementation would require:
    // 1. Modifying each solver to accept a callback function
    // 2. The callback saves current best solution at snapshot times
    // 3. Solvers pause execution, call callback, then resume

    return result;
}

bool Tester::loadInstance(const std::string& filepath, TSPInstance& instance) {
    return instance.loadFromFile(filepath);
}

Result Tester::executeSolver(const Test& test, const TSPInstance& instance) {
    Result result;
    auto start = std::chrono::high_resolution_clock::now();

    // Brute Force
    if (test.solver == "brute-force") {
        if (test.variant == "dfs") {
            auto sol = BruteForceSolver::solveDFS(instance, test.timeout);
            result.found_tour = sol.tour;
            result.found_value = sol.cost;
            result.method_parameters["nodes_explored"] = std::to_string(sol.nodes_explored);
            result.method_parameters["timeout"] = sol.timeout ? "yes" : "no";
        }
        else if (test.variant == "bfs") {
            auto sol = BruteForceSolver::solveBFS(instance, test.timeout);
            result.found_tour = sol.tour;
            result.found_value = sol.cost;
            result.method_parameters["nodes_explored"] = std::to_string(sol.nodes_explored);
            result.method_parameters["timeout"] = sol.timeout ? "yes" : "no";
        }
        else if (test.variant == "next_permutation") {
            auto sol = BruteForceSolver::solveNextPermutation(instance, test.timeout);
            result.found_tour = sol.tour;
            result.found_value = sol.cost;
            result.method_parameters["permutations"] = std::to_string(sol.nodes_explored);
            result.method_parameters["timeout"] = sol.timeout ? "yes" : "no";
        }
    }
    // Branch and Bound
    else if (test.solver == "branch-and-bound") {
        double initial_upper = std::numeric_limits<double>::infinity();
        if (test.initial_upper) {
            initial_upper = getInitialUpperBound(*test.initial_upper, instance);
            result.method_parameters["initial_upper"] = std::to_string(initial_upper);
        }

        if (test.lower_bound) {
            result.method_parameters["lower_bound"] = *test.lower_bound;
        }

        BranchAndBoundSolution sol;
        if (test.variant == "dfs_upper") {
            sol = BranchAndBoundSolver::solveDFSUpper(instance, test.timeout, initial_upper);
        }
        else if (test.variant == "dfs_bounds") {
            sol = BranchAndBoundSolver::solveDFSBounds(instance, test.timeout, initial_upper);
        }
        else if (test.variant == "bfs_upper") {
            sol = BranchAndBoundSolver::solveBFSUpper(instance, test.timeout, initial_upper);
        }
        else if (test.variant == "bfs_bounds") {
            sol = BranchAndBoundSolver::solveBFSBounds(instance, test.timeout, initial_upper);
        }
        else if (test.variant == "lowest_cost_upper") {
            sol = BranchAndBoundSolver::solveLowestCostUpper(instance, test.timeout, initial_upper);
        }
        else if (test.variant == "lowest_cost_bounds") {
            sol = BranchAndBoundSolver::solveLowestCostBounds(instance, test.timeout, initial_upper);
        }

        result.found_tour = sol.tour;
        result.found_value = sol.cost;
        result.method_parameters["nodes_explored"] = std::to_string(sol.nodes_explored);
        result.method_parameters["nodes_pruned"] = std::to_string(sol.nodes_pruned);
        result.method_parameters["timeout"] = sol.timeout ? "yes" : "no";
    }
    // Nearest Neighbor
    else if (test.solver == "nearest-neighbor") {
        NearestNeighborSolution sol;
        if (test.variant == "default") {
            sol = NearestNeighborSolver::solveDefault(instance);
        }
        else if (test.variant == "branching") {
            sol = NearestNeighborSolver::solveBranching(instance);
        }
        else if (test.variant == "multi_start") {
            sol = NearestNeighborSolver::solveMultiStart(instance);
        }
        else if (test.variant == "multi_start_branching") {
            sol = NearestNeighborSolver::solveMultiStartBranching(instance);
        }

        result.found_tour = sol.tour;
        result.found_value = sol.cost;
        result.method_parameters["iterations"] = std::to_string(sol.iterations);
        if (sol.branches_explored > 0) {
            result.method_parameters["branches_explored"] = std::to_string(sol.branches_explored);
        }
    }
    // Monte Carlo
    else if (test.solver == "random") {
        if (test.variant == "monte_carlo") {
            int max_unique = test.max_unique_tours ? *test.max_unique_tours : 0;
            int early_stop = test.early_stop_seconds ? *test.early_stop_seconds : 0;

            auto sol = MonteCarloSolver::solve(instance, test.timeout,
                                              config_.random_seed,
                                              test.deduplicate,
                                              max_unique, early_stop);

            result.found_tour = sol.tour;
            result.found_value = sol.cost;
            result.method_parameters["tours_sampled"] = std::to_string(sol.tours_sampled);
            if (test.deduplicate) {
                result.method_parameters["unique_tours"] = std::to_string(sol.unique_tours);
            }
            result.method_parameters["timeout"] = sol.timeout ? "yes" : "no";
            result.method_parameters["early_stopped"] = sol.early_stopped ? "yes" : "no";
        }
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    result.execution_time = duration.count() / 1000.0;

    return result;
}

double Tester::getInitialUpperBound(const std::string& method, const TSPInstance& instance) {
    if (method == "nearest_neighbor") {
        auto sol = NearestNeighborSolver::solveDefault(instance);
        return sol.cost;
    }
    return std::numeric_limits<double>::infinity();
}

std::string Tester::formatTour(const std::vector<int>& tour, bool show_all) const {
    if (tour.empty()) return "N/A";

    if (show_all || tour.size() < 16) {
        std::ostringstream oss;
        for (size_t i = 0; i < tour.size(); ++i) {
            if (i > 0) oss << "-";
            oss << tour[i];
        }
        return oss.str();
    }

    std::ostringstream oss;
    oss << tour[0] << "-" << tour[1] << "-" << tour[2] << "-...-"
        << tour[tour.size()-2] << "-" << tour[tour.size()-1];
    return oss.str();
}

void Tester::calculateErrors(Result& result) const {
    if (result.optimal_value > 0 && std::isfinite(result.optimal_value) &&
        std::isfinite(result.found_value) && result.found_value < std::numeric_limits<double>::infinity()) {
        result.absolute_error = result.found_value - result.optimal_value;
        result.relative_error = result.absolute_error / result.optimal_value;
        result.relative_error_percent = result.relative_error * 100.0;
    }
}

void Tester::displayResult(const Result& result, const Dataset& dataset, const Test& test, const TSPInstance& instance) const {
    bool has_solution = std::isfinite(result.found_value) &&
                       result.found_value < std::numeric_limits<double>::infinity();

    std::cout << "\n";
    std::cout << "  📊 Results for: " << dataset.name << "\n";
    std::cout << "  " << std::string(50, '-') << "\n";
    std::cout << "  Instance:       " << dataset.path << "\n";
    std::cout << "  Method:         " << result.method_name << "\n";

    if (result.optimal_value > 0) {
        std::cout << "  Optimal:        " << std::fixed << std::setprecision(2)
                  << result.optimal_value;
        if (!result.optimal_tour.empty() && result.optimal_tour.size() < 16) {
            std::cout << " [" << formatTour(result.optimal_tour) << "]";
        }
        std::cout << "\n";
    }

    if (has_solution) {
        std::cout << "  Found:          " << std::fixed << std::setprecision(2)
                  << result.found_value;
        if (!result.found_tour.empty()) {
            std::cout << " [" << formatTour(result.found_tour, instance.size < 16) << "]";
        }
        std::cout << "\n";
    } else {
        std::cout << "  Found:          NO SOLUTION (timed out)\n";
    }

    std::cout << "  Time:           " << std::fixed << std::setprecision(3)
              << result.execution_time << " ms\n";

    std::cout << "  Memory:         " << result.peak_memory_kb << " KB\n";

    if (result.optimal_value > 0 && has_solution) {
        std::cout << "  Error:          " << std::fixed << std::setprecision(2)
                  << result.absolute_error << " ("
                  << std::setprecision(2) << result.relative_error_percent << "%)\n";
    }

    if (!result.method_parameters.empty()) {
        std::cout << "  Parameters:     ";
        bool first = true;
        for (const auto& [key, value] : result.method_parameters) {
            if (!first) std::cout << ", ";
            std::cout << key << "=" << value;
            first = false;
        }
        std::cout << "\n";
    }

    std::cout << "\n";
}

} // namespace tsp