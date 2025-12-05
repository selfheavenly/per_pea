#ifndef TSP_INSTANCE_H
#define TSP_INSTANCE_H

#include <string>
#include <vector>
#include <optional>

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

    struct Point {
        double x;
        double y;
    };

    /**
     * TSP problem instance with distance matrix and optional metadata
     */
    class TSPInstance {
    public:
        std::string name;
        std::string type;  // "TSP" or "ATSP"
        std::string comment;
        int size = 0;
        EdgeWeightType weight_type = EdgeWeightType::EXPLICIT;
        EdgeWeightFormat weight_format = EdgeWeightFormat::FULL_MATRIX;

        std::vector<std::vector<double>> distance_matrix;
        std::vector<Point> coordinates;  // For geometric instances

        std::optional<std::vector<int>> optimal_tour;
        std::optional<double> optimal_length;

        TSPInstance() = default;

        /**
         * Calculate total tour length
         * @param tour Vector of city indices (0-based)
         * @return Total distance
         */
        double calculateTourLength(const std::vector<int>& tour) const;
    };

} // namespace tsp

#endif // TSP_INSTANCE_H