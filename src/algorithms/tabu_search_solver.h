//
// Created by Kamil Sobierajski on 15/11/2025.
//

#ifndef PEA_TSP_3_TABU_SEARCH_SOLVER_H
#define PEA_TSP_3_TABU_SEARCH_SOLVER_H

#include "tsp_instance.h"
#include <vector>
#include <unordered_set>
#include <cstdint>

namespace tsp {

    struct TabuSearchSolution {
        std::vector<int> tour;
        double cost = std::numeric_limits<double>::infinity();
        int iterations = 0;
        int moves_evaluated = 0;
        int tabu_overrides = 0;
        bool timeout = false;
    };

    class TabuSearch {
    public:
        static TabuSearchSolution solve(
            const TSPInstance& instance,
            int timeout_seconds = 900,
            int tabu_tenure = -1,
            int max_iterations = -1,
            bool use_aspiration = true,
            int tenure_variation = 0
        );

    private:
        struct Move {
            int i;
            int j;
            double delta;

            Move(int i_, int j_, double d) : i(i_), j(j_), delta(d) {}
        };

        struct TabuEntry {
            uint64_t hash;
            int expires_at;
        };

        static std::vector<int> getInitialSolution(const TSPInstance& instance);
        static double calculateCost(const std::vector<int>& tour, const TSPInstance& instance);
        static double calculate2OptDelta(const std::vector<int>& tour, int i, int j, const TSPInstance& instance);
        static void apply2Opt(std::vector<int>& tour, int i, int j);
        static uint64_t hashMove(int i, int j);
        static bool isTabu(uint64_t move_hash, const std::vector<TabuEntry>& tabu_list, int current_iter);
        static void addToTabu(std::vector<TabuEntry>& tabu_list, uint64_t move_hash, int current_iter, int tenure);
    };

} // namespace tsp

#endif //PEA_TSP_3_TABU_SEARCH_SOLVER_H