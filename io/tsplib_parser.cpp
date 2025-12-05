#include "tsplib_parser.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cmath>

namespace tsp {

std::string TSPLibParser::trim(const std::string& str) {
    auto start = str.begin();
    while (start != str.end() && std::isspace(static_cast<unsigned char>(*start))) {
        start++;
    }
    auto end = str.end();
    do {
        end--;
    } while (std::distance(start, end) > 0 && std::isspace(static_cast<unsigned char>(*end)));
    return std::string(start, end + 1);
}

int TSPLibParser::nint(double x) {
    return static_cast<int>(x + 0.5);
}

bool TSPLibParser::parse(const std::string& filepath, TSPInstance& instance) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file: " << filepath << "\n";
        return false;
    }

    std::string line;
    bool reading_matrix = false;
    bool reading_tour = false;
    bool reading_coords = false;

    while (std::getline(file, line)) {
        line = trim(line);

        if (line.empty()) continue;

        // Check for EOF marker
        if (line == "EOF" || line == "-1") {
            break;
        }

        // Check section markers
        if (line == "EDGE_WEIGHT_SECTION") {
            reading_matrix = true;
            reading_tour = false;
            reading_coords = false;
            readDistanceMatrix(file, instance);
            continue;
        }

        if (line == "NODE_COORD_SECTION") {
            reading_coords = true;
            reading_matrix = false;
            reading_tour = false;
            readNodeCoords(file, instance);

            // If we have coordinates and type is EUC_2D, compute distances
            if (instance.weight_type == EdgeWeightType::EUC_2D) {
                computeEuc2DDistances(instance);
            }
            continue;
        }

        if (line == "TOUR_SECTION") {
            reading_tour = true;
            reading_matrix = false;
            reading_coords = false;
            readTourSection(file, instance);
            continue;
        }

        // Parse header fields
        if (!reading_matrix && !reading_tour && !reading_coords) {
            parseHeader(line, instance);
        }
    }

    file.close();

    // Calculate optimal length if tour is provided
    if (instance.optimal_tour.has_value() && !instance.distance_matrix.empty()) {
        instance.optimal_length = instance.calculateTourLength(instance.optimal_tour.value());
    }

    // Validate that we loaded something
    if (instance.distance_matrix.empty()) {
        std::cerr << "Error: Distance matrix is empty after loading " << filepath << "\n";
        return false;
    }

    return true;
}

void TSPLibParser::parseHeader(const std::string& line, TSPInstance& instance) {
    size_t colon_pos = line.find(':');
    if (colon_pos == std::string::npos) return;

    std::string key = trim(line.substr(0, colon_pos));
    std::string value = trim(line.substr(colon_pos + 1));

    if (key == "NAME") {
        instance.name = value;
    } else if (key == "TYPE") {
        instance.type = value;
    } else if (key == "COMMENT") {
        instance.comment = value;
    } else if (key == "DIMENSION") {
        instance.size = std::stoi(value);
        // If explicit, reserve space immediately
        if (instance.weight_type == EdgeWeightType::EXPLICIT) {
            instance.distance_matrix.resize(instance.size, 
                                           std::vector<double>(instance.size, 0));
        }
    } else if (key == "EDGE_WEIGHT_TYPE") {
        if (value == "EXPLICIT") instance.weight_type = EdgeWeightType::EXPLICIT;
        else if (value == "EUC_2D") instance.weight_type = EdgeWeightType::EUC_2D;
        else if (value == "GEO") instance.weight_type = EdgeWeightType::GEO;
        else if (value == "ATT") instance.weight_type = EdgeWeightType::ATT;
    } else if (key == "EDGE_WEIGHT_FORMAT") {
        if (value == "FULL_MATRIX") instance.weight_format = EdgeWeightFormat::FULL_MATRIX;
        else if (value == "UPPER_ROW") instance.weight_format = EdgeWeightFormat::UPPER_ROW;
        else if (value == "LOWER_ROW") instance.weight_format = EdgeWeightFormat::LOWER_ROW;
        else if (value == "UPPER_DIAG_ROW") instance.weight_format = EdgeWeightFormat::UPPER_DIAG_ROW;
        else if (value == "LOWER_DIAG_ROW") instance.weight_format = EdgeWeightFormat::LOWER_DIAG_ROW;
    }
}

void TSPLibParser::readNodeCoords(std::ifstream& file, TSPInstance& instance) {
    instance.coordinates.resize(instance.size);
    std::string line;
    int count = 0;

    while (count < instance.size && std::getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;
        if (line == "EOF") break;

        std::stringstream ss(line);
        int id;
        double x, y;

        if (ss >> id >> x >> y) {
            // TSPLIB indexes from 1, we use 0-based
            if (id - 1 >= 0 && id - 1 < instance.size) {
                instance.coordinates[id - 1] = {x, y};
                count++;
            }
        }
    }
}

void TSPLibParser::computeEuc2DDistances(TSPInstance& instance) {
    instance.distance_matrix.resize(instance.size, 
                                    std::vector<double>(instance.size));

    for (int i = 0; i < instance.size; ++i) {
        for (int j = 0; j < instance.size; ++j) {
            if (i == j) {
                instance.distance_matrix[i][j] = 0;
            } else {
                double xd = instance.coordinates[i].x - instance.coordinates[j].x;
                double yd = instance.coordinates[i].y - instance.coordinates[j].y;
                // TSPLIB specification for EUC_2D:
                // distance = nint(sqrt((x1-x2)^2 + (y1-y2)^2))
                double dist = std::sqrt(xd * xd + yd * yd);
                instance.distance_matrix[i][j] = static_cast<double>(nint(dist));
            }
        }
    }
}

void TSPLibParser::readDistanceMatrix(std::ifstream& file, TSPInstance& instance) {
    // Ensure matrix has correct size
    if (instance.distance_matrix.empty() || 
        static_cast<int>(instance.distance_matrix.size()) != instance.size) {
        instance.distance_matrix.resize(instance.size, 
                                       std::vector<double>(instance.size, 0));
    }

    switch (instance.weight_format) {
        case EdgeWeightFormat::FULL_MATRIX:
            readFullMatrix(file, instance);
            break;
        case EdgeWeightFormat::UPPER_ROW:
            readUpperRow(file, instance);
            break;
        case EdgeWeightFormat::LOWER_DIAG_ROW:
            readLowerDiagRow(file, instance);
            break;
        default:
            // Fallback to full matrix
            readFullMatrix(file, instance);
    }
}

void TSPLibParser::readFullMatrix(std::ifstream& file, TSPInstance& instance) {
    std::string line;
    std::vector<double> all_values;
    all_values.reserve(instance.size * instance.size);

    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;
        if (line == "EOF" || line == "-1" || line.find("SECTION") != std::string::npos) {
            // Rewind if we hit another section
            auto pos = file.tellg();
            file.seekg(pos - static_cast<std::streamoff>(line.length()) - 
                      static_cast<std::streamoff>(1));
            break;
        }

        std::stringstream ss(line);
        double value;
        while (ss >> value) {
            all_values.push_back(value);
        }
    }

    size_t idx = 0;
    for (int i = 0; i < instance.size && idx < all_values.size(); i++) {
        for (int j = 0; j < instance.size && idx < all_values.size(); j++) {
            instance.distance_matrix[i][j] = all_values[idx++];
        }
    }
}

void TSPLibParser::readUpperRow(std::ifstream& file, TSPInstance& instance) {
    std::string line;
    std::vector<double> all_values;

    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;
        if (line == "EOF" || line == "-1" || line.find("SECTION") != std::string::npos) {
            auto pos = file.tellg();
            file.seekg(pos - static_cast<std::streamoff>(line.length()) - 
                      static_cast<std::streamoff>(1));
            break;
        }

        std::stringstream ss(line);
        double value;
        while (ss >> value) {
            all_values.push_back(value);
        }
    }

    size_t idx = 0;
    for (int i = 0; i < instance.size; i++) {
        for (int j = i + 1; j < instance.size && idx < all_values.size(); j++) {
            instance.distance_matrix[i][j] = all_values[idx];
            instance.distance_matrix[j][i] = all_values[idx];  // Symmetric
            idx++;
        }
    }
}

void TSPLibParser::readLowerDiagRow(std::ifstream& file, TSPInstance& instance) {
    std::string line;
    std::vector<double> all_values;

    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;
        if (line == "EOF" || line == "-1" || line.find("SECTION") != std::string::npos) {
            auto pos = file.tellg();
            file.seekg(pos - static_cast<std::streamoff>(line.length()) - 
                      static_cast<std::streamoff>(1));
            break;
        }

        std::stringstream ss(line);
        double value;
        while (ss >> value) {
            all_values.push_back(value);
        }
    }

    size_t idx = 0;
    for (int i = 0; i < instance.size; i++) {
        for (int j = 0; j <= i && idx < all_values.size(); j++) {
            instance.distance_matrix[i][j] = all_values[idx];
            if (i != j) {
                instance.distance_matrix[j][i] = all_values[idx];  // Symmetric
            }
            idx++;
        }
    }
}

void TSPLibParser::readTourSection(std::ifstream& file, TSPInstance& instance) {
    std::vector<int> tour;
    std::string line;
    
    while (std::getline(file, line)) {
        line = trim(line);
        if (line == "-1" || line == "EOF") break;
        if (!line.empty()) {
            try {
                tour.push_back(std::stoi(line) - 1);  // Convert to 0-based
            } catch (...) {
                break;
            }
        }
    }
    
    if (!tour.empty()) {
        instance.optimal_tour = tour;
    }
}

} // namespace tsp