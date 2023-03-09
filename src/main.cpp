#include <algorithm>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "opencts/elmore.hpp"
#include "opencts/io.hpp"
#include "opencts/logger.hpp"
#include "opencts/stats.hpp"

namespace {

struct ProgramOptions {
  std::filesystem::path input_path;
  std::optional<std::filesystem::path> report_path;
  std::optional<int> root_override;
  std::size_t threads = std::max(1u, std::thread::hardware_concurrency());
  bool print_delays = false;
  opencts::LogLevel log_level = opencts::LogLevel::Info;
};

void print_usage(const char* exec_name) {
  std::cout << "Usage: " << exec_name << " --input <file> [options]\n"
            << "Options:\n"
            << "  --input, -i <file>      Path to clock tree description file (required)\n"
            << "  --report <file>         Write CSV delay report to <file>\n"
            << "  --threads, -t <n>       Number of worker threads for statistics\n"
            << "  --root <id>             Override root node id from the input file\n"
            << "  --print-delays          Print per-node delays to stdout\n"
            << "  --log-level <level>     error|warn|info|debug (default: info)\n"
            << "  --quiet                 Shortcut for --log-level error\n"
            << "  --help, -h              Display this help message\n";
}

opencts::LogLevel parse_log_level(const std::string& value) {
  if (value == "error") {
    return opencts::LogLevel::Error;
  }
  if (value == "warn" || value == "warning") {
    return opencts::LogLevel::Warn;
  }
  if (value == "debug") {
    return opencts::LogLevel::Debug;
  }
  if (value == "info") {
    return opencts::LogLevel::Info;
  }
  throw std::runtime_error("Unknown log level: " + value);
}

ProgramOptions parse_arguments(int argc, char** argv) {
  ProgramOptions options;
  std::string exec_name = (argc > 0) ? argv[0] : "opencts_ml";
  auto require_value = [&](int i, const std::string& flag) -> std::string {
    if (i + 1 >= argc) {
      throw std::runtime_error("Missing value for " + flag);
    }
    return argv[i + 1];
  };

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--help" || arg == "-h") {
      print_usage(exec_name.c_str());
      std::exit(0);
    } else if (arg == "--input" || arg == "-i") {
      options.input_path = require_value(i, arg);
      ++i;
    } else if (arg == "--report") {
      options.report_path = require_value(i, arg);
      ++i;
    } else if (arg == "--threads" || arg == "-t") {
      const std::string value = require_value(i, arg);
      ++i;
      options.threads = std::stoul(value);
      if (options.threads == 0) {
        throw std::runtime_error("Thread count must be positive");
      }
    } else if (arg == "--root") {
      const std::string value = require_value(i, arg);
      ++i;
      options.root_override = std::stoi(value);
    } else if (arg == "--print-delays") {
      options.print_delays = true;
    } else if (arg == "--log-level") {
      const std::string value = require_value(i, arg);
      ++i;
      options.log_level = parse_log_level(value);
    } else if (arg == "--quiet") {
      options.log_level = opencts::LogLevel::Error;
    } else {
      throw std::runtime_error("Unknown argument: " + arg);
    }
  }

  if (options.input_path.empty()) {
    print_usage(exec_name.c_str());
    throw std::runtime_error("Input description file is required");
  }
  return options;
}

std::string summarize_stats(const opencts::DelayStats& stats) {
  std::ostringstream oss;
  oss.setf(std::ios::fixed);
  oss.precision(6);
  oss << "min=" << stats.min << ", max=" << stats.max << ", mean=" << stats.mean
      << ", stddev=" << stats.stddev;
  return oss.str();
}

}  // namespace

int main(int argc, char** argv) {
  try {
    const auto options = parse_arguments(argc, argv);
    opencts::Logger::set_level(options.log_level);
    const auto tree = opencts::load_clock_tree(options.input_path, options.root_override);
    opencts::Logger::info("Loaded clock tree with " + std::to_string(tree.size()) + " nodes");

    opencts::ElmoreSolver solver(tree);
    const auto delays = solver.solve();
    opencts::Logger::info("Computed Elmore delays for " + std::to_string(delays.size()) + " sinks");

    const auto stats = opencts::compute_delay_stats(delays, options.threads);
    opencts::Logger::info("Delay summary: " + summarize_stats(stats));

    if (options.print_delays) {
      for (std::size_t idx = 0; idx < delays.size(); ++idx) {
        std::cout << "node " << tree.id_from_index(idx) << ": " << delays[idx] << '\n';
      }
    }
    if (options.report_path.has_value()) {
      opencts::write_delay_report(*options.report_path, tree, delays);
      opencts::Logger::info("Wrote delay report to " + options.report_path->string());
    }
  } catch (const std::exception& ex) {
    std::cerr << "Fatal error: " << ex.what() << '\n';
    return 1;
  }
  return 0;
}
