//
// Created by Kamil Sobierajski on 15/11/2025.
//

#ifndef PEA_TSP_3_SIMULATED_ANNEALING_H
#define PEA_TSP_3_SIMULATED_ANNEALING_H

#include "tsp_instance.h"
#include <vector>
#include <string>
#include <random>

namespace tsp {

enum class CoolingScheme {
    GEOMETRIC,      // T = T * alpha
    LINEAR,         // T = T0 - k * step
    LOGARITHMIC,    // T = T0 / (1 + alpha * log(1 + k))
    EXPONENTIAL     // T = T0 * exp(-alpha * k)
};

struct SimulatedAnnealingSolution {
    std::vector<int> tour;
    double cost = std::numeric_limits<double>::infinity();
    int iterations = 0;
    int accepted_moves = 0;
    int rejected_moves = 0;
    int worse_accepted = 0;
    double initial_temperature = 0.0;
    double final_temperature = 0.0;
    bool timeout = false;
};

class SimulatedAnnealing {
public:
    static SimulatedAnnealingSolution solve(
        const TSPInstance& instance,
        int timeout_seconds = 900,
        CoolingScheme scheme = CoolingScheme::GEOMETRIC,
        double initial_temp = -1.0,
        double alpha = 0.995,
        double min_temp = 0.01,
        int iterations_per_temp = -1,
        int random_seed = 42
    );

private:
    struct Move {
        int i;
        int j;
        double delta;

        Move(int i_, int j_, double d) : i(i_), j(j_), delta(d) {}
    };

    static std::vector<int> getInitialSolution(const TSPInstance& instance);
    static double calculateCost(const std::vector<int>& tour, const TSPInstance& instance);
    static double calculate2OptDelta(const std::vector<int>& tour, int i, int j, const TSPInstance& instance);
    static void apply2Opt(std::vector<int>& tour, int i, int j);

    // T0 = -avg_delta / ln(P_accept_initial)
    // gdzie avg_delta to średnia różnica kosztów dla gorszych ruchów
    // P_accept_initial to prawdopodobieństwo akceptacji gorszego ruchu na start (np. 0.8)
    static double estimateInitialTemperature(
        const TSPInstance& instance,
        const std::vector<int>& initial_tour,
        std::mt19937& rng,
        double acceptance_probability = 0.8
    );

    static Move getRandomMove(int n, std::mt19937& rng);
    static bool acceptMove(double delta, double temperature, std::mt19937& rng);
    static double updateTemperature(
        double current_temp,
        double initial_temp,
        int iteration,
        CoolingScheme scheme,
        double alpha
    );

public:
    static std::string getCoolingSchemeString(CoolingScheme scheme);
};

} // namespace tsp


#endif //PEA_TSP_3_SIMULATED_ANNEALING_H