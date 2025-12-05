//
// Created by Kamil Sobierajski on 02/11/2025.
//

#ifndef PEA_TSP_2_BRUTE_FORCE_SOLVER_H
#define PEA_TSP_2_BRUTE_FORCE_SOLVER_H

#include "../core/tsp_instance.h"
#include <vector>
#include <limits>
#include <algorithm>
#include <queue>
#include <chrono>

namespace tsp {

    struct BruteForceSolution {
        std::vector<int> tour;
        double cost;
        bool timeout;
        long long nodes_explored;

        BruteForceSolution() : cost(std::numeric_limits<double>::infinity()),
                              timeout(false), nodes_explored(0) {}
    };

    class BruteForceSolver {
    public:
        // DFS-based exhaustive search
        static BruteForceSolution solveDFS(const TSPInstance& instance, int timeout_sec);

        // BFS-based exhaustive search
        static BruteForceSolution solveBFS(const TSPInstance& instance, int timeout_sec);

        // std::next_permutation based
        static BruteForceSolution solveNextPermutation(const TSPInstance& instance, int timeout_sec);

    private:
        struct DFSState {
            std::vector<int> path;
            std::vector<bool> visited;
            double cost;
        };

        struct BFSState {
            std::vector<int> path;
            std::vector<bool> visited;
            double cost;
        };

        static void dfsRecursive(const TSPInstance& instance,
                                DFSState& state,
                                BruteForceSolution& best,
                                const std::chrono::steady_clock::time_point& deadline,
                                bool& timed_out);
    };

} // namespace tsp

#endif // PEA_TSP_2_BRUTE_FORCE_SOLVER_H