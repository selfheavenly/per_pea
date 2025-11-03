//
// Created by Kamil Sobierajski on 02/11/2025.
//

#include "config.h"
#include <yaml-cpp/yaml.h>
#include <iostream>
#include <fstream>
#include <sstream>

namespace tsp {

/* ------------------------------------------------------------------ */
[[noreturn]] void throw_yaml_error(const std::string& msg,
                                   const YAML::Mark& mark,
                                   const std::string& extra) {
    std::ostringstream oss;
    oss << "YAML ERROR: " << msg;
    if (mark.is_null()) {
        oss << " (unknown location)";
    } else {
        oss << " at line " << (mark.line + 1)
            << ", column " << (mark.column + 1);
    }
    if (!extra.empty()) {
        oss << " — " << extra;
    }
    throw std::runtime_error(oss.str());
}

[[noreturn]] void throw_yaml_error(const std::string& msg,
                                   const YAML::Mark& mark,
                                   const char* extra) {
    throw_yaml_error(msg, mark, std::string(extra ? extra : ""));
}

/* ------------------------------------------------------------------ */
Config Config::load(const std::string& path) {
    Config cfg;

    // Load YAML file
    YAML::Node root;
    try {
        root = YAML::LoadFile(path);
    } catch (const YAML::BadFile&) {
        throw std::runtime_error("YAML ERROR: Cannot open file '" + path + "'");
    } catch (const YAML::ParserException& e) {
        throw_yaml_error("Parser error in file '" + path + "'", e.mark,
                         e.msg);
    } catch (const YAML::Exception& e) {
        throw_yaml_error("Cannot parse file '" + path + "'", e.mark,
                         "Check syntax and encoding");
    }

    if (!root.IsDefined() || root.IsNull()) {
        throw std::runtime_error("YAML ERROR: File '" + path + "' is empty or invalid");
    }

    // ----------------------------------------------------------------
    // Helper: safe scalar conversion
    // ----------------------------------------------------------------
    auto get_scalar = [&](const char* key, auto& target, const auto& def_val) {
        if (root[key] && root[key].IsDefined() && !root[key].IsNull()) {
            try {
                target = root[key].as<std::remove_reference_t<decltype(target)>>();
            } catch (const YAML::Exception& e) {
                throw_yaml_error(std::string("Invalid value for '") + key + "'",
                                 e.mark, "Cannot convert to expected type");
            }
        } else {
            target = def_val;
        }
    };

    // Top-level scalars
    get_scalar("mode", cfg.mode, std::string("experiment"));
    get_scalar("output_dir", cfg.output_dir, std::string("results"));
    get_scalar("random_seed", cfg.random_seed, 42);
    get_scalar("show_progress", cfg.show_progress, false);

    // ----------------------------------------------------------------
    // snapshot_times
    // ----------------------------------------------------------------
    if (root["snapshot_times"]) {
        const auto& sn = root["snapshot_times"];
        if (!sn.IsSequence()) {
            throw_yaml_error("'snapshot_times' must be a list", sn.Mark());
        }

        for (const auto& t : sn) {
            try {
                int sec = t.as<int>();
                if (sec <= 0) {
                    throw_yaml_error("Snapshot time must be positive", t.Mark());
                }
                cfg.snapshots.times.push_back(sec);
            } catch (const YAML::Exception& e) {
                throw_yaml_error("Invalid snapshot time", e.mark,
                                 "Must be a positive integer");
            }
        }
    }

    // ----------------------------------------------------------------
    // datasets
    // ----------------------------------------------------------------
    if (!root["datasets"]) {
        throw std::runtime_error("YAML ERROR: Missing mandatory section 'datasets'");
    }

    const auto& datasets_node = root["datasets"];
    if (!datasets_node.IsSequence()) {
        throw_yaml_error("'datasets' must be a list", datasets_node.Mark());
    }

    for (size_t i = 0; i < datasets_node.size(); ++i) {
        const auto& dnode = datasets_node[i];
        if (!dnode.IsMap()) {
            throw_yaml_error("Dataset entry must be a map", dnode.Mark());
        }

        Dataset ds;

        // Required fields
        auto req_string = [&](const char* key, std::string& target) {
            if (!dnode[key] || !dnode[key].IsDefined() || dnode[key].IsNull()) {
                throw_yaml_error(std::string("Missing required field '") + key +
                                 "' in dataset", dnode.Mark());
            }
            try {
                target = dnode[key].as<std::string>();
            } catch (const YAML::Exception& e) {
                throw_yaml_error(std::string("Invalid value for '") + key + "'",
                                 e.mark, "Expected string");
            }
        };

        req_string("name", ds.name);
        req_string("path", ds.path);
        req_string("type", ds.type);

        // Validate type
        if (ds.type != "tsp" && ds.type != "atsp") {
            throw_yaml_error("Dataset type must be 'tsp' or 'atsp'",
                             dnode["type"].Mark(),
                             "Got: '" + ds.type + "'");
        }

        // Check for duplicate names
        if (cfg.dataset_map.count(ds.name)) {
            throw_yaml_error("Duplicate dataset name '" + ds.name + "'",
                             dnode["name"].Mark());
        }

        // Optional fields
        if (dnode["count"] && dnode["count"].IsDefined()) {
            try {
                ds.count = dnode["count"].as<int>();
                if (ds.count <= 0) {
                    throw_yaml_error("'count' must be positive",
                                     dnode["count"].Mark());
                }
            } catch (const YAML::Exception& e) {
                throw_yaml_error("Invalid 'count' value", e.mark);
            }
        }

        if (dnode["generate"] && dnode["generate"].IsDefined()) {
            try {
                ds.generate = dnode["generate"].as<bool>();
            } catch (const YAML::Exception& e) {
                throw_yaml_error("Invalid 'generate' value", e.mark);
            }
        }

        if (dnode["optimal"] && dnode["optimal"].IsDefined()) {
            try {
                ds.optimal = dnode["optimal"].as<int>();
            } catch (const YAML::Exception& e) {
                throw_yaml_error("Invalid 'optimal' value", e.mark);
            }
        }

        cfg.datasets.push_back(ds);
        cfg.dataset_map[ds.name] = ds;
    }

    // ----------------------------------------------------------------
    // tests
    // ----------------------------------------------------------------
    if (!root["tests"]) {
        throw std::runtime_error("YAML ERROR: Missing mandatory section 'tests'");
    }

    const auto& tests_node = root["tests"];
    if (!tests_node.IsSequence()) {
        throw_yaml_error("'tests' must be a list", tests_node.Mark());
    }

    for (size_t i = 0; i < tests_node.size(); ++i) {
        const auto& tnode = tests_node[i];
        if (!tnode.IsMap()) {
            throw_yaml_error("Test entry must be a map", tnode.Mark());
        }

        Test test;

        // Required fields
        auto req_string = [&](const char* key, std::string& target) {
            if (!tnode[key] || !tnode[key].IsDefined() || tnode[key].IsNull()) {
                throw_yaml_error(std::string("Missing required field '") + key +
                                 "' in test", tnode.Mark());
            }
            try {
                target = tnode[key].as<std::string>();
            } catch (const YAML::Exception& e) {
                throw_yaml_error(std::string("Invalid value for '") + key + "'",
                                 e.mark, "Expected string");
            }
        };

        req_string("name", test.name);
        req_string("solver", test.solver);
        req_string("variant", test.variant);

        // Optional timeout
        if (tnode["timeout"] && tnode["timeout"].IsDefined()) {
            try {
                test.timeout = tnode["timeout"].as<int>();
                if (test.timeout <= 0) {
                    throw_yaml_error("'timeout' must be positive",
                                     tnode["timeout"].Mark());
                }
            } catch (const YAML::Exception& e) {
                throw_yaml_error("Invalid 'timeout' value", e.mark);
            }
        }

        // Required datasets list
        if (!tnode["datasets"] || !tnode["datasets"].IsDefined()) {
            throw_yaml_error("Missing required field 'datasets' in test",
                             tnode.Mark());
        }

        const auto& dslist = tnode["datasets"];

        // Handle single string (convert to list)
        if (dslist.IsScalar()) {
            std::string dname = dslist.as<std::string>();
            if (dname == "all") {
                for (const auto& ds : cfg.datasets) {
                    test.datasets.push_back(ds.name);
                }
            } else {
                if (!cfg.dataset_map.count(dname)) {
                    throw_yaml_error("Unknown dataset '" + dname + "'",
                                     dslist.Mark());
                }
                test.datasets.push_back(dname);
            }
        } else if (dslist.IsSequence()) {
            for (const auto& dname_node : dslist) {
                try {
                    std::string dname = dname_node.as<std::string>();
                    if (dname == "all") {
                        for (const auto& ds : cfg.datasets) {
                            test.datasets.push_back(ds.name);
                        }
                    } else {
                        if (!cfg.dataset_map.count(dname)) {
                            throw_yaml_error("Unknown dataset '" + dname + "'",
                                             dname_node.Mark());
                        }
                        test.datasets.push_back(dname);
                    }
                } catch (const YAML::Exception& e) {
                    throw_yaml_error("Invalid dataset name", e.mark);
                }
            }
        } else {
            throw_yaml_error("'datasets' must be a string or list",
                             dslist.Mark());
        }

        // Branch & Bound options
        if (tnode["initial_upper"] && tnode["initial_upper"].IsDefined()) {
            try {
                test.initial_upper = tnode["initial_upper"].as<std::string>();
            } catch (const YAML::Exception& e) {
                throw_yaml_error("Invalid 'initial_upper' value", e.mark);
            }
        }

        if (tnode["lower_bound"] && tnode["lower_bound"].IsDefined()) {
            try {
                test.lower_bound = tnode["lower_bound"].as<std::string>();
            } catch (const YAML::Exception& e) {
                throw_yaml_error("Invalid 'lower_bound' value", e.mark);
            }
        }

        // Monte Carlo options
        if (tnode["deduplicate"] && tnode["deduplicate"].IsDefined()) {
            try {
                test.deduplicate = tnode["deduplicate"].as<bool>();
            } catch (const YAML::Exception& e) {
                throw_yaml_error("Invalid 'deduplicate' value", e.mark);
            }
        }

        if (tnode["max_unique_tours"] && tnode["max_unique_tours"].IsDefined()) {
            try {
                test.max_unique_tours = tnode["max_unique_tours"].as<int>();
            } catch (const YAML::Exception& e) {
                throw_yaml_error("Invalid 'max_unique_tours' value", e.mark);
            }
        }

        if (tnode["early_stop_seconds"] && tnode["early_stop_seconds"].IsDefined()) {
            try {
                test.early_stop_seconds = tnode["early_stop_seconds"].as<int>();
            } catch (const YAML::Exception& e) {
                throw_yaml_error("Invalid 'early_stop_seconds' value", e.mark);
            }
        }

        cfg.tests.push_back(test);
    }

    return cfg;
}

/* ------------------------------------------------------------------ */
void Config::print() const {
    std::cout << "\n=== TSP BENCHMARK CONFIGURATION ===\n";
    std::cout << "Mode:          " << mode << "\n";
    std::cout << "Output Dir:    " << output_dir << "\n";
    std::cout << "Random Seed:   " << random_seed << "\n";
    std::cout << "Show Progress: " << (show_progress ? "yes" : "no") << "\n";

    std::cout << "\nSnapshot Times:";
    if (snapshots.times.empty()) {
        std::cout << " (none)";
    } else {
        for (int t : snapshots.times) {
            std::cout << " " << t << "s";
        }
    }
    std::cout << "\n";

    std::cout << "\nDatasets (" << datasets.size() << "):\n";
    for (const auto& d : datasets) {
        std::cout << "  • " << d.name << " [" << d.type << "]"
                  << " → " << d.path;
        if (d.count > 1) {
            std::cout << " (x" << d.count << ")";
        }
        if (d.generate) {
            std::cout << " [GENERATE]";
        }
        if (d.optimal) {
            std::cout << " optimal=" << *d.optimal;
        }
        std::cout << "\n";
    }

    std::cout << "\nTests (" << tests.size() << "):\n";
    for (const auto& t : tests) {
        std::cout << "  • " << t.name << "\n";
        std::cout << "      Solver:   " << t.solver << " :: " << t.variant << "\n";
        std::cout << "      Timeout:  " << t.timeout << "s\n";
        std::cout << "      Datasets: ";
        for (size_t i = 0; i < t.datasets.size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << t.datasets[i];
        }
        std::cout << "\n";

        if (t.initial_upper) {
            std::cout << "      Initial Upper: " << *t.initial_upper << "\n";
        }
        if (t.lower_bound) {
            std::cout << "      Lower Bound:   " << *t.lower_bound << "\n";
        }
        if (t.deduplicate) {
            std::cout << "      Deduplicate:   yes\n";
        }
        if (t.max_unique_tours) {
            std::cout << "      Max Unique:    " << *t.max_unique_tours << "\n";
        }
        if (t.early_stop_seconds) {
            std::cout << "      Early Stop:    " << *t.early_stop_seconds << "s\n";
        }
    }

    std::cout << "\n===================================\n\n";
}

} // namespace tsp