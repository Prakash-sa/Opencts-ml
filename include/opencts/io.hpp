#pragma once

#include <filesystem>
#include <optional>
#include <vector>

#include "opencts/rctree.hpp"

namespace opencts {

struct RawEdge {
  int u_id = -1;
  int v_id = -1;
  double resistance = 0.0;
  double capacitance = 0.0;
};

struct ClockTreeSpec {
  int root_id = -1;
  std::vector<int> node_ids;
  std::vector<double> node_capacitance;
  std::vector<RawEdge> edges;
};

ClockTreeSpec parse_clock_tree_spec(const std::filesystem::path& path);
RCTree build_tree_from_spec(const ClockTreeSpec& spec);
RCTree load_clock_tree(const std::filesystem::path& path, std::optional<int> root_override);
void write_delay_report(const std::filesystem::path& path, const RCTree& tree,
                        const std::vector<double>& delays);

}  // namespace opencts
