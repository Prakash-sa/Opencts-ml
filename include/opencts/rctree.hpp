#pragma once

#include <cstddef>
#include <vector>

namespace opencts {

struct RCEdge {
  int u = -1;  // index into node_ids
  int v = -1;  // index into node_ids
  double resistance = 0.0;
  double capacitance = 0.0;
};

struct RCTree {
  std::vector<int> node_ids;                 // original identifiers
  std::vector<double> node_capacitance;      // aligned with node_ids
  std::vector<std::vector<int>> adjacency;   // adjacency expressed as edge indices
  std::vector<RCEdge> edges;
  std::size_t root_index = 0;

  [[nodiscard]] std::size_t size() const noexcept { return node_ids.size(); }
  [[nodiscard]] bool empty() const noexcept { return node_ids.empty(); }
  [[nodiscard]] int id_from_index(std::size_t idx) const { return node_ids.at(idx); }
};

}  // namespace opencts
