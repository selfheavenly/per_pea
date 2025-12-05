//
// Created by Kamil Sobierajski on 15/11/2025.
//

#ifndef PEA_TSP_3_TABU_SEARCH_SOLVER_H
#define PEA_TSP_3_TABU_SEARCH_SOLVER_H

#include "../core/tsp_instance.h"
#include <vector>
#include <unordered_set>
#include <cstdint>
#include <limits> // Dodane dla numeric_limits

namespace tsp {

    struct TabuSearchSolution {
        std::vector<int> tour;
        double cost = std::numeric_limits<double>::infinity();
        int iterations = 0;
        int moves_evaluated = 0;
        int tabu_overrides = 0;
        bool timeout = false;
        double max_tabu_size = -1.0;
        int stagnation_threshold = -1;
    };

    class TabuSearch {
    public:
        /**
         * Rozwiązuje TSP/ATSP używając Tabu Search z 2-opt neighborhood
         *
         * @param instance Instancja TSP
         * @param timeout_seconds Maksymalny czas wykonania w sekundach
         * @param tabu_tenure Długość zakazu (tenure), -1 = auto (max(7, sqrt(n)))
         * @param max_iterations Maksymalna liczba iteracji, -1 = auto
         * @param use_aspiration Czy używać kryterium aspiracji
         * @param tenure_variation Losowa wariacja tenure (0 = stała)
         * @param max_tabu_size Mnożnik rozmiaru listy tabu względem N (np. 0.5 -> 0.5*N). < 0 oznacza brak limitu.
         * @param stagnation_threshold Liczba iteracji bez poprawy do restartu (-1 = auto: max(50, n))
         * @return Struktura z najlepszym znalezionym rozwiązaniem
         */
        static TabuSearchSolution solve(
            const TSPInstance& instance,
            int timeout_seconds = 900,
            int tabu_tenure = -1,
            int max_iterations = -1,
            bool use_aspiration = true,
            int tenure_variation = 0,
            double max_tabu_size = -1.0,
            int stagnation_threshold = -1
        );

    private:
        struct Move {
            int i;
            int j;
            double delta;

            Move(int i_, int j_, double d) : i(i_), j(j_), delta(d) {}
        };

        struct TabuEntry {
            uint64_t hash;      // Hash ruchu (i, j)
            int expires_at;     // Iteracja gdy zakaz wygasa
        };

        static std::vector<int> getInitialSolution(const TSPInstance& instance);
        static double calculateCost(const std::vector<int>& tour, const TSPInstance& instance);

        // Obliczanie delty dla 2-opt (różne dla TSP i ATSP)
        static double calculate2OptDeltaTSP(const std::vector<int>& tour, int i, int j,
                                           const TSPInstance& instance);
        static double calculate2OptDeltaATSP(const std::vector<int>& tour, int i, int j,
                                            const TSPInstance& instance);

        static void apply2Opt(std::vector<int>& tour, int i, int j);
        static uint64_t hashMove(int i, int j);
        static bool isTabu(uint64_t move_hash, const std::vector<TabuEntry>& tabu_list, int current_iter);

        // addToTabu przyjmuje obliczony integer max_size
        static void addToTabu(std::vector<TabuEntry>& tabu_list, uint64_t move_hash, int current_iter, int tenure, int calculated_max_size);
    };

} // namespace tsp

#endif //PEA_TSP_3_TABU_SEARCH_SOLVER_H