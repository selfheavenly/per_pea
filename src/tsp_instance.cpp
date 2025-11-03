//
// Created by Kamil Sobierajski on 12/10/2025.
//

#include "tsp_instance.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

namespace tsp {

TSPInstance::TSPInstance()
    : size(0),
      weight_type(EdgeWeightType::EXPLICIT),
      weight_format(EdgeWeightFormat::FULL_MATRIX) {}

std::string TSPInstance::trim(const std::string& str) {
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

bool TSPInstance::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file: " << filename << "\n";
        return false;
    }

    std::string line;
    bool reading_matrix = false;
    bool reading_tour = false;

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
            readDistanceMatrix(file);
            continue;
        }

        if (line == "TOUR_SECTION") {
            reading_tour = true;
            reading_matrix = false;
            std::vector<int> tour;
            while (std::getline(file, line)) {
                line = trim(line);
                if (line == "-1" || line == "EOF") break;
                if (!line.empty()) {
                    tour.push_back(std::stoi(line) - 1);  // Convert to 0-based
                }
            }
            if (!tour.empty()) {
                optimal_tour = tour;
            }
            continue;
        }

        // Parse header fields
        if (!reading_matrix && !reading_tour) {
            parseHeader(line);
        }
    }

    file.close();

    // Calculate optimal length if tour is provided
    if (optimal_tour.has_value() && !distance_matrix.empty()) {
        optimal_length = calculateTourLength(optimal_tour.value());
    }

    return !distance_matrix.empty();
}

void TSPInstance::parseHeader(const std::string& line) {
    size_t colon_pos = line.find(':');
    if (colon_pos == std::string::npos) return;

    std::string key = trim(line.substr(0, colon_pos));
    std::string value = trim(line.substr(colon_pos + 1));

    if (key == "NAME") {
        name = value;
    } else if (key == "TYPE") {
        type = value;
    } else if (key == "COMMENT") {
        comment = value;
    } else if (key == "DIMENSION") {
        size = std::stoi(value);
        distance_matrix.resize(size, std::vector<double>(size, 0));
    } else if (key == "EDGE_WEIGHT_TYPE") {
        if (value == "EXPLICIT") weight_type = EdgeWeightType::EXPLICIT;
        else if (value == "EUC_2D") weight_type = EdgeWeightType::EUC_2D;
        else if (value == "GEO") weight_type = EdgeWeightType::GEO;
        else if (value == "ATT") weight_type = EdgeWeightType::ATT;
    } else if (key == "EDGE_WEIGHT_FORMAT") {
        if (value == "FULL_MATRIX") weight_format = EdgeWeightFormat::FULL_MATRIX;
        else if (value == "UPPER_ROW") weight_format = EdgeWeightFormat::UPPER_ROW;
        else if (value == "LOWER_ROW") weight_format = EdgeWeightFormat::LOWER_ROW;
        else if (value == "UPPER_DIAG_ROW") weight_format = EdgeWeightFormat::UPPER_DIAG_ROW;
        else if (value == "LOWER_DIAG_ROW") weight_format = EdgeWeightFormat::LOWER_DIAG_ROW;
    }
}

void TSPInstance::readDistanceMatrix(std::ifstream& file) {
    switch (weight_format) {
        case EdgeWeightFormat::FULL_MATRIX:
            readFullMatrix(file);
            break;
        case EdgeWeightFormat::UPPER_ROW:
            readUpperRow(file);
            break;
        case EdgeWeightFormat::LOWER_DIAG_ROW:
            readLowerDiagRow(file);
            break;
        default:
            std::cerr << "Warning: Unsupported weight format, trying FULL_MATRIX\n";
            readFullMatrix(file);
    }
}

void TSPInstance::readFullMatrix(std::ifstream& file) {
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
    for (int i = 0; i < size && idx < all_values.size(); i++) {
        for (int j = 0; j < size && idx < all_values.size(); j++) {
            distance_matrix[i][j] = all_values[idx++];
        }
    }
}

void TSPInstance::readUpperRow(std::ifstream& file) {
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
    for (int i = 0; i < size; i++) {
        for (int j = i + 1; j < size && idx < all_values.size(); j++) {
            distance_matrix[i][j] = all_values[idx];
            distance_matrix[j][i] = all_values[idx];  // Symmetric
            idx++;
        }
    }
}

void TSPInstance::readLowerDiagRow(std::ifstream& file) {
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
    for (int i = 0; i < size; i++) {
        for (int j = 0; j <= i && idx < all_values.size(); j++) {
            distance_matrix[i][j] = all_values[idx];
            if (i != j) {
                distance_matrix[j][i] = all_values[idx];  // Symmetric
            }
            idx++;
        }
    }
}

double TSPInstance::calculateTourLength(const std::vector<int>& tour) const {
    double length = 0;
    for (size_t i = 0; i < tour.size() - 1; i++) {
        length += distance_matrix[tour[i]][tour[i + 1]];
    }
    // Return to starting city
    length += distance_matrix[tour[tour.size() - 1]][tour[0]];
    return length;
}

} // namespace tsp