//
// Branch and Bound TSP Solvers
//

#ifndef PEA_TSP_2_BRANCH_AND_BOUND_SOLVER_H
#define PEA_TSP_2_BRANCH_AND_BOUND_SOLVER_H

#include "../core/tsp_instance.h"
#include <vector>
#include <limits>
#include <queue>
#include <chrono>
#include <cstdint>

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
                                                 double initial_upper = std::numeric_limits<double>::infinity(),
                                                 const std::string& lower_bound_type = "simple");

    // BFS with upper bound only (uses bitmask for memory efficiency)
    static BranchAndBoundSolution solveBFSUpper(const TSPInstance& instance,
                                                int timeout_sec,
                                                double initial_upper = std::numeric_limits<double>::infinity());

    // BFS with upper + lower bounds (uses bitmask)
    static BranchAndBoundSolution solveBFSBounds(const TSPInstance& instance,
                                                 int timeout_sec,
                                                 double initial_upper = std::numeric_limits<double>::infinity(),
                                                 const std::string& lower_bound_type = "simple");

    // Lowest-cost-first with upper bound (uses bitmask)
    static BranchAndBoundSolution solveLowestCostUpper(const TSPInstance& instance,
                                                       int timeout_sec,
                                                       double initial_upper = std::numeric_limits<double>::infinity());

    // Lowest-cost-first with bounds (uses bitmask)
    static BranchAndBoundSolution solveLowestCostBounds(const TSPInstance& instance,
                                                        int timeout_sec,
                                                        double initial_upper = std::numeric_limits<double>::infinity(),
                                                        const std::string& lower_bound_type = "simple");

private:
    // DFS node structure (full state for backtracking)
    struct DFSNode {
        std::vector<int> path;
        std::vector<bool> visited;
        double cost;
        double lower_bound;
    };

    // BFS/PQ node structure (compact with bitmask)
    struct CompactNode {
        uint64_t visited_mask;  // Bitmask for visited cities (supports up to 64 cities)
        int last_city;
        double cost;
        double lower_bound;

        // Path reconstruction - only store parent indices
        int parent_idx;

        bool operator>(const CompactNode& other) const {
            return lower_bound > other.lower_bound;
        }
    };

    // Calculate lower bound based on type
    static double calculateLowerBound(const TSPInstance& instance,
                                     const std::vector<int>& path,
                                     const std::vector<bool>& visited,
                                     double current_cost,
                                     const std::string& type);

    // Simple heuristic lower bound
    static double calculateSimpleLowerBound(const TSPInstance& instance,
                                           const std::vector<int>& path,
                                           const std::vector<bool>& visited,
                                           double current_cost);

    // MST-based lower bound (Prim's algorithm on remaining cities)
    static double calculateMSTLowerBound(const TSPInstance& instance,
                                        const std::vector<int>& path,
                                        const std::vector<bool>& visited,
                                        double current_cost);

    // DFS recursive helper
    static void dfsRecursive(const TSPInstance& instance,
                            DFSNode& node,
                            BranchAndBoundSolution& solution,
                            double& upper_bound,
                            bool use_lower_bound,
                            const std::string& lower_bound_type,
                            const std::chrono::steady_clock::time_point& deadline,
                            bool& timed_out);

    // Reconstruct path from compact nodes
    static std::vector<int> reconstructPath(const std::vector<CompactNode>& nodes, int final_idx);
};

} // namespace tsp

#endif // PEA_TSP_2_BRANCH_AND_BOUND_SOLVER_H