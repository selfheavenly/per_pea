//
// Monte Carlo (Random Sampling) TSP Solver
//

#ifndef PEA_TSP_2_MONTE_CARLO_SOLVER_H
#define PEA_TSP_2_MONTE_CARLO_SOLVER_H

#include "../core/tsp_instance.h"
#include <vector>
#include <limits>
#include <random>
#include <set>
#include <chrono>

namespace tsp {

    struct MonteCarloSolution {
        std::vector<int> tour;
        double cost;
        bool timeout;
        bool early_stopped;
        long long tours_sampled;
        long long unique_tours;

        MonteCarloSolution() : cost(std::numeric_limits<double>::infinity()),
                              timeout(false), early_stopped(false),
                              tours_sampled(0), unique_tours(0) {}
    };

    class MonteCarloSolver {
    public:
        /**
         * Random sampling TSP solver
         * @param instance TSP instance
         * @param timeout_sec Maximum runtime in seconds
         * @param seed Random seed
         * @param deduplicate Track unique tours (slower but more informative)
         * @param max_unique_tours Stop after finding this many unique tours
         * @param early_stop_seconds Stop if no improvement after this many seconds
         */
        static MonteCarloSolution solve(const TSPInstance& instance,
                                       int timeout_sec,
                                       unsigned int seed = 42,
                                       bool deduplicate = false,
                                       int max_unique_tours = 0,
                                       int early_stop_seconds = 0);

    private:
        // Generate random tour and calculate its cost
        static double randomTour(const TSPInstance& instance,
                                std::mt19937& rng,
                                std::vector<int>& tour);

        // Hash function for tour deduplication
        static size_t hashTour(const std::vector<int>& tour);
    };

} // namespace tsp

#endif // PEA_TSP_2_MONTE_CARLO_SOLVER_H