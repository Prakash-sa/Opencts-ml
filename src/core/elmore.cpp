#include "opencts/elmore.hpp"

#include <stdexcept>
#include <vector>

namespace opencts {

namespace {

int neighbor(const RCEdge& edge, int node) { return (edge.u == node) ? edge.v : edge.u; }

}  // namespace

std::vector<double> ElmoreSolver::solve() const {
  if (tree_.empty()) {
    return {};
  }

  const std::size_t node_count = tree_.size();
  if (tree_.adjacency.size() != node_count || tree_.node_capacitance.size() != node_count) {
    throw std::runtime_error("Malformed RCTree: adjacency or capacitance size mismatch");
  }
  if (tree_.root_index >= node_count) {
    throw std::runtime_error("Malformed RCTree: root index outside of node range");
  }

  std::vector<double> subtree_cap(node_count, 0.0);
  std::vector<double> delay(node_count, 0.0);
  const int root = static_cast<int>(tree_.root_index);

  // Traverse bottom-up to measure downstream capacitance per node.
  auto accumulate = [&](auto&& self, int node, int parent_edge) -> double {
    double acc = tree_.node_capacitance[node];
    for (int edge_idx : tree_.adjacency[node]) {
      if (edge_idx == parent_edge) {
        continue;
      }
      const auto& edge = tree_.edges.at(edge_idx);
      const int child = neighbor(edge, node);
      acc += self(self, child, edge_idx) + edge.capacitance;
    }
    subtree_cap[node] = acc;
    return acc;
  };

  // Propagate top-down to assign absolute Elmore delays.
  auto propagate = [&](auto&& self, int node, int parent_edge, double incoming_delay) -> void {
    delay[node] = incoming_delay;
    for (int edge_idx : tree_.adjacency[node]) {
      if (edge_idx == parent_edge) {
        continue;
      }
      const auto& edge = tree_.edges.at(edge_idx);
      const int child = neighbor(edge, node);
      const double child_delay =
          incoming_delay + edge.resistance * (subtree_cap[child] + 0.5 * edge.capacitance);
      self(self, child, edge_idx, child_delay);
    }
  };

  accumulate(accumulate, root, -1);
  propagate(propagate, root, -1, 0.0);

  return delay;
}

}  // namespace opencts
