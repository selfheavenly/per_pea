#include "yaml_parser.h"
#include "config.h"
#include <sstream>
#include <unordered_set>

namespace tsp {

[[noreturn]] void YamlParser::throwError(const std::string& msg,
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
        oss << " - " << extra;
    }
    throw std::runtime_error(oss.str());
}

Config YamlParser::parse(const std::string& path) {
    YAML::Node root;
    try {
        root = YAML::LoadFile(path);
    } catch (const YAML::BadFile&) {
        throw std::runtime_error("YAML ERROR: Cannot open file '" + path + "'");
    } catch (const YAML::ParserException& e) {
        throwError("Parser error in file '" + path + "'", e.mark, e.msg);
    } catch (const YAML::Exception& e) {
        throwError("Cannot parse file '" + path + "'", e.mark,
                   "Check syntax and encoding");
    }

    if (!root.IsDefined() || root.IsNull()) {
        throw std::runtime_error("YAML ERROR: File '" + path + "' is empty or invalid");
    }

    Config cfg;
    cfg.global = parseGlobalConfig(root);
    cfg.datasets = parseDatasets(root);
    
    // Build dataset map
    for (const auto& ds : cfg.datasets) {
        cfg.dataset_map[ds.name] = ds;
    }
    
    cfg.tests = parseTests(root, cfg.datasets);

    return cfg;
}

GlobalConfig YamlParser::parseGlobalConfig(const YAML::Node& root) {
    GlobalConfig global;

    auto get_scalar = [&](const char* key, auto& target, const auto& def_val) {
        if (root[key] && root[key].IsDefined() && !root[key].IsNull()) {
            try {
                target = root[key].as<std::remove_reference_t<decltype(target)>>();
            } catch (const YAML::Exception& e) {
                throwError(std::string("Invalid value for '") + key + "'",
                          e.mark, "Cannot convert to expected type");
            }
        } else {
            target = def_val;
        }
    };

    get_scalar("mode", global.mode, std::string("experiment"));
    get_scalar("output_dir", global.output_dir, std::string("results"));
    get_scalar("random_seed", global.random_seed, 42);
    get_scalar("show_progress", global.show_progress, false);

    return global;
}

std::vector<Dataset> YamlParser::parseDatasets(const YAML::Node& root) {
    if (!root["datasets"]) {
        throw std::runtime_error("YAML ERROR: Missing mandatory section 'datasets'");
    }

    const auto& datasets_node = root["datasets"];
    if (!datasets_node.IsSequence()) {
        throwError("'datasets' must be a list", datasets_node.Mark());
    }

    std::vector<Dataset> datasets;
    std::unordered_set<std::string> names;

    for (size_t i = 0; i < datasets_node.size(); ++i) {
        const auto& dnode = datasets_node[i];
        if (!dnode.IsMap()) {
            throwError("Dataset entry must be a map", dnode.Mark());
        }

        Dataset ds = parseDataset(dnode);

        // Check for duplicates
        if (names.count(ds.name)) {
            throwError("Duplicate dataset name '" + ds.name + "'",
                      dnode["name"].Mark());
        }
        names.insert(ds.name);

        datasets.push_back(ds);
    }

    return datasets;
}

Dataset YamlParser::parseDataset(const YAML::Node& node) {
    Dataset ds;

    auto req_string = [&](const char* key, std::string& target) {
        if (!node[key] || !node[key].IsDefined() || node[key].IsNull()) {
            throwError(std::string("Missing required field '") + key +
                      "' in dataset", node.Mark());
        }
        try {
            target = node[key].as<std::string>();
        } catch (const YAML::Exception& e) {
            throwError(std::string("Invalid value for '") + key + "'",
                      e.mark, "Expected string");
        }
    };

    req_string("name", ds.name);
    req_string("path", ds.path);
    req_string("type", ds.type);

    if (ds.type != "tsp" && ds.type != "atsp") {
        throwError("Dataset type must be 'tsp' or 'atsp'",
                  node["type"].Mark(),
                  "Got: '" + ds.type + "'");
    }

    if (node["count"] && node["count"].IsDefined()) {
        try {
            ds.count = node["count"].as<int>();
            if (ds.count <= 0) {
                throwError("'count' must be positive", node["count"].Mark());
            }
        } catch (const YAML::Exception& e) {
            throwError("Invalid 'count' value", e.mark);
        }
    }

    if (node["generate"] && node["generate"].IsDefined()) {
        try {
            ds.generate = node["generate"].as<bool>();
        } catch (const YAML::Exception& e) {
            throwError("Invalid 'generate' value", e.mark);
        }
    }

    if (node["optimal"] && node["optimal"].IsDefined()) {
        try {
            ds.optimal = node["optimal"].as<int>();
        } catch (const YAML::Exception& e) {
            throwError("Invalid 'optimal' value", e.mark);
        }
    }

    return ds;
}

std::vector<Test> YamlParser::parseTests(const YAML::Node& root,
                                         const std::vector<Dataset>& datasets) {
    if (!root["tests"]) {
        throw std::runtime_error("YAML ERROR: Missing mandatory section 'tests'");
    }

    const auto& tests_node = root["tests"];
    if (!tests_node.IsSequence()) {
        throwError("'tests' must be a list", tests_node.Mark());
    }

    std::vector<Test> tests;

    for (size_t i = 0; i < tests_node.size(); ++i) {
        const auto& tnode = tests_node[i];
        if (!tnode.IsMap()) {
            throwError("Test entry must be a map", tnode.Mark());
        }

        tests.push_back(parseTest(tnode, datasets));
    }

    return tests;
}

Test YamlParser::parseTest(const YAML::Node& node,
                           const std::vector<Dataset>& datasets) {
    Test test;

    auto req_string = [&](const char* key, std::string& target) {
        if (!node[key] || !node[key].IsDefined() || node[key].IsNull()) {
            throwError(std::string("Missing required field '") + key +
                      "' in test", node.Mark());
        }
        try {
            target = node[key].as<std::string>();
        } catch (const YAML::Exception& e) {
            throwError(std::string("Invalid value for '") + key + "'",
                      e.mark, "Expected string");
        }
    };

    req_string("name", test.name);
    req_string("solver", test.solver);
    req_string("variant", test.variant);

    // Parse timeout
    if (node["timeout"] && node["timeout"].IsDefined()) {
        try {
            test.timeout = node["timeout"].as<int>();
            if (test.timeout <= 0) {
                throwError("'timeout' must be positive", node["timeout"].Mark());
            }
        } catch (const YAML::Exception& e) {
            throwError("Invalid 'timeout' value", e.mark);
        }
    }

    // Parse datasets list
    if (!node["datasets"] || !node["datasets"].IsDefined()) {
        throwError("Missing required field 'datasets' in test", node.Mark());
    }

    const auto& dslist = node["datasets"];
    std::unordered_set<std::string> dataset_names;
    for (const auto& ds : datasets) {
        dataset_names.insert(ds.name);
    }

    if (dslist.IsScalar()) {
        std::string dname = dslist.as<std::string>();
        if (dname == "all") {
            for (const auto& ds : datasets) {
                test.datasets.push_back(ds.name);
            }
        } else {
            if (!dataset_names.count(dname)) {
                throwError("Unknown dataset '" + dname + "'", dslist.Mark());
            }
            test.datasets.push_back(dname);
        }
    } else if (dslist.IsSequence()) {
        for (const auto& dname_node : dslist) {
            try {
                std::string dname = dname_node.as<std::string>();
                if (dname == "all") {
                    for (const auto& ds : datasets) {
                        test.datasets.push_back(ds.name);
                    }
                } else {
                    if (!dataset_names.count(dname)) {
                        throwError("Unknown dataset '" + dname + "'",
                                  dname_node.Mark());
                    }
                    test.datasets.push_back(dname);
                }
            } catch (const YAML::Exception& e) {
                throwError("Invalid dataset name", e.mark);
            }
        }
    } else {
        throwError("'datasets' must be a string or list", dslist.Mark());
    }

    // Parse optional parameters
    auto opt_string = [&](const char* key, std::optional<std::string>& target) {
        if (node[key] && node[key].IsDefined()) {
            try {
                target = node[key].as<std::string>();
            } catch (const YAML::Exception& e) {
                throwError(std::string("Invalid '") + key + "' value", e.mark);
            }
        }
    };

    auto opt_int = [&](const char* key, std::optional<int>& target) {
        if (node[key] && node[key].IsDefined()) {
            try {
                target = node[key].as<int>();
            } catch (const YAML::Exception& e) {
                throwError(std::string("Invalid '") + key + "' value", e.mark);
            }
        }
    };

    auto opt_double = [&](const char* key, std::optional<double>& target) {
        if (node[key] && node[key].IsDefined()) {
            try {
                target = node[key].as<double>();
            } catch (const YAML::Exception& e) {
                throwError(std::string("Invalid '") + key + "' value", e.mark);
            }
        }
    };

    opt_string("initial_upper", test.initial_upper);
    opt_string("lower_bound", test.lower_bound);
    opt_int("max_unique_tours", test.max_unique_tours);
    opt_int("early_stop_seconds", test.early_stop_seconds);
    opt_int("tabu_tenure", test.tabu_tenure);
    opt_double("tabu_list_size", test.tabu_list_size);
    opt_int("max_iterations", test.max_iterations);
    opt_int("tenure_variation", test.tenure_variation);
    opt_string("cooling_scheme", test.cooling_scheme);
    opt_double("initial_temperature", test.initial_temperature);
    opt_double("alpha", test.alpha);
    opt_double("min_temperature", test.min_temperature);
    opt_int("iterations_per_temp", test.iterations_per_temp);
    opt_double("beta", test.beta);
    opt_double("rho", test.rho);
    opt_int("num_ants", test.num_ants);

    if (node["deduplicate"] && node["deduplicate"].IsDefined()) {
        try {
            test.deduplicate = node["deduplicate"].as<bool>();
        } catch (const YAML::Exception& e) {
            throwError("Invalid 'deduplicate' value", e.mark);
        }
    }

    // Validate ranges for certain parameters
    if (test.alpha && *test.alpha < 0) {
        throwError("'alpha' must be non-negative", node["alpha"].Mark());
    }
    if (test.beta && *test.beta < 0) {
        throwError("'beta' must be non-negative", node["beta"].Mark());
    }
    if (test.rho && (*test.rho < 0 || *test.rho > 1)) {
        throwError("'rho' must be between 0 and 1", node["rho"].Mark());
    }

    return test;
}

} // namespace tsp