//
// Created by Kamil Sobierajski on 02/12/2025.
//

#ifndef PEA_TSP_3_ACO_SOLVER_H
#define PEA_TSP_3_ACO_SOLVER_H


#include "../tsp_instance.h"
#include <vector>
#include <random>
#include <limits>
#include <string>

namespace tsp {

    /**
     * Pheromone update strategies for ACO
     */
    enum class PheromoneUpdateScheme {
        CAS,  // Cycle Ant System (best ant only)
        DAS,  // Density Ant System (all ants, constant deposit)
        QAS   // Quantity Ant System (all ants, inversely proportional to tour length)
    };

    /**
     * ACO Solution structure - matches project pattern
     */
    struct ACOSolution {
        std::vector<int> tour;
        double cost = std::numeric_limits<double>::infinity();
        bool timeout = false;

        // Statistics for result tracking
        int iterations = 0;
        int best_iteration = 0;
        int stagnation_count = 0;
        double avg_tour_length = 0.0;

        // Scheme identifier
        std::string scheme_name;
    };

    /**
     * Ant Colony Optimization Solver
     * Implements CAS, DAS, and QAS pheromone update schemes
     */
    class ACOSolver {
    public:
        /**
         * Solve TSP using ACO
         * @param instance TSP instance to solve
         * @param timeout_seconds Maximum execution time
         * @param alpha Pheromone importance (α parameter)
         * @param beta Heuristic importance (β parameter)
         * @param rho Evaporation rate (ρ parameter)
         * @param num_ants Number of ants (m parameter, -1 means m=n)
         * @param scheme Pheromone update scheme (CAS/DAS/QAS)
         * @param seed Random seed for reproducibility
         * @return ACO solution with tour and statistics
         */
        static ACOSolution solve(
            const TSPInstance& instance,
            int timeout_seconds,
            double alpha,
            double beta,
            double rho,
            int num_ants,
            PheromoneUpdateScheme scheme,
            int seed
        );

        /**
         * Get string name of pheromone scheme
         */
        static std::string getSchemeName(PheromoneUpdateScheme scheme);

        /**
         * Parse scheme name from string (for config parsing)
         */
        static PheromoneUpdateScheme parseScheme(const std::string& name);

    private:
        // Internal ant structure
        struct Ant {
            std::vector<int> tour;
            std::vector<bool> visited;
            double tour_length = 0.0;
            int current_city = 0;

            void reset(int n, int start_city);
            void visit(int city, double distance);
            bool hasVisited(int city) const;
            std::vector<int> getUnvisitedCities() const;
        };

        // Core ACO methods
        static void initializePheromones(
            std::vector<std::vector<double>>& pheromones,
            int n,
            double initial_value
        );

        static std::vector<std::vector<double>> computeHeuristic(
            const TSPInstance& instance
        );

        static void constructSolution(
            Ant& ant,
            const TSPInstance& instance,
            const std::vector<std::vector<double>>& pheromones,
            const std::vector<std::vector<double>>& heuristic,
            double alpha,
            double beta,
            std::mt19937& rng
        );

        static int selectNextCity(
            const Ant& ant,
            const TSPInstance& instance,
            const std::vector<std::vector<double>>& pheromones,
            const std::vector<std::vector<double>>& heuristic,
            double alpha,
            double beta,
            std::mt19937& rng
        );

        static void updatePheromones(
            std::vector<std::vector<double>>& pheromones,
            const std::vector<Ant>& ants,
            const Ant& best_ant,
            double rho,
            PheromoneUpdateScheme scheme
        );

        static void evaporatePheromones(
            std::vector<std::vector<double>>& pheromones,
            double rho
        );

        static void depositPheromones(
            std::vector<std::vector<double>>& pheromones,
            const Ant& ant,
            double amount
        );
    };

} // namespace tsp

#endif //PEA_TSP_3_ACO_SOLVER_H