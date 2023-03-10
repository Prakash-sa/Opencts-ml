#include <cmath>
#include <filesystem>
#include <iostream>
#include <vector>

#include "opencts/elmore.hpp"
#include "opencts/io.hpp"
#include "opencts/stats.hpp"

namespace {

bool near(double lhs, double rhs, double eps = 1e-6) { return std::abs(lhs - rhs) <= eps; }

int run_manual_tree_test() {
  opencts::ClockTreeSpec spec;
  spec.root_id = 0;
  spec.node_ids = {0, 1, 2};
  spec.node_capacitance = {2.0, 1.0, 1.5};
  spec.edges = {{0, 1, 30.0, 0.2}, {1, 2, 20.0, 0.1}};

  const auto tree = opencts::build_tree_from_spec(spec);
  opencts::ElmoreSolver solver(tree);
  const auto delays = solver.solve();
  if (delays.size() != 3) {
    std::cerr << "Manual tree should have 3 delays\n";
    return 1;
  }
  if (!near(delays[0], 0.0) || !near(delays[1], 81.0) || !near(delays[2], 112.0)) {
    std::cerr << "Unexpected Elmore delays for manual tree\n";
    return 1;
  }

  const auto stats = opencts::compute_delay_stats(delays, 2);
  if (!near(stats.min, 0.0) || !near(stats.max, 112.0)) {
    std::cerr << "Stats min/max mismatch\n";
    return 1;
  }
  if (!near(stats.mean, 64.3333333333, 1e-9)) {
    std::cerr << "Stats mean mismatch\n";
    return 1;
  }
  if (!near(stats.stddev, 47.2181697607, 1e-9)) {
    std::cerr << "Stats stddev mismatch\n";
    return 1;
  }
  return 0;
}

int run_parser_test() {
#ifdef PROJECT_SOURCE_DIR
  const std::filesystem::path root = PROJECT_SOURCE_DIR;
#else
  const std::filesystem::path root = std::filesystem::current_path();
#endif
  const auto example_path = root / "examples" / "clock_tree.txt";
  if (!std::filesystem::exists(example_path)) {
    std::cerr << "Missing example clock tree: " << example_path << '\n';
    return 1;
  }
  const auto tree = opencts::load_clock_tree(example_path, std::nullopt);
  if (tree.size() == 0) {
    std::cerr << "Parsed tree is empty\n";
    return 1;
  }
  opencts::ElmoreSolver solver(tree);
  const auto delays = solver.solve();
  if (delays.size() != tree.size()) {
    std::cerr << "Delay vector size mismatch\n";
    return 1;
  }
  return 0;
}

}  // namespace

int main() {
  int failures = 0;
  failures += run_manual_tree_test();
  failures += run_parser_test();
  if (failures != 0) {
    std::cerr << failures << " test(s) failed\n";
    return 1;
  }
  return 0;
}
