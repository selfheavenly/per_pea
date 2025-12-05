#include "solver_factory.h"
#include "../algorithms/brute_force_solver.h"
#include "../algorithms/branch_and_bound_solver.h"
#include "../algorithms/nearest_neighbor_solver.h"
#include "../algorithms/monte_carlo_solver.h"
#include "../algorithms/tabu_search_solver.h"
#include "../algorithms/simulated_annealing_solver.h"
#include "../algorithms/aco_solver.h"
#include <limits>

namespace tsp {

Result SolverFactory::execute(const Test& test,
                              const TSPInstance& instance,
                              int random_seed) {
    if (test.solver == "brute-force") {
        return executeBruteForce(test, instance);
    } else if (test.solver == "branch-and-bound") {
        return executeBranchAndBound(test, instance);
    } else if (test.solver == "nearest-neighbor") {
        return executeNearestNeighbor(test, instance);
    } else if (test.solver == "random") {
        return executeMonteCarlo(test, instance, random_seed);
    } else if (test.solver == "tabu-search") {
        return executeTabuSearch(test, instance);
    } else if (test.solver == "simulated-annealing") {
        return executeSimulatedAnnealing(test, instance, random_seed);
    } else if (test.solver == "aco") {
        return executeACO(test, instance, random_seed);
    }

    // Unknown solver - return empty result
    Result result;
    result.found_value = std::numeric_limits<double>::infinity();
    return result;
}

Result SolverFactory::executeBruteForce(const Test& test, const TSPInstance& instance) {
    Result result;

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

    return result;
}

Result SolverFactory::executeBranchAndBound(const Test& test, const TSPInstance& instance) {
    Result result;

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

    return result;
}

Result SolverFactory::executeNearestNeighbor(const Test& test, const TSPInstance& instance) {
    Result result;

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

    return result;
}

Result SolverFactory::executeMonteCarlo(const Test& test, 
                                       const TSPInstance& instance,
                                       int random_seed) {
    Result result;

    if (test.variant == "monte_carlo") {
        int max_unique = test.max_unique_tours ? *test.max_unique_tours : 0;
        int early_stop = test.early_stop_seconds ? *test.early_stop_seconds : 0;

        auto sol = MonteCarloSolver::solve(instance, test.timeout,
                                          random_seed,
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

    return result;
}

Result SolverFactory::executeTabuSearch(const Test& test, const TSPInstance& instance) {
    Result result;

    int tabu_tenure = test.tabu_tenure ? *test.tabu_tenure : -1;
    double tabu_list_size = test.tabu_list_size ? *test.tabu_list_size : -1.0;
    int max_iterations = test.max_iterations ? *test.max_iterations : -1;
    int tenure_variation = test.tenure_variation ? *test.tenure_variation : 0;

    auto sol = TabuSearch::solve(instance, test.timeout, tabu_tenure,
                                max_iterations, true, tenure_variation, tabu_list_size);

    result.found_tour = std::move(sol.tour);
    result.found_value = sol.cost;
    result.method_parameters["iterations"] = std::to_string(sol.iterations);
    result.method_parameters["moves_evaluated"] = std::to_string(sol.moves_evaluated);
    result.method_parameters["tabu_overrides"] = std::to_string(sol.tabu_overrides);
    result.method_parameters["timeout"] = sol.timeout ? "yes" : "no";

    if (tabu_tenure > 0) {
        result.method_parameters["tabu_tenure"] = std::to_string(tabu_tenure);
    }
    if (tabu_list_size > 0) {
        result.method_parameters["tabu_list_size"] = std::to_string(tabu_list_size);
    }
    if (max_iterations > 0) {
        result.method_parameters["max_iterations"] = std::to_string(max_iterations);
    }

    return result;
}

Result SolverFactory::executeSimulatedAnnealing(const Test& test,
                                                const TSPInstance& instance,
                                                int random_seed) {
    Result result;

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
        iter_per_temp, random_seed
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

    return result;
}

Result SolverFactory::executeACO(const Test& test,
                                const TSPInstance& instance,
                                int random_seed) {
    Result result;

    // Parse pheromone update scheme from variant
    PheromoneUpdateScheme scheme = PheromoneUpdateScheme::CAS;
    if (test.variant == "cas") {
        scheme = PheromoneUpdateScheme::CAS;
    } else if (test.variant == "das") {
        scheme = PheromoneUpdateScheme::DAS;
    } else if (test.variant == "qas") {
        scheme = PheromoneUpdateScheme::QAS;
    }

    // Get parameters with defaults
    double alpha = test.alpha ? *test.alpha : 1.0;
    double beta = test.beta ? *test.beta : 3.0;
    double rho = test.rho ? *test.rho : 0.5;
    int num_ants = test.num_ants ? *test.num_ants : -1;  // -1 means m=n

    auto sol = ACOSolver::solve(
        instance, test.timeout, alpha, beta, rho, num_ants, scheme, random_seed
    );

    result.found_tour = std::move(sol.tour);
    result.found_value = sol.cost;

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

    return result;
}

double SolverFactory::getInitialUpperBound(const std::string& method, 
                                          const TSPInstance& instance) {
    if (method == "nearest_neighbor") {
        auto sol = NearestNeighborSolver::solveDefault(instance);
        return sol.cost;
    }
    return std::numeric_limits<double>::infinity();
}

} // namespace tsp