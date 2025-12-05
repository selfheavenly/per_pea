#ifndef TSP_TSPLIB_PARSER_H
#define TSP_TSPLIB_PARSER_H

#include "../core/tsp_instance.h"
#include <fstream>
#include <string>

namespace tsp {

    /**
     * Parser for TSPLIB format files
     * Handles various edge weight formats and types
     */
    class TSPLibParser {
    public:
        /**
         * Parse TSPLIB format file into TSPInstance
         * @param filepath Path to .tsp or .atsp file
         * @param instance Output instance (will be populated)
         * @return true if successful, false otherwise
         */
        static bool parse(const std::string& filepath, TSPInstance& instance);

    private:
        // Header parsing
        static void parseHeader(const std::string& line, TSPInstance& instance);

        // Section readers
        static void readDistanceMatrix(std::ifstream& file, TSPInstance& instance);
        static void readNodeCoords(std::ifstream& file, TSPInstance& instance);
        static void readTourSection(std::ifstream& file, TSPInstance& instance);

        // Format-specific matrix readers
        static void readFullMatrix(std::ifstream& file, TSPInstance& instance);
        static void readUpperRow(std::ifstream& file, TSPInstance& instance);
        static void readLowerDiagRow(std::ifstream& file, TSPInstance& instance);

        // Distance computation
        static void computeEuc2DDistances(TSPInstance& instance);

        // Utilities
        static int nint(double x);
        static std::string trim(const std::string& str);
    };

} // namespace tsp

#endif // TSP_TSPLIB_PARSER_H