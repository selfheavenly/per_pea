//
// Monte Carlo (Random Sampling) TSP Solver Implementation
//

#include "monte_carlo_solver.h"
#include <algorithm>

namespace tsp {

double MonteCarloSolver::randomTour(const TSPInstance& instance,
                                   std::mt19937& rng,
                                   std::vector<int>& tour) {
    tour.clear();
    tour.push_back(0); // Start at city 0

    // Create list of remaining cities
    std::vector<int> remaining;
    for (int i = 1; i < instance.size; ++i) {
        remaining.push_back(i);
    }

    // Shuffle and add to tour
    std::shuffle(remaining.begin(), remaining.end(), rng);
    tour.insert(tour.end(), remaining.begin(), remaining.end());

    // Calculate cost
    double cost = 0.0;
    for (size_t i = 0; i < tour.size() - 1; ++i) {
        cost += instance.distance_matrix[tour[i]][tour[i + 1]];
    }
    cost += instance.distance_matrix[tour.back()][0]; // Return to start

    return cost;
}

size_t MonteCarloSolver::hashTour(const std::vector<int>& tour) {
    size_t hash = 0;
    size_t multiplier = 1;
    for (int city : tour) {
        hash += city * multiplier;
        multiplier *= 1000003; // Large prime
    }
    return hash;
}

MonteCarloSolution MonteCarloSolver::solve(const TSPInstance& instance,
                                          int timeout_sec,
                                          unsigned int seed,
                                          bool deduplicate,
                                          int max_unique_tours,
                                          int early_stop_seconds) {
    MonteCarloSolution solution;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeout_sec);
    auto last_improvement = std::chrono::steady_clock::now();

    std::mt19937 rng(seed);
    std::set<size_t> seen_tours;

    while (true) {
        auto now = std::chrono::steady_clock::now();

        // Check timeout
        if (now >= deadline) {
            solution.timeout = true;
            break;
        }

        // Check early stop (no improvement)
        if (early_stop_seconds > 0) {
            auto seconds_since_improvement =
                std::chrono::duration_cast<std::chrono::seconds>(now - last_improvement).count();
            if (seconds_since_improvement >= early_stop_seconds) {
                solution.early_stopped = true;
                break;
            }
        }

        // Generate random tour
        std::vector<int> tour;
        double cost = randomTour(instance, rng, tour);
        solution.tours_sampled++;

        // Track unique tours if requested
        if (deduplicate) {
            size_t tour_hash = hashTour(tour);
            if (seen_tours.insert(tour_hash).second) {
                solution.unique_tours++;

                // Check max unique tours limit
                if (max_unique_tours > 0 && solution.unique_tours >= max_unique_tours) {
                    break;
                }
            }
        }

        // Update best solution
        if (cost < solution.cost) {
            solution.cost = cost;
            solution.tour = tour;
            last_improvement = now;
        }
    }

    return solution;
}

} // namespace tsp