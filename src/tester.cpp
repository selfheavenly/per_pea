#include "tester.h"
#include "algorithms/brute_force_solver.h"
#include "algorithms/branch_and_bound_solver.h"
#include "algorithms/nearest_neighbor_solver.h"
#include "algorithms/monte_carlo_solver.h"
#include "algorithms/tabu_search_solver.h"
#include "algorithms/simulated_annealing_solver.h"
#include "algorithms/aco_solver.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <filesystem>
#include <sstream>
#include <ctime>
#include <set>
#include <cmath>
#include <fstream>

namespace tsp {

Tester::Tester(const Config& config) : config_(config) {
    std::filesystem::create_directories(config_.output_dir);
    output_file_ = generateOutputFilename();
    initializeOutputFile();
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

    std::set<std::string> unique_datasets;
    for (const auto& test : config_.tests) {
        for (const auto& ds : test.datasets) {
            unique_datasets.insert(ds);
        }
    }

    std::ostringstream oss;
    oss << config_.output_dir << "/"
        << "results_"
        << config_.tests.size() << "tests_"
        << unique_datasets.size() << "datasets_"
        << timestamp
        << ".csv";

    return oss.str();
}

void Tester::initializeOutputFile() {
    std::ofstream file(output_file_);
    if (!file.is_open()) {
        std::cerr << "[WARNING] Error: Cannot create output file: " << output_file_ << "\n";
        return;
    }

    std::set<std::string> potential_params = {
        "nodes_explored", "nodes_pruned", "timeout", "iterations",
        "branches_explored", "tours_sampled", "unique_tours",
        "early_stopped", "initial_upper", "lower_bound", "permutations",
        "moves_evaluated", "tabu_overrides", "tabu_tenure", "max_iterations",
        "accepted_moves", "rejected_moves", "worse_accepted", "initial_temp",
        "final_temp", "cooling_scheme"
    };

    file << "Instance,Size,Method,Optimal,Found,Error_abs,Error_rel_%,"
         << "Time_ms,Optimal_tour,Found_tour";

    for (const auto& param : potential_params) {
        file << "," << param;
    }
    file << "\n";

    file.close();

    std::cout << "[OK] Output file initialized: " << output_file_ << "\n";
}

void Tester::saveIncrementalResult(const Result& result) {
    std::ofstream file(output_file_, std::ios::app);
    if (!file.is_open()) {
        std::cerr << "[WARNING] Warning: Cannot append to output file\n";
        return;
    }

    std::vector<std::string> param_keys = {
        "nodes_explored", "nodes_pruned", "timeout", "iterations",
        "branches_explored", "tours_sampled", "unique_tours",
        "early_stopped", "initial_upper", "lower_bound", "permutations",
        "moves_evaluated", "tabu_overrides", "tabu_tenure", "max_iterations",
        "accepted_moves", "rejected_moves", "worse_accepted", "initial_temp",
        "final_temp", "cooling_scheme"
    };

    bool has_solution = std::isfinite(result.found_value) &&
                       result.found_value < std::numeric_limits<double>::infinity();

    file << result.instance_name << ","
         << result.instance_size << ","
         << result.method_name << ",";

    if (result.optimal_value > 0 && std::isfinite(result.optimal_value)) {
        file << std::fixed << std::setprecision(2) << result.optimal_value;
    } else {
        file << "N/A";
    }
    file << ",";

    if (has_solution) {
        file << std::fixed << std::setprecision(2) << result.found_value;
    } else {
        file << "NO_SOLUTION";
    }
    file << ",";

    if (result.optimal_value > 0 && std::isfinite(result.optimal_value) && has_solution) {
        file << std::fixed << std::setprecision(2) << result.absolute_error << ","
             << std::fixed << std::setprecision(4) << result.relative_error_percent;
    } else {
        file << "N/A,N/A";
    }
    file << ",";

    file << std::fixed << std::setprecision(3) << result.execution_time << ",";

    file << "\"";
    if (!result.optimal_tour.empty() && result.optimal_tour.size() < 20) {
        for (size_t i = 0; i < result.optimal_tour.size(); i++) {
            if (i > 0) file << "-";
            file << result.optimal_tour[i];
        }
    } else if (!result.optimal_tour.empty()) {
        file << result.optimal_tour[0] << "-...-"
             << result.optimal_tour[result.optimal_tour.size()-1];
    } else {
        file << "N/A";
    }
    file << "\",";

    file << "\"";
    if (has_solution && !result.found_tour.empty()) {
        if (result.found_tour.size() < 20) {
            for (size_t i = 0; i < result.found_tour.size(); i++) {
                if (i > 0) file << "-";
                file << result.found_tour[i];
            }
        } else {
            file << result.found_tour[0] << "-...-"
                 << result.found_tour[result.found_tour.size()-1];
        }
    } else {
        file << "NO_SOLUTION";
    }
    file << "\"";

    for (const auto& key : param_keys) {
        file << ",";
        auto it = result.method_parameters.find(key);
        if (it != result.method_parameters.end()) {
            file << it->second;
        }
    }

    file << "\n";
    file.flush();
    file.close();
}

void Tester::runAll() {
    std::cout << "\n[START] Starting TSP Benchmark Suite\n";
    std::cout << "================================\n";
    std::cout << "Tests: " << config_.tests.size()
              << " | Datasets: " << config_.dataset_map.size() << "\n";
    std::cout << "Results saving to: " << output_file_ << "\n\n";

    int test_num = 0;
    int total_tests = config_.tests.size();
    int completed_tests = 0;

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
                std::cerr << "[WARNING] Warning: Dataset '" << dataset_name << "' not found\n";
                continue;
            }

            const Dataset& dataset = it->second;
            runTest(test, dataset);
            completed_tests++;
        }
    }

    std::cout << "\n[OK] All tests completed!\n";
    std::cout << "Results saved to: " << output_file_ << "\n";
    std::cout << "Total completed: " << completed_tests << "\n\n";
}

void Tester::runTest(const Test& test, const Dataset& dataset) {
    TSPInstance instance;
    if (!loadInstance(dataset.path, instance)) {
        std::cerr << "[ERROR] Failed to load: " << dataset.path << "\n";
        return;
    }

    if (config_.show_progress) {
        std::cout << "  Dataset: " << dataset.name
                  << " (n=" << instance.size << ")\n";
    }

    Result result = executeSolver(test, instance);

    result.instance_name = dataset.name;
    result.instance_size = instance.size;
    result.method_name = test.solver + "::" + test.variant;

    if (dataset.optimal) {
        result.optimal_value = static_cast<double>(*dataset.optimal);
    } else if (instance.optimal_length) {
        result.optimal_value = *instance.optimal_length;
    }

    if (instance.optimal_tour) {
        result.optimal_tour = *instance.optimal_tour;
    }

    calculateErrors(result);
    saveIncrementalResult(result);

    if (config_.show_progress) {
        displayResult(result, dataset, test, instance);
    }
}

bool Tester::loadInstance(const std::string& filepath, TSPInstance& instance) {
    return instance.loadFromFile(filepath);
}

Result Tester::executeSolver(const Test& test, const TSPInstance& instance) {
    Result result;
    auto start = std::chrono::high_resolution_clock::now();

    if (test.solver == "brute-force") {
        if (test.variant == "dfs") {
            auto sol = BruteForceSolver::solveDFS(instance, test.timeout);
            result.found_tour = std::move(sol.tour);
            result.found_value = sol.cost;
            result.method_parameters["nodes_explored"] = std::to_string(sol.nodes_explored);
            result.method_parameters["timeout"] = sol.timeout ? "yes" : "no";
        }
        else if (test.variant == "bfs") {
            auto sol = BruteForceSolver::solveBFS(instance, test.timeout);
            result.found_tour = std::move(sol.tour);
            result.found_value = sol.cost;
            result.method_parameters["nodes_explored"] = std::to_string(sol.nodes_explored);
            result.method_parameters["timeout"] = sol.timeout ? "yes" : "no";
        }
        else if (test.variant == "next_permutation") {
            auto sol = BruteForceSolver::solveNextPermutation(instance, test.timeout);
            result.found_tour = std::move(sol.tour);
            result.found_value = sol.cost;
            result.method_parameters["permutations"] = std::to_string(sol.nodes_explored);
            result.method_parameters["timeout"] = sol.timeout ? "yes" : "no";
        }
    }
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

        result.found_tour = std::move(sol.tour);
        result.found_value = sol.cost;
        result.method_parameters["nodes_explored"] = std::to_string(sol.nodes_explored);
        result.method_parameters["nodes_pruned"] = std::to_string(sol.nodes_pruned);
        result.method_parameters["timeout"] = sol.timeout ? "yes" : "no";
    }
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

        result.found_tour = std::move(sol.tour);
        result.found_value = sol.cost;
        result.method_parameters["iterations"] = std::to_string(sol.iterations);
        if (sol.branches_explored > 0) {
            result.method_parameters["branches_explored"] = std::to_string(sol.branches_explored);
        }
    }
    else if (test.solver == "random") {
        if (test.variant == "monte_carlo") {
            int max_unique = test.max_unique_tours ? *test.max_unique_tours : 0;
            int early_stop = test.early_stop_seconds ? *test.early_stop_seconds : 0;

            auto sol = MonteCarloSolver::solve(instance, test.timeout,
                                              config_.random_seed,
                                              test.deduplicate,
                                              max_unique, early_stop);

            result.found_tour = std::move(sol.tour);
            result.found_value = sol.cost;
            result.method_parameters["tours_sampled"] = std::to_string(sol.tours_sampled);
            if (test.deduplicate) {
                result.method_parameters["unique_tours"] = std::to_string(sol.unique_tours);
            }
            result.method_parameters["timeout"] = sol.timeout ? "yes" : "no";
            result.method_parameters["early_stopped"] = sol.early_stopped ? "yes" : "no";
        }
    }
    else if (test.solver == "tabu-search") {
        int tabu_tenure = test.tabu_tenure ? *test.tabu_tenure : -1;
        int max_iterations = test.max_iterations ? *test.max_iterations : -1;
        int tenure_variation = test.tenure_variation ? *test.tenure_variation : 0;

        auto sol = TabuSearch::solve(instance, test.timeout, tabu_tenure, max_iterations, true, tenure_variation);

        result.found_tour = std::move(sol.tour);
        result.found_value = sol.cost;
        result.method_parameters["iterations"] = std::to_string(sol.iterations);
        result.method_parameters["moves_evaluated"] = std::to_string(sol.moves_evaluated);
        result.method_parameters["tabu_overrides"] = std::to_string(sol.tabu_overrides);
        result.method_parameters["timeout"] = sol.timeout ? "yes" : "no";

        if (tabu_tenure > 0) {
            result.method_parameters["tabu_tenure"] = std::to_string(tabu_tenure);
        }
        if (max_iterations > 0) {
            result.method_parameters["max_iterations"] = std::to_string(max_iterations);
        }
    }
    else if (test.solver == "simulated-annealing") {
        CoolingScheme scheme = CoolingScheme::GEOMETRIC;
        if (test.cooling_scheme) {
            if (*test.cooling_scheme == "geometric") scheme = CoolingScheme::GEOMETRIC;
            else if (*test.cooling_scheme == "linear") scheme = CoolingScheme::LINEAR;
            else if (*test.cooling_scheme == "logarithmic") scheme = CoolingScheme::LOGARITHMIC;
            else if (*test.cooling_scheme == "exponential") scheme = CoolingScheme::EXPONENTIAL;
        }

        double initial_temp = test.initial_temperature ? *test.initial_temperature : -1.0;
        double alpha = test.alpha ? *test.alpha : 0.995;
        double min_temp = test.min_temperature ? *test.min_temperature : 0.01;
        int iter_per_temp = test.iterations_per_temp ? *test.iterations_per_temp : -1;

        auto sol = SimulatedAnnealing::solve(
            instance, test.timeout, scheme, initial_temp, alpha, min_temp,
            iter_per_temp, config_.random_seed
        );

        result.found_tour = std::move(sol.tour);
        result.found_value = sol.cost;
        result.method_parameters["iterations"] = std::to_string(sol.iterations);
        result.method_parameters["accepted_moves"] = std::to_string(sol.accepted_moves);
        result.method_parameters["rejected_moves"] = std::to_string(sol.rejected_moves);
        result.method_parameters["worse_accepted"] = std::to_string(sol.worse_accepted);
        result.method_parameters["initial_temp"] = std::to_string(sol.initial_temperature);
        result.method_parameters["final_temp"] = std::to_string(sol.final_temperature);
        result.method_parameters["cooling_scheme"] = SimulatedAnnealing::getCoolingSchemeString(scheme);
        result.method_parameters["timeout"] = sol.timeout ? "yes" : "no";
    }
    else if (test.solver == "aco") {
        // Parse pheromone update scheme from variant
        PheromoneUpdateScheme scheme = PheromoneUpdateScheme::CAS;
        if (test.variant == "cas") {
            scheme = PheromoneUpdateScheme::CAS;
        } else if (test.variant == "das") {
            scheme = PheromoneUpdateScheme::DAS;
        } else if (test.variant == "qas") {
            scheme = PheromoneUpdateScheme::QAS;
        }

        // Get parameters with defaults matching requirements
        // Default: α=1, β=3, ρ=0.5, m=n
        double alpha = test.alpha ? *test.alpha : 1.0;
        double beta = test.beta ? *test.beta : 3.0;
        double rho = test.rho ? *test.rho : 0.5;
        int num_ants = test.num_ants ? *test.num_ants : -1;  // -1 means m=n

        auto sol = ACOSolver::solve(
            instance, test.timeout, alpha, beta, rho, num_ants, scheme, config_.random_seed
        );

        result.found_tour = std::move(sol.tour);
        result.found_value = sol.cost;

        // Track all statistics for result CSV
        result.method_parameters["iterations"] = std::to_string(sol.iterations);
        result.method_parameters["best_iteration"] = std::to_string(sol.best_iteration);
        result.method_parameters["alpha"] = std::to_string(alpha);
        result.method_parameters["beta"] = std::to_string(beta);
        result.method_parameters["rho"] = std::to_string(rho);
        result.method_parameters["num_ants"] = std::to_string(num_ants);
        result.method_parameters["scheme"] = sol.scheme_name;
        result.method_parameters["avg_tour_length"] = std::to_string(sol.avg_tour_length);
        result.method_parameters["timeout"] = sol.timeout ? "yes" : "no";

        if (sol.stagnation_count > 0) {
            result.method_parameters["stagnation"] = std::to_string(sol.stagnation_count);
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
    std::cout << "  [RESULTS] Results for: " << dataset.name << "\n";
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