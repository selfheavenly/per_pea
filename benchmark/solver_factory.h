#ifndef TSP_SOLVER_FACTORY_H
#define TSP_SOLVER_FACTORY_H

#include "../core/tsp_instance.h"
#include "../core/result.h"
#include "../config/config_types.h"

namespace tsp {

    /**
     * Factory for creating and executing TSP solver algorithms
     * Dispatches to appropriate solver based on test configuration
     */
    class SolverFactory {
    public:
        /**
         * Execute solver based on test configuration
         * @param test Test configuration with solver type and parameters
         * @param instance TSP instance to solve
         * @param random_seed Random seed for stochastic algorithms
         * @return Result with tour, cost, and statistics
         */
        static Result execute(const Test& test,
                             const TSPInstance& instance,
                             int random_seed);

    private:
        static Result executeBruteForce(const Test& test, const TSPInstance& instance);
        static Result executeBranchAndBound(const Test& test, const TSPInstance& instance);
        static Result executeNearestNeighbor(const Test& test, const TSPInstance& instance);
        static Result executeMonteCarlo(const Test& test, const TSPInstance& instance, int random_seed);
        static Result executeTabuSearch(const Test& test, const TSPInstance& instance);
        static Result executeSimulatedAnnealing(const Test& test, const TSPInstance& instance, int random_seed);
        static Result executeACO(const Test& test, const TSPInstance& instance, int random_seed);

        /**
         * Get initial upper bound for branch and bound
         */
        static double getInitialUpperBound(const std::string& method, const TSPInstance& instance);
    };

} // namespace tsp

#endif // TSP_SOLVER_FACTORY_H