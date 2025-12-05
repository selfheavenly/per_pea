#include "instance_loader.h"
#include "tsplib_parser.h"
#include <iostream>
#include <algorithm>

namespace tsp {

    std::unique_ptr<TSPInstance> InstanceLoader::load(const std::string& filepath) {
        std::string format = detectFormat(filepath);

        auto instance = std::make_unique<TSPInstance>();

        if (format == "tsplib") {
            if (TSPLibParser::parse(filepath, *instance)) {
                return instance;
            }
        } else {
            std::cerr << "Error: Unknown file format for " << filepath << "\n";
        }

        return nullptr;
    }

    std::string InstanceLoader::detectFormat(const std::string& filepath) {
        // Check file extension
        size_t dot_pos = filepath.find_last_of('.');
        if (dot_pos != std::string::npos) {
            std::string ext = filepath.substr(dot_pos + 1);
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

            if (ext == "tsp" || ext == "atsp") {
                return "tsplib";
            }
        }

        // Default to TSPLIB format
        return "tsplib";
    }

} // namespace tsp