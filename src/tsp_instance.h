//
// Created by Kamil Sobierajski on 12/10/2025.
//

#ifndef PEA_TSP_2_TSP_INSTANCE_H
#define PEA_TSP_2_TSP_INSTANCE_H

#include <string>
#include <vector>
#include <optional>
#include <fstream>

namespace tsp {

    enum class EdgeWeightFormat {
        FULL_MATRIX,
        UPPER_ROW,
        LOWER_ROW,
        UPPER_DIAG_ROW,
        LOWER_DIAG_ROW,
        UPPER_COL,
        LOWER_COL
    };

    enum class EdgeWeightType {
        EXPLICIT,
        EUC_2D,
        GEO,
        ATT
    };

    // Struktura pomocnicza do przechowywania współrzędnych
    struct Point {
        double x;
        double y;
    };

    class TSPInstance {
    public:
        std::string name;
        std::string type;  // "TSP" or "ATSP"
        std::string comment;
        int size;
        EdgeWeightType weight_type;
        EdgeWeightFormat weight_format;

        std::vector<std::vector<double>> distance_matrix;
        std::vector<Point> coordinates; // Przechowywanie współrzędnych dla instancji geometrycznych

        std::optional<std::vector<int>> optimal_tour;
        std::optional<double> optimal_length;

        TSPInstance();

        /**
         * Load TSP instance from TSPLIB format file
         * @param filename Path to .tsp or .atsp file
         * @return true if successful, false otherwise
         */
        bool loadFromFile(const std::string& filename);

        /**
         * Calculate total tour length
         * @param tour Vector of city indices (0-based)
         * @return Total distance
         */
        double calculateTourLength(const std::vector<int>& tour) const;

    private:
        void parseHeader(const std::string& line);
        void readDistanceMatrix(std::ifstream& file);
        void readFullMatrix(std::ifstream& file);
        void readUpperRow(std::ifstream& file);
        void readLowerDiagRow(std::ifstream& file);

        // Nowe metody do obsługi współrzędnych
        void readNodeCoords(std::ifstream& file);
        void computeEuc2DDistances();
        int nint(double x); // Zaokrąglanie zgodnie ze specyfikacją TSPLIB

        static std::string trim(const std::string& str);
    };

} // namespace tsp

#endif // PEA_TSP_2_TSP_INSTANCE_H