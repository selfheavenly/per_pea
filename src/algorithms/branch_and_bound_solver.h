//
// Branch and Bound TSP Solvers
//

#ifndef PEA_TSP_2_BRANCH_AND_BOUND_SOLVER_H
#define PEA_TSP_2_BRANCH_AND_BOUND_SOLVER_H

#include "../tsp_instance.h"
#include <vector>
#include <limits>
#include <queue>
#include <chrono>

namespace tsp {

struct BranchAndBoundSolution {
    std::vector<int> tour;
    double cost;
    bool timeout;
    long long nodes_explored;
    long long nodes_pruned;

    BranchAndBoundSolution() : cost(std::numeric_limits<double>::infinity()),
                               timeout(false), nodes_explored(0), nodes_pruned(0) {}
};

class BranchAndBoundSolver {
public:
    // DFS with upper bound only
    static BranchAndBoundSolution solveDFSUpper(const TSPInstance& instance,
                                                int timeout_sec,
                                                double initial_upper = std::numeric_limits<double>::infinity());

    // DFS with upper + lower bounds
    static BranchAndBoundSolution solveDFSBounds(const TSPInstance& instance,
                                                 int timeout_sec,
                                                 double initial_upper = std::numeric_limits<double>::infinity());

    // BFS with upper bound only
    static BranchAndBoundSolution solveBFSUpper(const TSPInstance& instance,
                                                int timeout_sec,
                                                double initial_upper = std::numeric_limits<double>::infinity());

    // BFS with upper + lower bounds
    static BranchAndBoundSolution solveBFSBounds(const TSPInstance& instance,
                                                 int timeout_sec,
                                                 double initial_upper = std::numeric_limits<double>::infinity());

    // Lowest-cost-first with upper bound
    static BranchAndBoundSolution solveLowestCostUpper(const TSPInstance& instance,
                                                       int timeout_sec,
                                                       double initial_upper = std::numeric_limits<double>::infinity());

    // Lowest-cost-first with bounds
    static BranchAndBoundSolution solveLowestCostBounds(const TSPInstance& instance,
                                                        int timeout_sec,
                                                        double initial_upper = std::numeric_limits<double>::infinity());

private:
    struct Node {
        std::vector<int> path;
        std::vector<bool> visited;
        double cost;
        double lower_bound;

        bool operator>(const Node& other) const {
            return lower_bound > other.lower_bound;
        }
    };

    // Calculate simple lower bound (sum of two smallest edges from each unvisited city)
    static double calculateLowerBound(const TSPInstance& instance,
                                     const std::vector<int>& path,
                                     const std::vector<bool>& visited,
                                     double current_cost);

    static void dfsRecursive(const TSPInstance& instance,
                            Node& node,
                            BranchAndBoundSolution& solution,
                            double& upper_bound,
                            bool use_lower_bound,
                            const std::chrono::steady_clock::time_point& deadline,
                            bool& timed_out);
};

} // namespace tsp

#endif // PEA_TSP_2_BRANCH_AND_BOUND_SOLVER_H