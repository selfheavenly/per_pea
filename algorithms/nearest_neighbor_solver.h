//
// Nearest Neighbor TSP Solvers
//

#ifndef PEA_TSP_2_NEAREST_NEIGHBOR_SOLVER_H
#define PEA_TSP_2_NEAREST_NEIGHBOR_SOLVER_H

#include "../core/tsp_instance.h"
#include <vector>
#include <limits>

namespace tsp {

    struct NearestNeighborSolution {
        std::vector<int> tour;
        double cost;
        long long iterations;
        long long branches_explored;  // For branching variants

        NearestNeighborSolution()
            : cost(std::numeric_limits<double>::infinity()),
              iterations(0),
              branches_explored(0) {}
    };

    class NearestNeighborSolver {
    public:
        // Standard nearest neighbor from city 0
        static NearestNeighborSolution solveDefault(const TSPInstance& instance);

        // Nearest neighbor with branching on ties (equal distances)
        static NearestNeighborSolution solveBranching(const TSPInstance& instance);

        // Multi-start: try from all cities, return best
        static NearestNeighborSolution solveMultiStart(const TSPInstance& instance);

        // Multi-start with branching on ties
        static NearestNeighborSolution solveMultiStartBranching(const TSPInstance& instance);

    private:
        // Single greedy construction from a start city
        static void greedyTour(const TSPInstance& instance, int start,
                              std::vector<int>& tour, double& cost);

        // Branching greedy with tie handling
        static void branchingGreedy(const TSPInstance& instance, int start,
                                   std::vector<int>& best_tour, double& best_cost,
                                   long long& branches);
    };

} // namespace tsp

#endif // PEA_TSP_2_NEAREST_NEIGHBOR_SOLVER_H